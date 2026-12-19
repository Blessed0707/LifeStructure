#pragma once
#include "imgui.h"
#include <string>

/*
    The app's visual language, in one place.

    Dark, low-chrome and built on a short palette: three background layers, one
    hairline border, three text weights, and a violet accent with three semantic
    colours beside it. Everything else is derived, so changing 'accent'
    re-themes the app.
*/
namespace theme
{

// clang-format off
// ---- surfaces ----
// Near-black with a cool cast rather than neutral grey, and only three steps of
// elevation. Flat, deliberate layers read as more considered than many greys.
inline constexpr ImVec4 bgBase       = ImVec4(0.043f, 0.047f, 0.063f, 1.00f); // window
inline constexpr ImVec4 bgPanel      = ImVec4(0.071f, 0.078f, 0.098f, 1.00f); // sidebar
inline constexpr ImVec4 bgCard       = ImVec4(0.090f, 0.102f, 0.129f, 1.00f); // cards
inline constexpr ImVec4 bgInput      = ImVec4(0.125f, 0.137f, 0.169f, 1.00f);
inline constexpr ImVec4 bgInputHover = ImVec4(0.153f, 0.169f, 0.208f, 1.00f);
inline constexpr ImVec4 border       = ImVec4(0.145f, 0.161f, 0.196f, 1.00f);

// ---- type ----
// Three weights only. Most secondary text is 'muted'; 'subtle' is for things
// that should recede almost entirely, like record ids.
inline constexpr ImVec4 textPrimary  = ImVec4(0.929f, 0.937f, 0.949f, 1.00f);
inline constexpr ImVec4 textMuted    = ImVec4(0.580f, 0.608f, 0.659f, 1.00f);
inline constexpr ImVec4 textSubtle   = ImVec4(0.376f, 0.408f, 0.463f, 1.00f);

// ---- accent ----
inline constexpr ImVec4 accent       = ImVec4(0.486f, 0.424f, 0.961f, 1.00f);
inline constexpr ImVec4 accentHover  = ImVec4(0.561f, 0.502f, 0.973f, 1.00f);
inline constexpr ImVec4 accentActive = ImVec4(0.404f, 0.341f, 0.851f, 1.00f);
inline constexpr ImVec4 accentGhost  = ImVec4(0.486f, 0.424f, 0.961f, 0.16f);

// ---- semantic ----
inline constexpr ImVec4 success      = ImVec4(0.239f, 0.839f, 0.549f, 1.00f);
inline constexpr ImVec4 warning      = ImVec4(0.961f, 0.710f, 0.267f, 1.00f);
inline constexpr ImVec4 danger       = ImVec4(0.949f, 0.333f, 0.353f, 1.00f);
// clang-format on

//Applies the palette, rounding and spacing to the current ImGui context.
void apply();

// ---- text ----

//Secondary text: captions, counts, supporting detail.
void mutedText(const char* fmt, ...);

//Text that should recede almost entirely, such as a record id.
void subtleText(const char* fmt, ...);

// ---- layout ----

//A card: a raised surface with a hairline border. Always pair with cardEnd().
//'height' of 0 sizes to its contents.
bool cardBegin(const char* id, float height = 0.0f);
void cardEnd();

//Moves the cursor so an item of this width sits flush with the right edge.
void rightAlign(float itemWidth);

//Vertical space, in the same units everywhere.
void verticalSpace(float height);

//A faint horizontal rule with room around it.
void sectionBreak();

// ---- components ----

//A small coloured pill, for states like "earned" or a streak count.
void badge(const char* text, const ImVec4& colour);

//A low-emphasis button: text only until hovered. For secondary actions that
//should not compete with the primary one.
bool ghostButton(const char* label);

//A destructive variant of ghostButton.
bool dangerButton(const char* label);

//A progress bar in the accent colour, with the label drawn inside it.
void progress(float fraction, const std::string& overlay, float width = 0.0f);

//A headline figure with a caption under it. Tiles sit side by side on a grid of
//'width' columns, so call them one after another and then ImGui::NewLine() to
//close the row.
//Pass valueFont to draw the figure larger than the caption.
void statTile(const std::string& value, const char* caption, const ImVec4& colour, float width,
              ImFont* valueFont = nullptr);

} // namespace theme
