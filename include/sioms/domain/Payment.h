#ifndef SIOMS_DOMAIN_PAYMENT_H
#define SIOMS_DOMAIN_PAYMENT_H

#include <cstdint>
#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Recorded payment transaction applied against an Invoice.
 */
class Payment {
public:
    /** @brief Default constructor for repository containers. */
    Payment() = default;

    /**
     * @brief Constructs a validated Payment record.
     * @throws InvalidQuantityException if IDs empty or amountPaise <= 0.
     */
    Payment(std::string paymentId,
            std::string invoiceId,
            Date date,
            std::int64_t amountPaise,
            std::string method,
            std::string reference);

    /** @brief Returns unique payment ID. */
    const std::string& paymentId() const { return paymentId_; }
    /** @brief Returns target invoice ID. */
    const std::string& invoiceId() const { return invoiceId_; }
    /** @brief Returns payment date. */
    const Date& date() const { return date_; }
    /** @brief Returns paid amount in paise (> 0). */
    std::int64_t amountPaise() const { return amountPaise_; }
    /** @brief Returns payment method name ("Cash", "UPI", "Card"). */
    const std::string& method() const { return method_; }
    /** @brief Returns payment reference string. */
    const std::string& reference() const { return reference_; }

private:
    std::string paymentId_;
    std::string invoiceId_;
    Date date_;
    std::int64_t amountPaise_ = 0;
    std::string method_;
    std::string reference_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_PAYMENT_H
