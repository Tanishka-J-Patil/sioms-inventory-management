#include "sioms/domain/StockMovement.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

StockMovement::StockMovement(std::string movementId,
                             std::string productId,
                             std::string batchId,
                             int delta,
                             MovementReason reason,
                             std::string referenceId,
                             Date date,
                             std::string notes)
    : movementId_(std::move(movementId)),
      productId_(std::move(productId)),
      batchId_(std::move(batchId)),
      delta_(delta),
      reason_(reason),
      referenceId_(std::move(referenceId)),
      date_(date),
      notes_(std::move(notes)) {
    if (movementId_.empty() || productId_.empty()) {
        throw InvalidQuantityException("Movement ID and product ID must be non-empty");
    }
    if (delta_ == 0) {
        throw InvalidQuantityException("Stock movement delta cannot be zero");
    }
}

std::string StockMovement::reasonToString(MovementReason reason) {
    switch (reason) {
        case MovementReason::Receipt: return "Receipt";
        case MovementReason::Sale: return "Sale";
        case MovementReason::SaleCancelRestore: return "SaleCancelRestore";
        case MovementReason::Damaged: return "Damaged";
        case MovementReason::Returned: return "Returned";
    }
    return "Receipt";
}

MovementReason StockMovement::reasonFromString(const std::string& s) {
    if (s == "Receipt") return MovementReason::Receipt;
    if (s == "Sale") return MovementReason::Sale;
    if (s == "SaleCancelRestore") return MovementReason::SaleCancelRestore;
    if (s == "Damaged") return MovementReason::Damaged;
    if (s == "Returned") return MovementReason::Returned;
    throw InvalidQuantityException("Unknown movement reason: " + s);
}

}  // namespace sioms
