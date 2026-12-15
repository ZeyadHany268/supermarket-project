// Calendar dates as the supermarket system uses them: day / month / year.
//
// The original project stored a bare {day, month, year} struct and compared
// expiry dates with the approximation "(y2-y1)*365 + (m2-m1)*30 + (d2-d1)".
// The arithmetic here is exact; the 30-day window it feeds is unchanged.
#pragma once

#include <ostream>
#include <string>

namespace supermarket {

struct Date {
    int day = 0;
    int month = 0;
    int year = 0;
};

// A date that was never filled in (0/0/0). Legacy data files contain these for
// rows the old program wrote with missing fields, so the model tolerates them
// instead of throwing the record away.
Date unsetDate();
bool isUnset(const Date& date);

// True when the date names a real calendar day.
bool isValidDate(const Date& date);

// "5/3/2025", the format the old console output used.
std::string formatDate(const Date& date);

// Accepts "5/3/2025", "5-3-2025" and "2025-03-05". Returns false when the text
// is not a real date.
bool parseDate(const std::string& text, Date& out);

bool operator==(const Date& a, const Date& b);
bool operator!=(const Date& a, const Date& b);
bool operator<(const Date& a, const Date& b);

// Whole days from `earlier` to `later`; negative when later < earlier.
// Returns 0 when either date is unset.
int daysBetween(const Date& later, const Date& earlier);

// Printing support, used by tests and diagnostics.
inline std::ostream& operator<<(std::ostream& stream, const Date& date) {
    return stream << formatDate(date);
}

}  // namespace supermarket
