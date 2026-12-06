#include "sioms/domain/Invoice.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Invoice::Invoice(std::string invoiceId,
                 std::string salesOrderId,
                 std::string customerId,
                 Date issueDate,
                 std::int64_t subtotalPaise,
                 std::int64_t discountPaise,
                 std::int64_t gstPaise,
                 std::int64_t totalPaise,
                 std::int64_t paidPaise,
                 PaymentStatus status)
    : invoiceId_(std::move(invoiceId)),
      salesOrderId_(std::move(salesOrderId)),
      customerId_(std::move(customerId)),
      issueDate_(issueDate),
      subtotalPaise_(subtotalPaise),
      discountPaise_(discountPaise),
      gstPaise_(gstPaise),
      totalPaise_(totalPaise),
      paidPaise_(paidPaise),
      status_(status) {
    if (invoiceId_.empty() || salesOrderId_.empty() || customerId_.empty()) {
        throw InvalidQuantityException("Invoice, order, and customer IDs must be non-empty");
    }
    if (subtotalPaise_ < 0 || discountPaise_ < 0 || gstPaise_ < 0 || totalPaise_ < 0 ||
        paidPaise_ < 0 || paidPaise_ > totalPaise_) {
        throw InvalidQuantityException("Invalid monetary amounts on Invoice " + invoiceId_);
    }
}

void Invoice::applyPayment(std::int64_t amountPaise) {
    if (amountPaise <= 0) {
        throw InvalidQuantityException("Payment amount must be positive");
    }
    if (paidPaise_ + amountPaise > totalPaise_) {
        throw InvalidQuantityException("Payment of " + std::to_string(amountPaise) +
                                         " paise exceeds remaining balance " +
                                         std::to_string(balancePaise()) + " paise");
    }
    paidPaise_ += amountPaise;
    status_ = (paidPaise_ == totalPaise_) ? PaymentStatus::Paid : PaymentStatus::Partial;
}

std::string Invoice::statusToString(PaymentStatus status) {
    switch (status) {
        case PaymentStatus::Unpaid: return "Unpaid";
        case PaymentStatus::Partial: return "Partial";
        case PaymentStatus::Paid: return "Paid";
    }
    return "Unpaid";
}

PaymentStatus Invoice::statusFromString(const std::string& s) {
    if (s == "Unpaid") return PaymentStatus::Unpaid;
    if (s == "Partial") return PaymentStatus::Partial;
    if (s == "Paid") return PaymentStatus::Paid;
    throw InvalidQuantityException("Unknown PaymentStatus: " + s);
}

}  // namespace sioms
