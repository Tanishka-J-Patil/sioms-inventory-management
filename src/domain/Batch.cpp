#include "sioms/domain/Batch.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Batch::Batch(std::string batchId,
             std::string productId,
             Date receivedDate,
             std::optional<Date> expiryDate,
             int initialQty,
             int remainingQty,
             std::int64_t unitCostPaise)
    : batchId_(std::move(batchId)),
      productId_(std::move(productId)),
      receivedDate_(receivedDate),
      expiryDate_(expiryDate),
      initialQty_(initialQty),
      remainingQty_(remainingQty),
      unitCostPaise_(unitCostPaise) {
    if (batchId_.empty() || productId_.empty()) {
        throw InvalidQuantityException("Batch ID and product ID must be non-empty");
    }
    if (initialQty_ <= 0 || remainingQty_ < 0 || remainingQty_ > initialQty_) {
        throw InvalidQuantityException("Invalid batch quantities for " + batchId_);
    }
    if (unitCostPaise_ < 0) {
        throw InvalidQuantityException("Batch unit cost cannot be negative");
    }
}

bool Batch::isExpired(const Date& today) const {
    return expiryDate_.has_value() && (*expiryDate_ < today);
}

void Batch::deduct(int qty) {
    if (qty <= 0) {
        throw InvalidQuantityException("Batch deduction quantity must be positive");
    }
    if (qty > remainingQty_) {
        throw InsufficientStockException("Batch " + batchId_ + " has only " +
                                         std::to_string(remainingQty_) + " units");
    }
    remainingQty_ -= qty;
}

void Batch::restore(int qty) {
    if (qty <= 0) {
        throw InvalidQuantityException("Batch restore quantity must be positive");
    }
    remainingQty_ += qty;
    if (remainingQty_ > initialQty_) {
        initialQty_ = remainingQty_;
    }
}

}  // namespace sioms
