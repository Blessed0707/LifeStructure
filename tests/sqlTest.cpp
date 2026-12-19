#include "app.hpp"
#include "appPaths.hpp"
#include "dateUtils.hpp"
#include "habitContainer.hpp"
#include "habitStats.hpp"
#include "storage.hpp"
#include "table.hpp"
#include "timeUtils.hpp"
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

/*
    TestSuite
    Runs a storage round trip against a scratch database, reports what passed,
    then launches the real app so this stays usable as the run harness.

    Pass --checks-only to run the checks and exit without opening a window,
    which is what you want when you just need to know whether something broke.
*/

namespace
{

int failures = 0;

void check(bool condition, const std::string& what)
{
    std::cout << (condition ? "[pass] " : "[FAIL] ") << what << std::endl;
    if (!condition)
    {
        ++failures;
    }
}

void storageRoundTrip()
{
    const std::string scratch = "storageRoundTrip.db";
    std::remove(scratch.c_str()); //start from a clean file every run

    std::cout << "\n--- storage round trip ---" << std::endl;

    Storage database(scratch);
    Table<GoalEntry> goals(database.getDB());
    Table<JournalEntry> journal(database.getDB());

    GoalEntry goal(0, "Ship LifeStructure", currentTimeString(), "Release");
    check(goals.insert(goal), "a goal inserts");
    check(goal.id > 0, "insert writes the SQLite id back onto the entry");

    JournalEntry note(0, "Refactored the storage layer", Mood::Happy, currentTimeString());
    check(journal.insert(note), "a journal entry inserts");
    check(note.id > 0, "the journal entry gets an id too");

    std::vector<GoalEntry> loadedGoals;
    check(goals.load(loadedGoals), "goals load");
    check(loadedGoals.size() == 1, "one goal comes back");

    //Loading twice used to append, so every entry appeared again on each visit.
    check(goals.load(loadedGoals) && loadedGoals.size() == 1, "load() clears before filling");

    check(loadedGoals[0].id == goal.id, "ids survive the round trip");
    check(loadedGoals[0].content == "Ship LifeStructure", "content survives the round trip");
    check(loadedGoals[0].goalName == "Release", "goalName is persisted");
    check(!loadedGoals[0].time.empty(), "the stored timestamp comes back, not the load time");
    check(loadedGoals[0].time == goal.time, "the timestamp is the one that was written");

    std::vector<JournalEntry> loadedNotes;
    check(journal.load(loadedNotes) && loadedNotes.size() == 1, "one journal entry comes back");
    check(loadedNotes[0].mood == Mood::Happy, "mood survives the round trip");

    check(goals.deleteById(goal.id), "delete by real id succeeds");
    check(!goals.deleteById(goal.id), "deleting a missing id reports failure");
    check(goals.load(loadedGoals) && loadedGoals.empty(), "the table is empty after the delete");

    //The old scheme took ids from the vector's size, so deleting a row shifted
    //the id of every row after it and the in-memory ids stopped matching the
    //database. Real rowids stay put.
    GoalEntry first(0, "First goal", currentTimeString(), "A");
    GoalEntry second(0, "Second goal", currentTimeString(), "B");
    check(goals.insert(first) && goals.insert(second), "two more goals insert");
    check(first.id != second.id, "each row gets its own id");

    check(goals.deleteById(first.id), "the first of the two deletes");
    check(goals.load(loadedGoals) && loadedGoals.size() == 1, "one goal remains");
    check(loadedGoals[0].id == second.id, "the surviving goal keeps its original id");
    check(loadedGoals[0].content == "Second goal", "the right goal survived");

    std::remove(scratch.c_str());
}

void schemaMigration()
{
    const std::string scratch = "schemaMigration.db";
    std::remove(scratch.c_str());

    std::cout << "\n--- schema migration ---" << std::endl;

    //Build a database the way an older build of the app did: no goalName column.
    {
        SQLite::Database old(scratch, SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE);
        old.exec("CREATE TABLE Goals (id INTEGER PRIMARY KEY, content TEXT, time TEXT)");
        old.exec("INSERT INTO Goals (content, time) "
                 "VALUES ('An older goal', 'Mon Jan  1 00:00:00 2024')");
    }

    //Opening it should add the missing column instead of failing on the first insert.
    Storage database(scratch);
    Table<GoalEntry> goals(database.getDB());

    std::vector<GoalEntry> loaded;
    check(goals.load(loaded), "a database from an older build still loads");
    check(loaded.size() == 1, "the existing row survived the migration");
    check(loaded[0].content == "An older goal", "its content is intact");
    check(loaded[0].time == "Mon Jan  1 00:00:00 2024", "its original timestamp is intact");
    check(loaded[0].goalName.empty(), "the new column reads back empty for old rows");

    GoalEntry added(0, "A newer goal", currentTimeString(), "Named");
    check(goals.insert(added), "new goals insert into the migrated table");
    check(goals.load(loaded) && loaded.size() == 2, "both the old and new rows load");

    std::remove(scratch.c_str());
}

void dateChecks()
{
    std::cout << "\n--- dates ---" << std::endl;

    check(todayDate().size() == 10, "today is a YYYY-MM-DD string");
    check(addDays("2026-08-05", 1) == "2026-08-06", "a day steps forward");
    check(addDays("2026-08-05", -1) == "2026-08-04", "a day steps back");

    //mktime normalises out-of-range days, which is what makes these work
    //without any special cases in the code.
    check(addDays("2026-01-31", 1) == "2026-02-01", "a month boundary rolls over");
    check(addDays("2026-12-31", 1) == "2027-01-01", "a year boundary rolls over");
    check(addDays("2026-03-01", -1) == "2026-02-28", "stepping back into February works");
    check(addDays("2024-02-28", 1) == "2024-02-29", "a leap day exists in 2024");
    check(addDays("2026-02-28", 1) == "2026-03-01", "and does not in 2026");
    check(addDays("2026-08-05", 30) == "2026-09-04", "thirty days forward lands correctly");

    check(addDays("not a date", 1).empty(), "a bad date yields an empty string");
    check(prettyDate("2026-08-05") == "Wed Aug 05", "a date formats for display");
    check(prettyDate("nonsense") == "nonsense", "an unparseable date is passed through");

    // ---- weekday ----
    check(weekdayIndex("2026-08-05") == 3, "a Wednesday reports as 3");
    check(weekdayIndex("2026-08-09") == 0, "a Sunday reports as 0");
    check(weekdayIndex("2026-08-08") == 6, "a Saturday reports as 6");
    check(weekdayIndex("nonsense") == -1, "a bad date has no weekday");

    // ---- distance ----
    check(daysBetween("2026-08-05", "2026-08-05") == 0, "a date is zero days from itself");
    check(daysBetween("2026-08-05", "2026-08-12") == 7, "a week ahead is seven days");
    check(daysBetween("2026-08-12", "2026-08-05") == -7, "a week behind is negative");
    check(daysBetween("2026-01-31", "2026-02-01") == 1, "a month boundary is one day");
    check(daysBetween("2024-02-28", "2024-03-01") == 2, "a leap year adds the extra day");
    check(daysBetween("2026-02-28", "2026-03-01") == 1, "a non-leap year does not");

    //Daylight saving moves the clock an hour inside this range; the gap still
    //has to come out as whole days rather than losing one to truncation.
    check(daysBetween("2026-03-01", "2026-04-01") == 31, "a DST change does not eat a day");

    check(daysBetween("nonsense", "2026-08-05") == 0, "a bad date measures as zero");

    check(monthAbbrev("2026-08-05") == "Aug", "a month abbreviates");
    check(monthAbbrev("nonsense").empty(), "a bad date has no month");
}

void streakChecks()
{
    std::cout << "\n--- streaks ---" << std::endl;

    const std::string today = "2026-08-10";

    //No history at all.
    HabitStats none = computeStats({}, today);
    check(none.currentStreak == 0 && none.longestStreak == 0 && none.totalCompletions == 0,
          "a habit with no completions has no streak");

    //Five in a row ending today: the reward case the user asked for.
    const std::vector<std::string> fiveInARow = {"2026-08-06", "2026-08-07", "2026-08-08",
                                                 "2026-08-09", "2026-08-10"};
    HabitStats five = computeStats(fiveInARow, today);
    check(five.currentStreak == 5, "five consecutive days give a streak of five");
    check(five.longestStreak == 5, "and that is also the best run");
    check(five.totalCompletions == 5, "and five total days");

    //Not yet ticked off today. The streak earned up to yesterday must survive,
    //otherwise every habit would appear broken each morning.
    const std::vector<std::string> throughYesterday = {"2026-08-07", "2026-08-08", "2026-08-09"};
    check(computeStats(throughYesterday, today).currentStreak == 3,
          "an unfinished today keeps yesterday's streak");

    //Missing yesterday as well really is a broken streak.
    const std::vector<std::string> stale = {"2026-08-06", "2026-08-07"};
    check(computeStats(stale, today).currentStreak == 0,
          "missing both today and yesterday breaks the streak");
    check(computeStats(stale, today).longestStreak == 2, "but the best run is remembered");

    //A gap splits the runs; the best run is not the most recent one.
    const std::vector<std::string> gapped = {"2026-08-01", "2026-08-02",
                                             "2026-08-03", "2026-08-04",  //run of 4
                                             "2026-08-09", "2026-08-10"}; //run of 2, current
    HabitStats gap = computeStats(gapped, today);
    check(gap.currentStreak == 2, "a gap limits the current streak");
    check(gap.longestStreak == 4, "the best run survives the gap");
    check(gap.totalCompletions == 6, "every day still counts toward the total");

    //Duplicates must not inflate anything.
    const std::vector<std::string> duplicated = {"2026-08-09", "2026-08-10", "2026-08-10",
                                                 "2026-08-09"};
    HabitStats dupes = computeStats(duplicated, today);
    check(dupes.currentStreak == 2, "a duplicate day does not inflate the streak");
    check(dupes.totalCompletions == 2, "nor the total");

    //Order of input must not matter.
    const std::vector<std::string> shuffled = {"2026-08-10", "2026-08-07", "2026-08-09",
                                               "2026-08-08", "2026-08-06"};
    check(computeStats(shuffled, today).currentStreak == 5, "unsorted input gives the same answer");

    //A streak that runs across a month boundary.
    const std::vector<std::string> acrossMonths = {"2026-07-30", "2026-07-31", "2026-08-01"};
    check(computeStats(acrossMonths, "2026-08-01").currentStreak == 3,
          "a streak spans a month boundary");

    // ---- completion rate over a window ----
    //'gapped' holds 6 days spread over Aug 1-10, with 'today' being Aug 10.
    //A 7-day window counts today plus the 6 before it, so it reaches back to
    //Aug 4 inclusive and picks up Aug 4, 9 and 10.
    check(completionsInWindow(gapped, today, 7) == 3, "the window counts today plus six back");
    check(completionsInWindow(gapped, today, 6) == 2, "one day narrower drops Aug 4");
    check(completionsInWindow(gapped, today, 30) == 6, "a wider window catches them all");
    check(completionsInWindow(gapped, today, 1) == 1, "a window of one day is just today");
    check(completionsInWindow(gapped, today, 0) == 0, "an empty window counts nothing");
    check(completionsInWindow(gapped, today, -5) == 0, "so does a negative one");

    //Days outside the window must not be counted, and duplicates must not let
    //the count exceed the window it is a fraction of.
    check(completionsInWindow(duplicated, today, 7) == 2, "duplicates do not inflate the rate");
    check(completionsInWindow({}, today, 30) == 0, "a habit with no history scores zero");
    check(completionsInWindow({"2026-09-01"}, today, 30) == 0, "a future date is not counted");
}

void habitStorageChecks()
{
    const std::string scratch = "habitStorage.db";
    std::remove(scratch.c_str());

    std::cout << "\n--- habit storage ---" << std::endl;

    Storage database(scratch);
    Table<HabitEntry> habits(database.getDB());
    Table<HabitCompletion> completions(database.getDB());

    HabitEntry habit(0, "Read before bed", currentTimeString(), "Reading", 5, "New book");
    check(habits.insert(habit), "a habit inserts");
    check(habit.id > 0, "it gets a real id");

    std::vector<HabitEntry> loadedHabits;
    check(habits.load(loadedHabits) && loadedHabits.size() == 1, "the habit loads back");
    check(loadedHabits[0].habitName == "Reading", "its name survives");
    check(loadedHabits[0].targetStreak == 5, "its target streak survives");
    check(loadedHabits[0].reward == "New book", "its reward survives");
    check(loadedHabits[0].content == "Read before bed", "its description survives");

    //Three days of history for this habit.
    for (const std::string& day : {"2026-08-08", "2026-08-09", "2026-08-10"})
    {
        HabitCompletion done(0, habit.id, day);
        check(completions.insert(done), "a completion inserts for " + day);
    }

    std::vector<HabitCompletion> loadedLog;
    check(completions.load(loadedLog) && loadedLog.size() == 3, "all three days load back");
    check(loadedLog[0].habitId == habit.id, "a completion points at its habit");

    //The two tables together are what produce the streak.
    std::vector<std::string> dates;
    for (const HabitCompletion& done : loadedLog)
    {
        dates.push_back(done.doneOn);
    }
    check(computeStats(dates, "2026-08-10").currentStreak == 3,
          "stored history reproduces the streak after a reload");

    //Un-ticking a day removes exactly that row.
    check(completions.deleteById(loadedLog[0].id), "a completion can be taken back");
    check(completions.load(loadedLog) && loadedLog.size() == 2, "two days remain");

    std::remove(scratch.c_str());
}

/*
    Exposes the parts of HabitContainer that the checkbox and the delete box
    drive, so the write path can be checked without a window to click in. This
    is the logic that runs when a user ticks a habit off for the day.
*/
class HabitProbe : public HabitContainer
{
public:
    using HabitContainer::HabitContainer;

    using HabitContainer::datesFor;
    using HabitContainer::deleteEntry;
    using HabitContainer::isDoneOn;
    using HabitContainer::markDone;
    using HabitContainer::unmarkDone;

    //From EntryFeature, protected there for the same reason.
    using HabitContainer::addEntry;
    using HabitContainer::saveEntry;
};

void habitTrackingChecks()
{
    const std::string scratch = "habitTracking.db";
    std::remove(scratch.c_str());

    std::cout << "\n--- habit tracking (the checkbox path) ---" << std::endl;

    Storage database(scratch);
    Table<HabitEntry> habits(database.getDB());
    Table<HabitCompletion> completions(database.getDB());

    HabitProbe probe(habits, completions);

    //Two habits, so cascade deletion can be shown not to touch the other one.
    HabitEntry reading(0, "Read before bed", currentTimeString(), "Reading", 5, "New book");
    HabitEntry walking(0, "Walk after lunch", currentTimeString(), "Walking", 3, "Coffee");
    probe.saveEntry(reading);
    probe.saveEntry(walking);
    probe.addEntry(reading);
    probe.addEntry(walking);
    check(reading.id > 0 && walking.id > 0 && reading.id != walking.id,
          "two habits saved with distinct ids");

    const std::string today = todayDate();

    // ---- ticking a habit off ----
    check(!probe.isDoneOn(reading.id, today), "a new habit is not done today");

    probe.markDone(reading.id, today);
    check(probe.isDoneOn(reading.id, today), "ticking it off records today");

    //The row has to actually be in the database, not just the in-memory log.
    std::vector<HabitCompletion> stored;
    completions.load(stored);
    check(stored.size() == 1, "the tick-off reached the database");
    check(stored[0].habitId == reading.id && stored[0].doneOn == today,
          "and it points at the right habit on the right day");

    //Ticking twice in one day must not double-count: it would inflate the
    //total and could break the streak maths.
    probe.markDone(reading.id, today);
    completions.load(stored);
    check(stored.size() == 1, "ticking the same day twice adds nothing");

    // ---- un-ticking ----
    probe.unmarkDone(reading.id, today);
    check(!probe.isDoneOn(reading.id, today), "un-ticking clears today");
    completions.load(stored);
    check(stored.empty(), "and removes the row from the database");

    //Un-ticking a day that was never ticked should be a harmless no-op.
    probe.unmarkDone(reading.id, today);
    check(stored.empty(), "un-ticking an untouched day does nothing");

    // ---- a real streak, built the way the UI builds one ----
    for (int back = 4; back >= 0; --back)
    {
        probe.markDone(reading.id, addDays(today, -back));
    }
    probe.markDone(walking.id, today);

    check(probe.datesFor(reading.id).size() == 5, "five days recorded for the first habit");
    check(computeStats(probe.datesFor(reading.id), today).currentStreak == 5,
          "which the streak maths reads back as five in a row");
    check(computeStats(probe.datesFor(reading.id), today).currentStreak >= reading.targetStreak,
          "meeting the target earns the reward");

    // ---- deleting a habit takes its history with it ----
    check(probe.deleteEntry(reading.id), "the habit deletes");

    completions.load(stored);
    check(stored.size() == 1, "its five completion rows went with it");
    check(stored[0].habitId == walking.id, "and the other habit's history survived");
    check(probe.datesFor(reading.id).empty(), "the deleted habit has no dates left");
    check(probe.getEntryConSize() == 1, "one habit remains in memory");

    std::vector<HabitEntry> remaining;
    habits.load(remaining);
    check(remaining.size() == 1 && remaining[0].id == walking.id,
          "and one remains in the database");

    std::remove(scratch.c_str());
}

void formattingChecks()
{
    std::cout << "\n--- formatting ---" << std::endl;

    check(!currentTimeString().empty(), "the current time formats to something");
    check(currentTimeString().find('\n') == std::string::npos, "the trailing newline is stripped");
    check(moodToString(Mood::Sad) == "Sad", "moodToString round trips");
    check(stringToMood("Sad") == Mood::Sad, "stringToMood round trips");

    //This used to fall off the end of the function without returning.
    check(stringToMood("not a mood") == Mood::Neutral, "an unknown mood falls back to Neutral");

    // ---- reading a stamp back into a date ----
    check(dateFromStamp("Sat Dec 19 14:00:03 2026") == "2026-12-19", "a stamp yields its date");
    check(dateFromStamp("Wed Aug 05 09:01:00 2026") == "2026-08-05", "and so does another");
    check(dateFromStamp("").empty(), "an empty stamp yields no date");
    check(dateFromStamp("not a timestamp").empty(), "nor does a malformed one");

    //A stamp written now has to read back as today, which is the property the
    //summary counts actually depend on.
    check(dateFromStamp(currentTimeString()) == todayDate(), "a stamp written now reads as today");

    check(relativeDay(currentTimeString()) == "today", "a fresh stamp reads as today");
    check(relativeDay("not a timestamp") == "not a timestamp", "a bad stamp is passed through");
}

} // namespace

int main(int argc, char** argv)
{
    bool checksOnly = false;

    //--db lets you launch against a throwaway database instead of your real
    //one, which is handy for trying a feature out on seeded data.
    std::string dbPath = paths::defaultDatabasePath();

    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if (arg == "--checks-only")
        {
            checksOnly = true;
        }
        else if (arg == "--db" && i + 1 < argc)
        {
            dbPath = argv[++i];
        }
    }

    storageRoundTrip();
    schemaMigration();
    dateChecks();
    streakChecks();
    habitStorageChecks();
    habitTrackingChecks();
    formattingChecks();

    std::cout << "\n"
              << (failures == 0 ? "All checks passed." : "Some checks FAILED.") << std::endl;

    if (!checksOnly)
    {
        std::cout << "Starting LifeStructure on " << dbPath << "...\n" << std::endl;
        runLifeStructure(dbPath);
    }

    return failures == 0 ? 0 : 1;
}
