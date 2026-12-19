#pragma once
#include "entryFeature.hpp"
#include "habitEntry.hpp"
#include "habitCompletion.hpp"
#include "habitStats.hpp"
#include <string>
#include <vector>

/*
    HabitContainer
    The Habits screen: a daily checklist.

    The structural half -- holding the habits, saving, loading, the delete box,
    the back button -- comes from EntryFeature<HabitEntry>, exactly like Goals
    and Journal. What makes Habits different is that it owns a SECOND table:
    every tick-off is a HabitCompletion row, so progress survives across days
    instead of being a counter with no history.

    The whole completion log is read into memory on load. For a personal
    tracker that is a few thousand rows at most, so streaks are worked out in
    C++ rather than in SQL -- which keeps Table<T> free of query building and
    keeps the streak rules in one testable function (habitStats.hpp).
*/
class HabitContainer : public EntryFeature<HabitEntry>
{
public:
    HabitContainer(Table<HabitEntry>& habits, Table<HabitCompletion>& completions)
        : EntryFeature<HabitEntry>(habits), completionStore(completions)
    {
    }

    std::string name() const override;

    //Loads the habits and their completion history together.
    bool loadStorage() override;

protected:
    std::string subtitle() const override;
    std::string entryNoun() const override;

    void drawEditor() override;
    HabitEntry buildEntry() const override;
    void clearEditor() override;
    void drawEntry(const HabitEntry& entry) override;

    //A band of headline figures above the checklist.
    void drawSummary() override;

    //Also clears the habit's completion rows, which would otherwise be left
    //behind pointing at an id that no longer exists.
    bool deleteEntry(int id) override;

    // ---- completion log ----
    //Protected rather than private so the checks in tests/ can drive the same
    //code the checkbox drives, without needing a window to click in.

    //Returns the matching row, or nullptr if the habit was not done that day.
    const HabitCompletion* findCompletion(int habitId, const std::string& day) const;
    bool isDoneOn(int habitId, const std::string& day) const;

    //Write a tick-off, or take one back. Both keep the database and the
    //in-memory log in step.
    void markDone(int habitId, const std::string& day);
    void unmarkDone(int habitId, const std::string& day);

    //Every day this habit was completed.
    std::vector<std::string> datesFor(int habitId) const;

private:
    Table<HabitCompletion>& completionStore;

    //Every completion row, for every habit.
    std::vector<HabitCompletion> completionLog;

    //Editor state. contentBuffer (the description) is inherited.
    char nameBuffer[128] = "";
    char rewardBuffer[256] = "";
    int targetInput = 5;

    //How many weeks of history the grid shows, and how wide that makes it.
    static constexpr int kHistoryWeeks = 13;
    static float historyGridWidth();

    //Draws kHistoryWeeks of history as a weekday-by-week grid, the way a
    //contribution graph does: a quarter of a year readable at a glance, in the
    //horizontal space a wide card has going spare.
    void drawHistoryGrid(int habitId, const std::string& today) const;

    //Draws streak counts and progress toward the reward.
    void drawProgress(const HabitEntry& entry, const HabitStats& stats) const;

    //A line of small figures under the progress bar.
    void drawHabitFigures(int habitId, const HabitStats& stats, const std::string& today) const;
};
