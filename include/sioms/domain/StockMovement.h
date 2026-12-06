#ifndef SIOMS_DOMAIN_STOCK_MOVEMENT_H
#define SIOMS_DOMAIN_STOCK_MOVEMENT_H

#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Reason classification for inventory stock ledger entries.
 */
enum class MovementReason {
    Receipt,
    Sale,
    SaleCancelRestore,
    Damaged,
    Returned
};

/**
 * @brief Immutable ledger entry recording a single inventory quantity change.
 */
class StockMovement {
public:
    /** @brief Default constructor for repository containers. */
    StockMovement() = default;

    /**
     * @brief Constructs a validated StockMovement record.
     * @throws InvalidQuantityException if movementId/productId is empty or delta is 0.
     */
    StockMovement(std::string movementId,
                  std::string productId,
                  std::string batchId,
                  int delta,
                  MovementReason reason,
                  std::string referenceId,
                  Date date,
                  std::string notes = "");

    /** @brief Returns unique movement ID. */
    const std::string& movementId() const { return movementId_; }
    /** @brief Returns affected product ID. */
    const std::string& productId() const { return productId_; }
    /** @brief Returns affected batch ID (if applicable). */
    const std::string& batchId() const { return batchId_; }
    /** @brief Returns signed quantity change (+ addition, - deduction). */
    int delta() const { return delta_; }
    /** @brief Returns movement reason enum. */
    MovementReason reason() const { return reason_; }
    /** @brief Returns originating document ID (e.g., PO or SO ID). */
    const std::string& referenceId() const { return referenceId_; }
    /** @brief Returns movement date. */
    const Date& date() const { return date_; }
    /** @brief Returns optional descriptive notes. */
    const std::string& notes() const { return notes_; }

    /** @brief Converts MovementReason enum to canonical string. */
    static std::string reasonToString(MovementReason reason);
    /** @brief Parses canonical string back to MovementReason. */
    static MovementReason reasonFromString(const std::string& s);

private:
    std::string movementId_;
    std::string productId_;
    std::string batchId_;
    int delta_ = 0;
    MovementReason reason_ = MovementReason::Receipt;
    std::string referenceId_;
    Date date_;
    std::string notes_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_STOCK_MOVEMENT_H
