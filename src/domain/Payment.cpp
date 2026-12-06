#include "sioms/domain/Payment.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Payment::Payment(std::string paymentId,
                 std::string invoiceId,
                 Date date,
                 std::int64_t amountPaise,
                 std::string method,
                 std::string reference)
    : paymentId_(std::move(paymentId)),
      invoiceId_(std::move(invoiceId)),
      date_(date),
      amountPaise_(amountPaise),
      method_(std::move(method)),
      reference_(std::move(reference)) {
    if (paymentId_.empty() || invoiceId_.empty() || method_.empty()) {
        throw InvalidQuantityException("Payment ID, invoice ID, and method must be non-empty");
    }
    if (amountPaise_ <= 0) {
        throw InvalidQuantityException("Payment amount must be positive");
    }
}

}  // namespace sioms
