#pragma once
#include <string>

/*
    Calendar dates, as "YYYY-MM-DD" strings.

    Habits are tracked per day, not per instant, so they need a different type
    from timeUtils.hpp -- that one formats a moment for display, this one does
    arithmetic on days. ISO-8601 is used because those strings sort
    chronologically as plain text, which makes "the day before this one" and
    "is this date in the set" cheap without any date type at all.
*/

//Today, in the machine's local time zone.
std::string todayDate();

//The date 'days' before (negative) or after (positive) the given one.
//Returns "" if the input is not a valid YYYY-MM-DD date.
std::string addDays(const std::string& date, int days);

//"2026-08-05" -> "Wed Aug 05". Returns the input unchanged if it cannot parse.
std::string prettyDate(const std::string& date);

//Day of the week, 0 = Sunday through 6 = Saturday. -1 if the date is invalid.
int weekdayIndex(const std::string& date);

//Whole days from 'from' to 'to'; negative if 'to' is the earlier one.
//Returns 0 if either date is invalid.
int daysBetween(const std::string& from, const std::string& to);

//"2026-08-05" -> "Aug". Empty if the date is invalid.
std::string monthAbbrev(const std::string& date);
