#!/usr/bin/env python3
"""Create a demo database with habits in interesting states.

Useful for looking at the Habits screen without spending a week ticking boxes,
and for checking the streak display against known-good data.

    python3 scripts/seed-demo.py build/demo.db
    cd build && ./TestSuite --db demo.db

Dates are anchored to today, so the seeded streaks stay meaningful whenever it
is run. Deletes and recreates the file it is given.
"""

import datetime
import os
import sqlite3
import sys

# name, description, target streak, reward, days-ago that were completed
HABITS = [
    ("Reading", "Read 20 pages before bed", 5, "New book",
     [0, 1, 2, 3, 4, 5]),          # 6 in a row ending today -> reward earned
    ("Walking", "Walk after lunch", 3, "Nice coffee",
     [4, 5]),                      # ended days ago -> current 0, best 2
    ("Guitar", "Practice 15 minutes", 7, "New strings",
     [1, 2, 3]),                   # 3 up to yesterday, today still open
    ("Water", "Drink 2 litres", 10, "Fancy water bottle",
     []),                          # never started
]


def seed(path):
    if os.path.exists(path):
        os.remove(path)

    db = sqlite3.connect(path)

    # Matches EntryMapping<HabitEntry> and EntryMapping<HabitCompletion>.
    # Table<T> adds any column missing from an older file, so this only has to
    # be close enough to open.
    db.execute(
        "CREATE TABLE Habits ("
        "id INTEGER PRIMARY KEY, content TEXT, time TEXT, "
        "habitName TEXT, targetStreak INTEGER, reward TEXT)"
    )
    db.execute(
        "CREATE TABLE HabitCompletions ("
        "id INTEGER PRIMARY KEY, habitId INTEGER, doneOn TEXT)"
    )

    today = datetime.date.today()
    stamp = today.strftime("%a %b %d %H:%M:%S %Y")

    for name, description, target, reward, days_ago in HABITS:
        cursor = db.execute(
            "INSERT INTO Habits (content, time, habitName, targetStreak, reward) "
            "VALUES (?, ?, ?, ?, ?)",
            (description, stamp, name, target, reward),
        )
        habit_id = cursor.lastrowid

        for offset in days_ago:
            day = (today - datetime.timedelta(days=offset)).isoformat()
            db.execute(
                "INSERT INTO HabitCompletions (habitId, doneOn) VALUES (?, ?)",
                (habit_id, day),
            )

    db.commit()
    db.close()

    print(f"Seeded {path} with {len(HABITS)} habits.")
    print("  Reading  6 days running, reward earned")
    print("  Walking  streak broken, best was 2")
    print("  Guitar   3 days up to yesterday, today still open")
    print("  Water    no history yet")


if __name__ == "__main__":
    seed(sys.argv[1] if len(sys.argv) > 1 else "build/demo.db")
