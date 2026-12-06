#include "sioms/domain/OrderItem.h"

#include <utility>

#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

OrderItem::OrderItem(std::string productId,
                     int quantity,
                     std::int64_t unitPricePaise,
                     int discountBps,
                     int gstBps,
                     std::int64_t cogsUnitCostPaise)
    : productId_(std::move(productId)),
      quantity_(quantity),
      unitPricePaise_(unitPricePaise),
      discountBps_(discountBps),
      gstBps_(gstBps),
      cogsUnitCostPaise_(cogsUnitCostPaise),
      totalCogsPaise_(cogsUnitCostPaise * static_cast<std::int64_t>(quantity)) {
    if (productId_.empty()) {
        throw InvalidQuantityException("OrderItem product ID cannot be empty");
    }
    if (quantity_ <= 0) {
        throw InvalidQuantityException("OrderItem quantity must be positive");
    }
    if (unitPricePaise_ < 0 || discountBps_ < 0 || discountBps_ > 10000 || gstBps_ < 0) {
        throw InvalidQuantityException("Invalid OrderItem price/discount/GST bounds");
    }
}

void OrderItem::setCogsSnapshot(std::int64_t weightedUnitCostPaise, std::int64_t totalCogsPaise) {
    cogsUnitCostPaise_ = weightedUnitCostPaise;
    totalCogsPaise_ = totalCogsPaise;
}

std::int64_t OrderItem::grossAmountPaise() const {
    return unitPricePaise_ * static_cast<std::int64_t>(quantity_);
}

std::int64_t OrderItem::discountAmountPaise() const {
    return Money::applyBasisPoints(grossAmountPaise(), discountBps_);
}

std::int64_t OrderItem::netAmountPaise() const {
    return grossAmountPaise() - discountAmountPaise();
}

std::int64_t OrderItem::gstAmountPaise() const {
    return Money::applyBasisPoints(netAmountPaise(), gstBps_);
}

std::int64_t OrderItem::totalAmountPaise() const {
    return netAmountPaise() + gstAmountPaise();
}

}  // namespace sioms
