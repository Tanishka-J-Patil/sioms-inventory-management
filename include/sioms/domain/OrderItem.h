#ifndef SIOMS_DOMAIN_ORDER_ITEM_H
#define SIOMS_DOMAIN_ORDER_ITEM_H

#include <cstdint>
#include <string>

namespace sioms {

/**
 * @brief Line item owned by an Order (composition).
 */
class OrderItem {
public:
    /** @brief Default constructor for container use. */
    OrderItem() = default;

    /**
     * @brief Constructs a validated OrderItem.
     * @throws InvalidQuantityException if productId empty, quantity <= 0, or unitPrice < 0.
     */
    OrderItem(std::string productId,
              int quantity,
              std::int64_t unitPricePaise,
              int discountBps = 0,
              int gstBps = 0,
              std::int64_t cogsUnitCostPaise = 0);

    /** @brief Returns referenced product ID. */
    const std::string& productId() const { return productId_; }
    /** @brief Returns ordered quantity (> 0). */
    int quantity() const { return quantity_; }
    /** @brief Returns unit price (selling price for SalesOrder, purchase cost for PurchaseOrder). */
    std::int64_t unitPricePaise() const { return unitPricePaise_; }
    /** @brief Returns discount in basis points (100 bps = 1%). */
    int discountBps() const { return discountBps_; }
    /** @brief Returns GST rate in basis points (1800 bps = 18%). */
    int gstBps() const { return gstBps_; }
    /** @brief Returns captured COGS unit cost in paise (set at sales confirmation). */
    std::int64_t cogsUnitCostPaise() const { return cogsUnitCostPaise_; }
    /** @brief Returns captured total COGS in paise for this line item. */
    std::int64_t totalCogsPaise() const { return totalCogsPaise_; }

    /** @brief Records exact COGS snapshot from FEFO/FIFO deduction. */
    void setCogsSnapshot(std::int64_t weightedUnitCostPaise, std::int64_t totalCogsPaise);

    /** @brief Computes gross line subtotal (unitPricePaise * quantity). */
    std::int64_t grossAmountPaise() const;
    /** @brief Computes rounded line discount in paise. */
    std::int64_t discountAmountPaise() const;
    /** @brief Computes net taxable amount (gross - discount). */
    std::int64_t netAmountPaise() const;
    /** @brief Computes rounded GST amount in paise. */
    std::int64_t gstAmountPaise() const;
    /** @brief Computes total payable for this line (net + GST). */
    std::int64_t totalAmountPaise() const;

private:
    std::string productId_;
    int quantity_ = 1;
    std::int64_t unitPricePaise_ = 0;
    int discountBps_ = 0;
    int gstBps_ = 0;
    std::int64_t cogsUnitCostPaise_ = 0;
    std::int64_t totalCogsPaise_ = 0;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_ORDER_ITEM_H
