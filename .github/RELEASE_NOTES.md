LifeStructure is a self-improvement desktop app: a daily habit tracker with
streaks and rewards, a goals list, and a journal. Everything is stored locally
in SQLite — nothing is uploaded anywhere, and there is no account to make.

Designed and built by **[Blessed0707](https://github.com/Blessed0707)**.

## Download

| Your machine | File |
|---|---|
| Mac (Apple Silicon or Intel) | `LifeStructure-macOS-universal.zip` |
| Linux, 64-bit | `LifeStructure-linux-x86_64.tar.gz` |

The Mac download is a universal build, so it runs natively on both Apple
Silicon and Intel — there is nothing to choose between.

## Running it

**macOS** — unzip and drag `LifeStructure.app` to your Applications folder.
The first launch is blocked, because the app is not signed with a paid Apple
Developer certificate. To allow it:

1. Double-click the app. macOS refuses to open it.
2. Go to **System Settings → Privacy & Security** and scroll to **Security**.
3. Click **Open Anyway** next to the message about LifeStructure.

You only have to do this once; after that it opens with a double-click like any
other app. On macOS 14 and earlier you can skip the settings trip and
**right-click → Open** instead.

If you see *"LifeStructure is damaged and can't be opened"*, that is the same
download flag with a misleading message. Clear it with:

```bash
xattr -dr com.apple.quarantine /Applications/LifeStructure.app
```

**Linux** — extract the archive and run the launcher inside it:

```bash
tar -xzf LifeStructure-linux-x86_64.tar.gz
cd LifeStructure
./LifeStructure
```

Keep the `assets` folder next to the executable; the app loads its fonts from
there.

## Where your data lives

| Platform | Location |
|---|---|
| macOS | `~/Library/Application Support/LifeStructure/LifeStructure.db` |
| Linux | `~/.local/share/LifeStructure/LifeStructure.db` |

That file is your entire history. Copy it somewhere safe to back it up, or
delete it to start over.

## In this version

- Daily habit tracking with current and best streaks, a reward you set, and a
  target number of days to earn it
- Thirteen weeks of completion history per habit, shown as a grid
- Goals and a journal with mood, both with headline figures at the top
- Local SQLite storage that survives upgrades and migrates older databases
