#include "timeUtils.hpp"
#include "dateUtils.hpp"
#include <cstdio>

std::string formatTime(std::time_t t)
{
    //ctime() returns nullptr for values it cannot represent, and constructing
    //a std::string from nullptr is undefined behaviour, so the result has to
    //be checked before it is used.
    const char* text = std::ctime(&t);
    if (text == nullptr)
    {
        return "";
    }

    std::string formatted(text);
    if (!formatted.empty() && formatted.back() == '\n')
    {
        formatted.pop_back(); //remove the newline ctime() appends
    }
    return formatted;
}

std::string currentTimeString()
{
    return formatTime(std::time(nullptr));
}

std::string dateFromStamp(const std::string& stamp)
{
    //The stamp is whatever ctime() produced: "Sat Dec 19 14:00:03 2026".
    //strptime is told the exact shape rather than guessing, so anything else --
    //an empty field, a row written by an older build -- fails cleanly.
    std::tm parsed{};
    const char* end = strptime(stamp.c_str(), "%a %b %d %H:%M:%S %Y", &parsed);
    if (end == nullptr)
    {
        return "";
    }

    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", parsed.tm_year + 1900,
                  parsed.tm_mon + 1, parsed.tm_mday);
    return buffer;
}

std::string relativeDay(const std::string& stamp)
{
    const std::string date = dateFromStamp(stamp);
    if (date.empty())
    {
        return stamp;
    }

    const int age = daysBetween(date, todayDate());

    //Past a week the count stops meaning anything, and a date is easier to
    //place. Future stamps fall through to the date too.
    if (age < 0 || age > 7)
    {
        return prettyDate(date);
    }
    if (age == 0)
    {
        return "today";
    }
    if (age == 1)
    {
        return "yesterday";
    }

    return std::to_string(age) + " days ago";
}
