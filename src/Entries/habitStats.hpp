#pragma once
#include <string>
#include <vector>

/*
    Streak maths for one habit.

    Deliberately a free function over plain dates rather than a method on
    HabitContainer: it touches no database and no ImGui, so it can be tested
    directly. Streak rules are where habit trackers get subtly wrong, and this
    is the only place they live.
*/
struct HabitStats
{
    //Consecutive days ending today, or ending yesterday if today is not ticked
    //off yet. 0 once the run is broken.
    int currentStreak = 0;

    //The best run the habit has ever had.
    int longestStreak = 0;

    //Distinct days the habit was completed.
    int totalCompletions = 0;
};

/*
    'dates' are the completion dates for a single habit as YYYY-MM-DD, in any
    order; duplicates are ignored. 'today' is passed in rather than read from
    the clock so the behaviour is testable.

    A habit not yet ticked off today keeps the streak it earned up to
    yesterday, which is what every habit tracker does -- losing your streak at
    midnight because the day is not over yet would be wrong.
*/
HabitStats computeStats(const std::vector<std::string>& dates, const std::string& today);

/*
    How many of the last 'window' days, counting today as one of them, the habit
    was completed on. Distinct days only, so a duplicated row cannot push the
    count above the window.
*/
int completionsInWindow(const std::vector<std::string>& dates, const std::string& today,
                        int window);
