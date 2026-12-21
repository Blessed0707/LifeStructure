# LifeStructure

[![build](https://github.com/Blessed0707/LifeStructure/actions/workflows/build.yml/badge.svg)](https://github.com/Blessed0707/LifeStructure/actions/workflows/build.yml)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)

A desktop self-improvement app in C++17 — journaling, goal tracking, and habit
streaks in one place, with everything saved to a local SQLite database.

**A project by [Blessed0707](https://github.com/Blessed0707).**

Built with [Dear ImGui](https://github.com/ocornut/imgui) and
[GLFW](https://github.com/glfw/glfw) for the interface, and
[SQLiteCpp](https://github.com/SRombauts/SQLiteCpp) for storage. No server, no
account, no network — the database is a file on your machine.

---

## Download

Grab the latest build from the
[**Releases page**](https://github.com/Blessed0707/LifeStructure/releases/latest)
— no compiler needed.

| Your machine | File |
|---|---|
| Mac (Apple Silicon or Intel) | `LifeStructure-macOS-universal.zip` |
| Linux, 64-bit | `LifeStructure-linux-x86_64.tar.gz` |

**macOS** — unzip and drag `LifeStructure.app` to Applications. The first
launch is blocked, because the app is not signed with a paid Apple Developer
certificate. Double-click it once, then go to **System Settings → Privacy &
Security** and click **Open Anyway** in the Security section. Once only; after
that it opens normally. (On macOS 14 and earlier, **right-click → Open** does
the same thing without the settings trip.) If macOS instead claims the app is
"damaged", clear the download flag with
`xattr -dr com.apple.quarantine /Applications/LifeStructure.app`.

**Linux** — extract and run the executable inside. Keep the `assets` folder
beside it, which is where the app loads its fonts from.

Prefer to build it yourself? See [Building](#building) below.

---

## Features

**Journal** — Write dated entries and tag each with a mood (Happy / Neutral /
Sad). Past entries are listed with their mood and timestamp.

**Goals** — Record goals with a name and a description, and review them as a
list.

**Habits** — The main event. Create a habit, set how many days in a row earn a
reward, and write in what that reward is. Then tick it off each day:

- A checkbox for today, per habit
- **Current streak** — consecutive days, which survives an unfinished today
  (not having ticked today yet keeps yesterday's streak rather than zeroing it)
- **Best streak** and total days completed
- A progress bar toward the reward, and a "Reward earned" state once the target
  is hit
- Thirteen weeks of history as a weekday-by-week grid, with today ringed and a
  tooltip on every day
- A thirty-day completion rate alongside the streak figures

Every tick-off is stored as its own dated row, so history is real — streaks are
computed from it rather than kept as a counter that can't be audited.

---

## Building

Requires **CMake 3.10+** and a **C++17** compiler. ImGui, GLFW and SQLiteCpp are
fetched automatically by CMake — there is nothing to install by hand.

```bash
git clone https://github.com/Blessed0707/LifeStructure.git
cd LifeStructure

cmake -S . -B build
cmake --build build -j
```

On Linux you will also need the usual windowing headers:

```bash
sudo apt-get install libgl1-mesa-dev libx11-dev libxrandr-dev \
     libxinerama-dev libxcursor-dev libxi-dev libxkbcommon-dev pkg-config
```

### Running

```bash
cd build
./LifeStructure
```

Runs from any directory — fonts are resolved relative to the executable, not the
shell's working directory.

Your data is **not** kept in `build/`, so deleting the build directory cannot
destroy it:

| Platform | Database |
|---|---|
| macOS | `~/Library/Application Support/LifeStructure/LifeStructure.db` |
| Linux | `$XDG_DATA_HOME/LifeStructure/`, else `~/.local/share/LifeStructure/` |
| Windows | `%APPDATA%\LifeStructure\` |

The path is printed on startup. A database left beside the executable by an
older build is copied across on first run, so upgrading does not abandon
existing entries.

### Editing in VS Code

`.vscode/tasks.json` and `launch.json` are committed, so **Build** (`Cmd+Shift+B`)
and the debug configurations work after a clone. The build task re-runs CMake
first, which matters because `CMakeLists.txt` globs `src/*.cpp` at configure
time — a newly added `.cpp` is invisible to the build until CMake runs again.

IntelliSense reads `build/compile_commands.json`, written by CMake, so headers
resolve exactly as they do in a real compile. Configure once before expecting
includes to resolve.

> If the C/C++ extension ever offers to generate a build task for you, decline
> it. It writes a "compile the active file" task that invokes `clang` on one
> source file with no include paths, which cannot build this project and will
> fail on the first `#include`.

### Tests

```bash
cd build
./TestSuite --checks-only     # run the checks and exit
./TestSuite                   # run the checks, then launch the app
./TestSuite --db scratch.db   # launch against a throwaway database
```

`--checks-only` opens no window, which is what CI uses.

---

## Architecture

The guiding idea is that **adding a feature should not mean copying a feature.**
Two generic pieces carry most of the weight.

### `Table<T>` — one database layer for every entry type

[`src/storage/table.hpp`](src/storage/table.hpp) handles create, insert, load
and delete for any type that has an `EntryMapping<T>` specialization in
[`src/storage/entryMapping.hpp`](src/storage/entryMapping.hpp). A mapping is
three strings and two small functions:

```cpp
template <>
struct EntryMapping<GoalEntry>
{
    static constexpr const char* table   = "Goals";
    static constexpr const char* schema  = "content TEXT, time TEXT, goalName TEXT";
    static constexpr const char* columns = "content, time, goalName";

    static void bind(SQLite::Statement& s, const GoalEntry& e);
    static GoalEntry fromRow(SQLite::Statement& q);
};
```

No feature writes SQL. `Table<T>` derives the statements from those strings, and
on startup it compares the live schema against `schema` and issues
`ALTER TABLE ADD COLUMN` for anything missing, so a database written by an older
build still opens.

### `EntryFeature<T>` — one screen for every list-shaped feature

[`src/Core/entryFeature.hpp`](src/Core/entryFeature.hpp) owns the screen
skeleton — heading, editor card, save, the list, the delete box — and calls into
the derived class for the four things that actually differ:

```cpp
virtual void drawEditor()                 = 0;  // which input widgets
virtual T    buildEntry() const           = 0;  // widgets -> entry
virtual void clearEditor()                = 0;  // reset after save
virtual void drawEntry(const T& entry)    = 0;  // one row in the list
```

This is the Template Method pattern, and it is worth contrasting with `Feature`:

| Type | Role |
|---|---|
| `Feature` | Pure interface. `GuiApp` holds `vector<unique_ptr<Feature>>` and drives any screen without knowing which it is. |
| `EntryFeature<T>` | Shared implementation. Siblings share a body, not just a shape. |

Entry types themselves (`GoalEntry`, `JournalEntry`, `HabitEntry`) are plain
structs with public fields and no virtual functions — nothing in the project
holds an `Entry*`, so there is nothing to dispatch through.

### Adding a feature

1. A struct in `src/Entries/` with the fields it needs
2. An `EntryMapping<T>` specialization
3. A container in `src/Containers/` deriving `EntryFeature<T>`, implementing the
   four hooks
4. Two lines in [`src/app.cpp`](src/app.cpp)

No storage class, no `render()`, no save/load/delete code.

---

## Project layout

```
src/
  main.cpp              entry point
  app.cpp/.hpp          opens the database, wires features into the GUI

  Core/
    feature.hpp         the interface GuiApp drives every screen through
    entryFeature.hpp    the shared screen skeleton (Template Method)
    entry.hpp/.cpp      fields common to every entry type

  Entries/              plain data, no SQL and no UI
    goalEntry, journalEntry, habitEntry, habitCompletion
    habitStats.hpp/.cpp streak maths, as a pure testable function

  Containers/           one per feature: the four hooks and nothing else
    goalContainer, journalContainer, habitContainer

  storage/
    storage.hpp         owns the SQLite database handle
    table.hpp           generic table access for any mapped type
    entryMapping.hpp    how each type maps onto its table

  Gui/
    GuiApp.cpp/.hpp     window, ImGui context, sidebar shell
    theme.cpp/.hpp      the whole palette and spacing, in one place

  Utils/
    timeUtils           formats a moment for display
    dateUtils           calendar-day arithmetic for habit tracking
    inputUtils          validated terminal input

tests/
  sqlTest.cpp           storage round trips, streak rules, date arithmetic
```

---

## Testing

`TestSuite` is a single executable with no framework, covering the places where
bugs actually hide:

- **Storage round trips** — every field survives a save and reload; ids come
  from SQLite and stay stable when other rows are deleted
- **Schema migration** — a database built by an older version still opens and
  keeps its data
- **Streak rules** — gaps (best run is not the current run), duplicate days,
  unsorted input, streaks spanning month boundaries, and the unfinished-today
  rule
- **Date arithmetic** — month and year rollover, leap years, invalid input

---

## Known gaps

Honest about what is not done:

- `src/TerminalUI/` and `JournalContainer::menu()` are a partial terminal
  interface from before the GUI existed. Still compiles, no longer reachable
  from the app.
- Entries cannot be edited after they are written, only added and deleted.
- Rewards are a target and a line of text, not claimable history.
- No search or filtering over past entries.

---

## Author

LifeStructure is written and maintained by
**[Blessed0707](https://github.com/Blessed0707)**.

Issues and suggestions are welcome on the
[issue tracker](https://github.com/Blessed0707/LifeStructure/issues).

---

## License

MIT — see [LICENSE](LICENSE). Copyright © 2026 Blessed0707.

The bundled [Chivo](https://fonts.google.com/specimen/Chivo) typeface is used
under the SIL Open Font License; its licence travels with the font files in
`assets/fonts/Chivo/OFL.txt`.
