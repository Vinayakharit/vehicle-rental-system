#ifndef DATE_H
#define DATE_H
#include <string>

// Small date helpers. Dates are kept as "YYYY-MM-DD" strings so that
// string comparison gives the same order as calendar comparison.
namespace DateUtil {
    bool isValid(const std::string& d);        // format and real calendar date
    long toDays(const std::string& d);         // days since 1970-01-01
    std::string today();                       // local date of the server
    int daysInclusive(const std::string& from, const std::string& to);
}

#endif
