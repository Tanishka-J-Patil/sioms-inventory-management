#include "sioms/domain/Date.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <ostream>
#include <sstream>
#include <iomanip>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    if (year < 1900 || year > 9999 || month < 1 || month > 12) {
        throw InvalidQuantityException("Invalid date year/month: " + std::to_string(year) + "-" +
                                       std::to_string(month));
    }
    const int maxDay = daysInMonth(year, month);
    if (day < 1 || day > maxDay) {
        throw InvalidQuantityException("Invalid day " + std::to_string(day) + " for " +
                                       std::to_string(year) + "-" + std::to_string(month));
    }
}

Date Date::parse(const std::string& isoDate) {
    if (isoDate.size() != 10 || isoDate[4] != '-' || isoDate[7] != '-') {
        throw InvalidQuantityException("Date must be YYYY-MM-DD, got: " + isoDate);
    }
    for (std::size_t i = 0; i < isoDate.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (isoDate[i] < '0' || isoDate[i] > '9') {
            throw InvalidQuantityException("Date contains non-digit: " + isoDate);
        }
    }
    const int y = std::stoi(isoDate.substr(0, 4));
    const int m = std::stoi(isoDate.substr(5, 2));
    const int d = std::stoi(isoDate.substr(8, 2));
    return Date(y, m, d);
}

Date Date::today() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &t);
#else
    localtime_r(&t, &localTm);
#endif
    return Date(localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday);
}

std::string Date::toString() const {
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << year_ << '-' << std::setw(2) << std::setfill('0')
        << month_ << '-' << std::setw(2) << std::setfill('0') << day_;
    return oss.str();
}

std::string Date::toCompactString() const {
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << year_ << std::setw(2) << std::setfill('0')
        << month_ << std::setw(2) << std::setfill('0') << day_;
    return oss.str();
}

Date Date::addDays(int days) const {
    return fromSerialDays(toSerialDays() + static_cast<std::int64_t>(days));
}

int Date::daysUntil(const Date& other) const {
    return static_cast<int>(other.toSerialDays() - toSerialDays());
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}

bool Date::operator<(const Date& other) const {
    if (year_ != other.year_) {
        return year_ < other.year_;
    }
    if (month_ != other.month_) {
        return month_ < other.month_;
    }
    return day_ < other.day_;
}

bool Date::operator<=(const Date& other) const {
    return *this < other || *this == other;
}

bool Date::operator>(const Date& other) const {
    return other < *this;
}

bool Date::operator>=(const Date& other) const {
    return other <= *this;
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month) {
    static constexpr int kDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[month - 1];
}

std::int64_t Date::toSerialDays() const {
    // Howard Hinnant's civil-from-days algorithm (proleptic Gregorian).
    std::int64_t y = static_cast<std::int64_t>(year_) - (month_ <= 2 ? 1 : 0);
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const std::int64_t yoe = y - era * 400;
    const std::int64_t m = static_cast<std::int64_t>(month_);
    const std::int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + day_ - 1;
    const std::int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date Date::fromSerialDays(std::int64_t serial) {
    const std::int64_t z = serial + 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const std::int64_t doe = z - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t y = yoe + era * 400;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int m = static_cast<int>(mp + (mp < 10 ? 3 : -9));
    const int fullYear = static_cast<int>(y + (m <= 2 ? 1 : 0));
    return Date(fullYear, m, d);
}

std::ostream& operator<<(std::ostream& os, const Date& date) {
    os << date.toString();
    return os;
}

}  // namespace sioms
