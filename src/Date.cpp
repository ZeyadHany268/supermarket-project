#include "supermarket/Date.hpp"

#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

namespace supermarket {
namespace {

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int month, int year) {
    static const int table[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) return 29;
    return table[month - 1];
}

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's
// days_from_civil). Exact, so differences across months and leap years are right.
long long daysFromCivil(int year, int month, int day) {
    long long y = year;
    y -= month <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;                                     // [0, 399]
    const long long doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;  // [0, 365]
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;              // [0, 146096]
    return era * 146097 + doe - 719468;
}

std::vector<std::string> splitOn(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (char c : text) {
        if (c == separator) {
            parts.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    parts.push_back(current);
    return parts;
}

bool toInt(const std::string& text, int& out) {
    if (text.empty()) return false;
    std::size_t index = 0;
    bool negative = false;
    if (text[0] == '+' || text[0] == '-') {
        negative = text[0] == '-';
        index = 1;
    }
    if (index >= text.size()) return false;
    long long value = 0;
    for (; index < text.size(); ++index) {
        if (!std::isdigit(static_cast<unsigned char>(text[index]))) return false;
        value = value * 10 + (text[index] - '0');
        if (value > 1000000) return false;
    }
    out = static_cast<int>(negative ? -value : value);
    return true;
}

}  // namespace

Date unsetDate() { return Date{}; }

bool isUnset(const Date& date) {
    return date.day == 0 && date.month == 0 && date.year == 0;
}

bool isValidDate(const Date& date) {
    if (date.year < 1 || date.year > 9999) return false;
    if (date.month < 1 || date.month > 12) return false;
    const int lastDay = daysInMonth(date.month, date.year);
    return date.day >= 1 && date.day <= lastDay;
}

std::string formatDate(const Date& date) {
    if (isUnset(date)) return "-";
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%d/%d/%d", date.day, date.month, date.year);
    return buffer;
}

bool parseDate(const std::string& text, Date& out) {
    // Trim surrounding spaces.
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    const std::string trimmed = text.substr(begin, end - begin);
    if (trimmed.empty()) return false;

    char separator = 0;
    if (trimmed.find('/') != std::string::npos) {
        separator = '/';
    } else if (trimmed.find('-') != std::string::npos) {
        separator = '-';
    } else {
        return false;
    }

    const std::vector<std::string> parts = splitOn(trimmed, separator);
    if (parts.size() != 3) return false;

    Date parsed;
    int first = 0, second = 0, third = 0;
    if (!toInt(parts[0], first) || !toInt(parts[1], second) || !toInt(parts[2], third)) {
        return false;
    }
    if (parts[0].size() == 4) {  // yyyy-mm-dd
        parsed.year = first;
        parsed.month = second;
        parsed.day = third;
    } else {  // d/m/yyyy
        parsed.day = first;
        parsed.month = second;
        parsed.year = third;
    }
    if (!isValidDate(parsed)) return false;
    out = parsed;
    return true;
}

bool operator==(const Date& a, const Date& b) {
    return a.day == b.day && a.month == b.month && a.year == b.year;
}

bool operator!=(const Date& a, const Date& b) { return !(a == b); }

bool operator<(const Date& a, const Date& b) {
    if (a.year != b.year) return a.year < b.year;
    if (a.month != b.month) return a.month < b.month;
    return a.day < b.day;
}

int daysBetween(const Date& later, const Date& earlier) {
    if (isUnset(later) || isUnset(earlier)) return 0;
    const long long difference =
        daysFromCivil(later.year, later.month, later.day) -
        daysFromCivil(earlier.year, earlier.month, earlier.day);
    return static_cast<int>(difference);
}

}  // namespace supermarket
