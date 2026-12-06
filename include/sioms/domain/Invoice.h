#ifndef SIOMS_DOMAIN_INVOICE_H
#define SIOMS_DOMAIN_INVOICE_H

#include <cstdint>
#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/** @brief Payment lifecycle state of an Invoice. */
enum class PaymentStatus {
    Unpaid,
    Partial,
    Paid
};

/**
 * @brief Billing invoice generated idempotently for a Confirmed SalesOrder.
 */
class Invoice {
public:
    /** @brief Default constructor for repository containers. */
    Invoice() = default;

    /**
     * @brief Constructs a validated Invoice.
     * @throws InvalidQuantityException if IDs empty or monetary totals invalid.
     */
    Invoice(std::string invoiceId,
            std::string salesOrderId,
            std::string customerId,
            Date issueDate,
            std::int64_t subtotalPaise,
            std::int64_t discountPaise,
            std::int64_t gstPaise,
            std::int64_t totalPaise,
            std::int64_t paidPaise = 0,
            PaymentStatus status = PaymentStatus::Unpaid);

    /** @brief Returns invoice number (INV-YYYYMMDD-0001). */
    const std::string& invoiceId() const { return invoiceId_; }
    /** @brief Returns linked SalesOrder ID. */
    const std::string& salesOrderId() const { return salesOrderId_; }
    /** @brief Returns linked Customer ID. */
    const std::string& customerId() const { return customerId_; }
    /** @brief Returns invoice issue date. */
    const Date& issueDate() const { return issueDate_; }
    /** @brief Returns gross subtotal before discount/GST in paise. */
    std::int64_t subtotalPaise() const { return subtotalPaise_; }
    /** @brief Returns total discount in paise. */
    std::int64_t discountPaise() const { return discountPaise_; }
    /** @brief Returns total GST in paise. */
    std::int64_t gstPaise() const { return gstPaise_; }
    /** @brief Returns final payable amount in paise. */
    std::int64_t totalPaise() const { return totalPaise_; }
    /** @brief Returns cumulative amount paid so far in paise. */
    std::int64_t paidPaise() const { return paidPaise_; }
    /** @brief Returns remaining unpaid balance in paise. */
    std::int64_t balancePaise() const { return totalPaise_ - paidPaise_; }
    /** @brief Returns current PaymentStatus. */
    PaymentStatus status() const { return status_; }

    /**
     * @brief Applies a payment against this invoice, rejecting <= 0 or overpayment (R14).
     * @throws InvalidQuantityException if amountPaise <= 0 or exceeds remaining balance.
     */
    void applyPayment(std::int64_t amountPaise);

    /** @brief Converts PaymentStatus enum to canonical string. */
    static std::string statusToString(PaymentStatus status);
    /** @brief Parses canonical string to PaymentStatus. */
    static PaymentStatus statusFromString(const std::string& s);

private:
    std::string invoiceId_;
    std::string salesOrderId_;
    std::string customerId_;
    Date issueDate_;
    std::int64_t subtotalPaise_ = 0;
    std::int64_t discountPaise_ = 0;
    std::int64_t gstPaise_ = 0;
    std::int64_t totalPaise_ = 0;
    std::int64_t paidPaise_ = 0;
    PaymentStatus status_ = PaymentStatus::Unpaid;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_INVOICE_H
