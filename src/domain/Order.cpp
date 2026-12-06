#include "sioms/domain/Order.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Order::Order(std::string orderId, Date createdDate, std::vector<OrderItem> items)
    : orderId_(std::move(orderId)), createdDate_(createdDate), items_(std::move(items)) {
    if (orderId_.empty()) {
        throw InvalidQuantityException("Order ID cannot be empty");
    }
}

void Order::addItem(const OrderItem& item) {
    items_.push_back(item);
}

std::int64_t Order::grossSubtotalPaise() const {
    std::int64_t sum = 0;
    for (const auto& item : items_) {
        sum += item.grossAmountPaise();
    }
    return sum;
}

std::int64_t Order::totalAmountPaise() const {
    std::int64_t sum = 0;
    for (const auto& item : items_) {
        sum += item.totalAmountPaise();
    }
    return sum;
}

PurchaseOrder::PurchaseOrder(std::string orderId,
                             std::string supplierId,
                             Date createdDate,
                             PurchaseOrderStatus status,
                             std::vector<OrderItem> items,
                             std::map<std::string, int> receivedQuantities,
                             std::string notes)
    : Order(std::move(orderId), createdDate, std::move(items)),
      supplierId_(std::move(supplierId)),
      status_(status),
      receivedQuantities_(std::move(receivedQuantities)),
      notes_(std::move(notes)) {
    if (supplierId_.empty()) {
        throw InvalidQuantityException("PurchaseOrder supplier ID cannot be empty");
    }
}

int PurchaseOrder::receivedForProduct(const std::string& productId) const {
    const auto it = receivedQuantities_.find(productId);
    return (it == receivedQuantities_.end()) ? 0 : it->second;
}

int PurchaseOrder::pendingForProduct(const std::string& productId) const {
    int ordered = 0;
    for (const auto& item : items()) {
        if (item.productId() == productId) {
            ordered += item.quantity();
        }
    }
    return ordered - receivedForProduct(productId);
}

bool PurchaseOrder::isFullyReceived() const {
    if (items().empty()) {
        return false;
    }
    for (const auto& item : items()) {
        if (receivedForProduct(item.productId()) < item.quantity()) {
            return false;
        }
    }
    return true;
}

void PurchaseOrder::place() {
    if (status_ != PurchaseOrderStatus::Draft) {
        throw InvalidOrderStateException("Only Draft purchase orders can be placed");
    }
    if (items().empty()) {
        throw InvalidOrderStateException("Cannot place empty purchase order");
    }
    status_ = PurchaseOrderStatus::Placed;
}

void PurchaseOrder::recordReceipt(const std::string& productId, int qtyReceivedNow) {
    if (status_ != PurchaseOrderStatus::Placed &&
        status_ != PurchaseOrderStatus::PartiallyReceived) {
        throw InvalidOrderStateException("PurchaseOrder " + orderId() +
                                         " is not in Placed/PartiallyReceived state");
    }
    if (qtyReceivedNow <= 0) {
        throw InvalidQuantityException("Received quantity must be positive");
    }
    const int pending = pendingForProduct(productId);
    if (pending <= 0) {
        throw InvalidOrderStateException("Product " + productId + " is already fully received on " +
                                         orderId());
    }
    if (qtyReceivedNow > pending) {
        throw InvalidQuantityException("Cannot receive " + std::to_string(qtyReceivedNow) +
                                         " units; pending is " + std::to_string(pending));
    }
    receivedQuantities_[productId] += qtyReceivedNow;
    status_ = isFullyReceived() ? PurchaseOrderStatus::Received
                                : PurchaseOrderStatus::PartiallyReceived;
}

void PurchaseOrder::cancel() {
    if (status_ != PurchaseOrderStatus::Draft && status_ != PurchaseOrderStatus::Placed) {
        throw InvalidOrderStateException("Cannot cancel purchase order in state " +
                                         statusToString(status_));
    }
    status_ = PurchaseOrderStatus::Cancelled;
}

std::string PurchaseOrder::statusToString(PurchaseOrderStatus status) {
    switch (status) {
        case PurchaseOrderStatus::Draft: return "Draft";
        case PurchaseOrderStatus::Placed: return "Placed";
        case PurchaseOrderStatus::PartiallyReceived: return "PartiallyReceived";
        case PurchaseOrderStatus::Received: return "Received";
        case PurchaseOrderStatus::Cancelled: return "Cancelled";
    }
    return "Draft";
}

PurchaseOrderStatus PurchaseOrder::statusFromString(const std::string& s) {
    if (s == "Draft") return PurchaseOrderStatus::Draft;
    if (s == "Placed") return PurchaseOrderStatus::Placed;
    if (s == "PartiallyReceived") return PurchaseOrderStatus::PartiallyReceived;
    if (s == "Received") return PurchaseOrderStatus::Received;
    if (s == "Cancelled") return PurchaseOrderStatus::Cancelled;
    throw InvalidOrderStateException("Unknown PurchaseOrderStatus: " + s);
}

SalesOrder::SalesOrder(std::string orderId,
                       std::string customerId,
                       std::string createdByUser,
                       Date createdDate,
                       SalesOrderStatus status,
                       std::vector<OrderItem> items)
    : Order(std::move(orderId), createdDate, std::move(items)),
      customerId_(std::move(customerId)),
      createdByUser_(std::move(createdByUser)),
      status_(status) {
    if (customerId_.empty()) {
        throw InvalidQuantityException("SalesOrder customer ID cannot be empty");
    }
}

void SalesOrder::markConfirmed() {
    if (status_ != SalesOrderStatus::Draft) {
        throw InvalidOrderStateException("Only Draft sales orders can be confirmed");
    }
    if (items().empty()) {
        throw InvalidOrderStateException("Cannot confirm empty sales order");
    }
    status_ = SalesOrderStatus::Confirmed;
}

void SalesOrder::markCompleted() {
    if (status_ != SalesOrderStatus::Confirmed) {
        throw InvalidOrderStateException("Only Confirmed sales orders can be completed");
    }
    status_ = SalesOrderStatus::Completed;
}

void SalesOrder::markCancelled() {
    if (status_ != SalesOrderStatus::Draft && status_ != SalesOrderStatus::Confirmed) {
        throw InvalidOrderStateException("Cannot cancel sales order in state " +
                                         statusToString(status_));
    }
    status_ = SalesOrderStatus::Cancelled;
}

std::string SalesOrder::statusToString(SalesOrderStatus status) {
    switch (status) {
        case SalesOrderStatus::Draft: return "Draft";
        case SalesOrderStatus::Confirmed: return "Confirmed";
        case SalesOrderStatus::Completed: return "Completed";
        case SalesOrderStatus::Cancelled: return "Cancelled";
    }
    return "Draft";
}

SalesOrderStatus SalesOrder::statusFromString(const std::string& s) {
    if (s == "Draft") return SalesOrderStatus::Draft;
    if (s == "Confirmed") return SalesOrderStatus::Confirmed;
    if (s == "Completed") return SalesOrderStatus::Completed;
    if (s == "Cancelled") return SalesOrderStatus::Cancelled;
    throw InvalidOrderStateException("Unknown SalesOrderStatus: " + s);
}

}  // namespace sioms
