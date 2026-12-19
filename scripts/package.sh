#!/usr/bin/env bash
#
# Builds LifeStructure in Release mode and packs it into something a person can
# download and double-click.
#
#   macOS  -> dist/LifeStructure-macOS-<arch>.zip   (a LifeStructure.app bundle)
#   Linux  -> dist/LifeStructure-linux-<arch>.tar.gz (binary + assets + launcher)
#
# The app loads its fonts from an "assets" folder sitting next to the
# executable, so the layout inside the package is not decorative -- moving the
# binary out on its own leaves it with no fonts.
#
# Usage: scripts/package.sh [build-directory]

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${1:-$ROOT/build-release}"
DIST="$ROOT/dist"
ARCH="$(uname -m)"

CMAKE_ARGS=(-DCMAKE_BUILD_TYPE=Release)

# One universal binary covers both kinds of Mac, which beats shipping two
# downloads and asking people which processor they have. It also avoids
# depending on Intel runners in CI, which are being retired.
if [ "$(uname -s)" = "Darwin" ]; then
    # Quoted: the semicolon is CMake's list separator, and unquoted it would
    # end the shell command instead.
    CMAKE_ARGS+=("-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64")
    ARCH="universal"
fi

echo "==> Building Release into $BUILD"
cmake -S "$ROOT" -B "$BUILD" "${CMAKE_ARGS[@]}"
cmake --build "$BUILD" --parallel

echo "==> Running checks"
"$BUILD/TestSuite" --checks-only

rm -rf "$DIST"
mkdir -p "$DIST"

# Only the two faces the app actually loads, plus the font licence the Open
# Font License requires to travel with them. Shipping all 18 weights would
# quadruple the download for files nothing opens.
copy_assets()
{
    local target="$1"
    mkdir -p "$target/assets/fonts/Chivo/ttf"
    cp "$ROOT/assets/fonts/Chivo/ttf/Chivo-Regular.ttf" "$target/assets/fonts/Chivo/ttf/"
    cp "$ROOT/assets/fonts/Chivo/ttf/Chivo-Bold.ttf" "$target/assets/fonts/Chivo/ttf/"
    cp "$ROOT/assets/fonts/Chivo/OFL.txt" "$target/assets/fonts/Chivo/"
}

case "$(uname -s)" in

Darwin)
    APP="$DIST/LifeStructure.app"
    MACOS_DIR="$APP/Contents/MacOS"

    echo "==> Building LifeStructure.app"
    mkdir -p "$MACOS_DIR"
    cp "$BUILD/LifeStructure" "$MACOS_DIR/LifeStructure"
    copy_assets "$MACOS_DIR"
    cp "$ROOT/LICENSE" "$APP/Contents/"

    # NSHighResolutionCapable is the one that matters: without it macOS hands
    # the app a scaled-up low-resolution framebuffer and every glyph is soft.
    cat > "$APP/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN"
  "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key>
    <string>LifeStructure</string>
    <key>CFBundleDisplayName</key>
    <string>LifeStructure</string>
    <key>CFBundleExecutable</key>
    <string>LifeStructure</string>
    <key>CFBundleIdentifier</key>
    <string>com.blessed0707.lifestructure</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>CFBundleShortVersionString</key>
    <string>1.0.0</string>
    <key>CFBundleVersion</key>
    <string>1.0.0</string>
    <key>LSMinimumSystemVersion</key>
    <string>10.15</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLIST

    # Apple Silicon refuses to run a binary with no signature at all. An
    # ad-hoc signature costs nothing and is not a developer certificate, so
    # Gatekeeper still asks the user to confirm the first launch.
    codesign --force --deep --sign - "$APP"

    ZIP="$DIST/LifeStructure-macOS-$ARCH.zip"
    echo "==> Writing $ZIP"
    # ditto keeps the bundle's structure and permissions; plain zip does not.
    ditto -c -k --sequesterRsrc --keepParent "$APP" "$ZIP"
    ;;

Linux)
    STAGE="$DIST/LifeStructure"

    echo "==> Staging $STAGE"
    mkdir -p "$STAGE"
    cp "$BUILD/LifeStructure" "$STAGE/LifeStructure"
    copy_assets "$STAGE"
    cp "$ROOT/LICENSE" "$STAGE/"
    cp "$ROOT/README.md" "$STAGE/"

    TARBALL="$DIST/LifeStructure-linux-$ARCH.tar.gz"
    echo "==> Writing $TARBALL"
    tar -C "$DIST" -czf "$TARBALL" LifeStructure
    ;;

*)
    echo "Unsupported platform: $(uname -s)" >&2
    exit 1
    ;;
esac

echo "==> Done"
ls -lh "$DIST"
