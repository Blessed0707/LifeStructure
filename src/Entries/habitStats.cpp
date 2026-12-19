#include "habitStats.hpp"
#include "dateUtils.hpp"
#include <set>

HabitStats computeStats(const std::vector<std::string>& dates, const std::string& today)
{
    //A set both removes duplicate days and sorts them. YYYY-MM-DD sorts
    //chronologically as plain text, so no date type is needed here.
    const std::set<std::string> days(dates.begin(), dates.end());

    HabitStats stats;
    stats.totalCompletions = static_cast<int>(days.size());

    //Longest run: walk the sorted days and count how many are each exactly one
    //day after the previous one.
    int run = 0;
    std::string previous;
    for (const std::string& day : days)
    {
        if (!previous.empty() && addDays(previous, 1) == day)
        {
            ++run;
        }
        else
        {
            run = 1;
        }

        if (run > stats.longestStreak)
        {
            stats.longestStreak = run;
        }
        previous = day;
    }

    //Current run: start from today if it is already done, otherwise from
    //yesterday, so an unfinished day does not count as a broken streak.
    const std::string anchor = days.count(today) ? today : addDays(today, -1);

    std::string day = anchor;
    while (!day.empty() && days.count(day))
    {
        ++stats.currentStreak;
        day = addDays(day, -1);
    }

    return stats;
}

int completionsInWindow(const std::vector<std::string>& dates, const std::string& today, int window)
{
    if (window <= 0)
    {
        return 0;
    }

    const std::set<std::string> days(dates.begin(), dates.end());

    //The window runs from 'window - 1' days ago up to today inclusive. Dates
    //are compared as strings, which is valid because ISO-8601 sorts
    //chronologically, and it avoids parsing every stored date.
    const std::string oldest = addDays(today, -(window - 1));
    if (oldest.empty())
    {
        return 0;
    }

    int count = 0;
    for (const std::string& day : days)
    {
        if (day >= oldest && day <= today)
        {
            ++count;
        }
    }
    return count;
}
