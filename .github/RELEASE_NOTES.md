LifeStructure is a self-improvement desktop app: a daily habit tracker with
streaks and rewards, a goals list, and a journal. Everything is stored locally
in SQLite — nothing is uploaded anywhere, and there is no account to make.

## Download

| Your machine | File |
|---|---|
| Mac, Apple Silicon (M1 and later) | `LifeStructure-macOS-arm64.zip` |
| Mac, Intel | `LifeStructure-macOS-x86_64.zip` |
| Linux, 64-bit | `LifeStructure-linux-x86_64.tar.gz` |

Not sure which Mac you have? Apple menu → About This Mac. "Apple M1" or later
means Apple Silicon.

## Running it

**macOS** — unzip, drag `LifeStructure.app` to your Applications folder, then
**right-click it and choose Open** the first time. A plain double-click is
refused, because the app is not signed with a paid Apple Developer certificate.
Right-click → Open gives you the same warning with an Open button on it. You
only have to do this once.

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
