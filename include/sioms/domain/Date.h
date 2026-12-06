#ifndef SIOMS_DOMAIN_DATE_H
#define SIOMS_DOMAIN_DATE_H

#include <cstdint>
#include <iosfwd>
#include <string>

namespace sioms {

/**
 * @brief Validated calendar date (YYYY-MM-DD) used across all business logic.
 */
class Date {
public:
    /** @brief Constructs default date 1970-01-01. */
    Date() = default;

    /**
     * @brief Constructs and validates a calendar date.
     * @param year Full year (e.g., 2026).
     * @param month Month 1..12.
     * @param day Day 1..31 (validated against month & leap year).
     * @throws InvalidQuantityException if date components are out of range.
     */
    Date(int year, int month, int day);

    /**
     * @brief Parses a YYYY-MM-DD string into a validated Date.
     * @param isoDate Date string formatted as YYYY-MM-DD.
     * @return Validated Date object.
     * @throws InvalidQuantityException if format or calendar date is invalid.
     */
    static Date parse(const std::string& isoDate);

    /**
     * @brief Returns today's local calendar date.
     * @return Current local Date.
     */
    static Date today();

    /** @brief Returns the year component. */
    int year() const { return year_; }

    /** @brief Returns the month component (1..12). */
    int month() const { return month_; }

    /** @brief Returns the day component (1..31). */
    int day() const { return day_; }

    /**
     * @brief Formats the date as YYYY-MM-DD.
     * @return ISO-8601 date string.
     */
    std::string toString() const;

    /**
     * @brief Formats the date as YYYYMMDD (for invoice numbers).
     * @return Compact 8-digit date string.
     */
    std::string toCompactString() const;

    /**
     * @brief Returns a new Date shifted by the given number of days.
     * @param days Positive or negative day offset.
     * @return Shifted Date.
     */
    Date addDays(int days) const;

    /**
     * @brief Computes signed day difference (other - *this).
     * @param other Target date.
     * @return Number of days from *this to other.
     */
    int daysUntil(const Date& other) const;

    /** @brief Equality comparison. */
    bool operator==(const Date& other) const;
    /** @brief Inequality comparison. */
    bool operator!=(const Date& other) const;
    /** @brief Strict less-than comparison. */
    bool operator<(const Date& other) const;
    /** @brief Less-than-or-equal comparison. */
    bool operator<=(const Date& other) const;
    /** @brief Strict greater-than comparison. */
    bool operator>(const Date& other) const;
    /** @brief Greater-than-or-equal comparison. */
    bool operator>=(const Date& other) const;

private:
    int year_ = 1970;
    int month_ = 1;
    int day_ = 1;

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    std::int64_t toSerialDays() const;
    static Date fromSerialDays(std::int64_t serial);
};

/**
 * @brief Streams Date as YYYY-MM-DD.
 */
std::ostream& operator<<(std::ostream& os, const Date& date);

}  // namespace sioms

#endif  // SIOMS_DOMAIN_DATE_H
