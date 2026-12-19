#pragma once
#include <ctime>
#include <string>

/*
    Timestamp formatting.

    These are free functions rather than members of Entry because formatting a
    time is not behaviour that belongs to an entry -- a value goes in and a
    value comes out. Making it a member forced call sites to build a throwaway
    Entry just to get at it.
*/

//Converts a time_t into a human readable string.
//Returns an empty string for values ctime() cannot represent.
std::string formatTime(std::time_t t);

//The current wall-clock time, already formatted.
std::string currentTimeString();

//Reads a stamp written by formatTime() back into a "YYYY-MM-DD" calendar date,
//so entries saved with a timestamp can be grouped by day. Returns "" if the
//stamp is not in that format -- older rows and hand-edited ones included.
std::string dateFromStamp(const std::string& stamp);

//A stamp as "today", "yesterday", "3 days ago", or the plain date once it is
//far enough back for a count of days to stop being useful. Falls back to the
//stamp itself if it cannot be read.
std::string relativeDay(const std::string& stamp);
