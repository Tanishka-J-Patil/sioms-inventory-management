#ifndef SIOMS_DOMAIN_MONEY_H
#define SIOMS_DOMAIN_MONEY_H

#include <cstdint>
#include <string>

namespace sioms {

/**
 * @brief Integer-only monetary helpers using int64_t paise (1 Rs = 100 paise).
 */
class Money {
public:
    /**
     * @brief Formats paise as "Rs. 1,234.50" (or "-Rs. 1,234.50" if negative).
     * @param paise Amount in paise.
     * @return Formatted currency string.
     */
    static std::string format(std::int64_t paise);

    /**
     * @brief Parses a rupee string (e.g., "1234.50", "1,234.5", "500") into paise.
     * @param input Rupee string without currency symbol (or optional "Rs.").
     * @return Equivalent amount in paise.
     * @throws InvalidQuantityException if the string is malformed.
     */
    static std::int64_t parseRupees(const std::string& input);

    /**
     * @brief Computes half-up integer percentage using basis points (100 bps = 1%).
     * @param amountPaise Base amount in paise.
     * @param basisPoints Rate in basis points (e.g., 1800 = 18.00%).
     * @return Rounded result in paise.
     */
    static std::int64_t applyBasisPoints(std::int64_t amountPaise, int basisPoints);
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_MONEY_H
