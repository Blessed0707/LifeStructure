#include "dateUtils.hpp"
#include <cstdio>
#include <ctime>

namespace
{

//Writes a std::tm back out as YYYY-MM-DD.
std::string formatDate(const std::tm& t)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1,
                  t.tm_mday);
    return buffer;
}

//Fills a std::tm from a YYYY-MM-DD string. The time is set to midday on
//purpose: a daylight-saving shift of an hour either way then cannot push the
//date onto the day before or after.
bool parseDate(const std::string& date, std::tm& out)
{
    int year = 0;
    int month = 0;
    int day = 0;
    if (std::sscanf(date.c_str(), "%4d-%2d-%2d", &year, &month, &day) != 3)
    {
        return false;
    }
    if (month < 1 || month > 12 || day < 1 || day > 31)
    {
        return false;
    }

    out = std::tm{};
    out.tm_year = year - 1900;
    out.tm_mon = month - 1;
    out.tm_mday = day;
    out.tm_hour = 12;
    out.tm_isdst = -1; //let mktime work out whether DST applies
    return true;
}

} // namespace

std::string todayDate()
{
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    return formatDate(local);
}

std::string addDays(const std::string& date, int days)
{
    std::tm t{};
    if (!parseDate(date, t))
    {
        return "";
    }

    //mktime normalises the struct in place, so an out-of-range day such as
    //"the 32nd of January" is rolled into the next month for us. That is what
    //makes month and year boundaries work without any special cases.
    t.tm_mday += days;
    if (std::mktime(&t) == static_cast<std::time_t>(-1))
    {
        return "";
    }

    return formatDate(t);
}

std::string prettyDate(const std::string& date)
{
    std::tm t{};
    if (!parseDate(date, t))
    {
        return date;
    }

    //mktime also fills in tm_wday, which strftime needs for "%a".
    if (std::mktime(&t) == static_cast<std::time_t>(-1))
    {
        return date;
    }

    char buffer[32];
    if (std::strftime(buffer, sizeof(buffer), "%a %b %d", &t) == 0)
    {
        return date;
    }
    return buffer;
}

int weekdayIndex(const std::string& date)
{
    std::tm t{};
    if (!parseDate(date, t))
    {
        return -1;
    }

    //tm_wday is only filled in once mktime has normalised the struct.
    if (std::mktime(&t) == static_cast<std::time_t>(-1))
    {
        return -1;
    }
    return t.tm_wday;
}

int daysBetween(const std::string& from, const std::string& to)
{
    std::tm a{};
    std::tm b{};
    if (!parseDate(from, a) || !parseDate(to, b))
    {
        return 0;
    }

    const std::time_t first = std::mktime(&a);
    const std::time_t second = std::mktime(&b);
    if (first == static_cast<std::time_t>(-1) || second == static_cast<std::time_t>(-1))
    {
        return 0;
    }

    //Both are pinned to midday, so the gap is always within a few seconds of a
    //whole number of days even across a daylight-saving change. Rounding
    //absorbs that hour rather than letting it truncate a day away.
    const double seconds = std::difftime(second, first);
    return static_cast<int>((seconds / 86400.0) + (seconds < 0 ? -0.5 : 0.5));
}

std::string monthAbbrev(const std::string& date)
{
    std::tm t{};
    if (!parseDate(date, t))
    {
        return "";
    }
    if (std::mktime(&t) == static_cast<std::time_t>(-1))
    {
        return "";
    }

    char buffer[8];
    if (std::strftime(buffer, sizeof(buffer), "%b", &t) == 0)
    {
        return "";
    }
    return buffer;
}
