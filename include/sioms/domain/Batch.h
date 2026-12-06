#ifndef SIOMS_DOMAIN_BATCH_H
#define SIOMS_DOMAIN_BATCH_H

#include <cstdint>
#include <optional>
#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Inventory lot/batch tracking unit cost and optional expiry date for FEFO & COGS.
 */
class Batch {
public:
    /** @brief Default constructor for repository containers. */
    Batch() = default;

    /**
     * @brief Constructs a validated Batch.
     * @throws InvalidQuantityException if IDs are empty, quantities invalid, or cost negative.
     */
    Batch(std::string batchId,
          std::string productId,
          Date receivedDate,
          std::optional<Date> expiryDate,
          int initialQty,
          int remainingQty,
          std::int64_t unitCostPaise);

    /** @brief Returns unique batch ID. */
    const std::string& batchId() const { return batchId_; }
    /** @brief Returns associated product ID. */
    const std::string& productId() const { return productId_; }
    /** @brief Returns date the batch was received. */
    const Date& receivedDate() const { return receivedDate_; }
    /** @brief Returns optional expiry date (present for perishable lots). */
    const std::optional<Date>& expiryDate() const { return expiryDate_; }
    /** @brief Returns initial received quantity. */
    int initialQty() const { return initialQty_; }
    /** @brief Returns remaining sellable quantity in this batch. */
    int remainingQty() const { return remainingQty_; }
    /** @brief Returns unit purchase cost in paise for COGS valuation. */
    std::int64_t unitCostPaise() const { return unitCostPaise_; }

    /** @brief Checks whether this batch has an expiry date strictly before today. */
    bool isExpired(const Date& today) const;

    /** @brief Deducts qty from remainingQty; throws InsufficientStockException if qty > remaining. */
    void deduct(int qty);

    /** @brief Restores qty back into remainingQty (e.g. on order cancellation). */
    void restore(int qty);

private:
    std::string batchId_;
    std::string productId_;
    Date receivedDate_;
    std::optional<Date> expiryDate_;
    int initialQty_ = 0;
    int remainingQty_ = 0;
    std::int64_t unitCostPaise_ = 0;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_BATCH_H
