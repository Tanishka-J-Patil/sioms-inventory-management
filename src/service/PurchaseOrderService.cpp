#include "sioms/service/PurchaseOrderService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

PurchaseOrderService::PurchaseOrderService(std::shared_ptr<IPurchaseOrderRepository> poRepo,
                                           std::shared_ptr<ISupplierRepository> supplierRepo,
                                           std::shared_ptr<IProductRepository> productRepo,
                                           InventoryService& inventoryService)
    : poRepo_(std::move(poRepo)),
      supplierRepo_(std::move(supplierRepo)),
      productRepo_(std::move(productRepo)),
      inventoryService_(inventoryService) {}

void PurchaseOrderService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                            AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

PurchaseOrder PurchaseOrderService::createOrder(const std::string& orderId,
                                                const std::string& supplierId,
                                                const std::vector<OrderItem>& items,
                                                const Date& createdDate,
                                                const std::string& notes) {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    if (poRepo_->exists(orderId)) {
        throw DuplicateIdException("Duplicate purchase order ID: " + orderId);
    }
    if (!supplierRepo_->exists(supplierId)) {
        throw InvalidQuantityException("Supplier ID not found: " + supplierId);
    }
    if (items.empty()) {
        throw InvalidQuantityException("Purchase order must contain at least one item");
    }
    for (const auto& item : items) {
        if (!productRepo_->exists(item.productId())) {
            throw InvalidQuantityException("Product ID not found: " + item.productId());
        }
    }
    PurchaseOrder po(orderId, supplierId, createdDate, PurchaseOrderStatus::Draft, items, {}, notes);
    poRepo_->save(po);
    return po;
}

PurchaseOrder PurchaseOrderService::placeOrder(const std::string& orderId) {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    auto opt = poRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Purchase order not found: " + orderId);
    }
    PurchaseOrder po = *opt;
    po.place();
    poRepo_->save(po);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "PLACE_PO", orderId, "");
    }
    return po;
}

PurchaseOrder PurchaseOrderService::receiveStock(const std::string& orderId,
                                                 const std::map<std::string, int>& receivedByProduct,
                                                 const Date& receivedDate,
                                                 const std::map<std::string, Date>& expiryDates) {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    if (receivedByProduct.empty()) {
        throw InvalidQuantityException("No received items specified");
    }
    auto opt = poRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Purchase order not found: " + orderId);
    }
    // Validate every receipt on a working copy before touching inventory.
    PurchaseOrder poCopy = *opt;
    for (const auto& kv : receivedByProduct) {
        poCopy.recordReceipt(kv.first, kv.second);
    }

    for (const auto& kv : receivedByProduct) {
        std::int64_t unitCost = 0;
        for (const auto& item : poCopy.items()) {
            if (item.productId() == kv.first) {
                unitCost = item.unitPricePaise();
                break;
            }
        }
        std::optional<Date> exp;
        const auto expIt = expiryDates.find(kv.first);
        if (expIt != expiryDates.end()) {
            exp = expIt->second;
        }
        inventoryService_.receiveStock(kv.first, kv.second, unitCost, receivedDate, exp, orderId,
                                       "PO receipt");
    }

    poRepo_->save(poCopy);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "RECEIVE_PO", orderId,
                       PurchaseOrder::statusToString(poCopy.status()));
    }
    return poCopy;
}

PurchaseOrder PurchaseOrderService::cancelOrder(const std::string& orderId) {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    auto opt = poRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Purchase order not found: " + orderId);
    }
    PurchaseOrder po = *opt;
    po.cancel();
    poRepo_->save(po);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "CANCEL_PO", orderId, "");
    }
    return po;
}

std::optional<PurchaseOrder> PurchaseOrderService::findById(const std::string& orderId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    return poRepo_->findById(orderId);
}

std::vector<PurchaseOrder> PurchaseOrderService::getOrdersBySupplier(
    const std::string& supplierId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    return poRepo_->findBySupplierId(supplierId);
}

std::vector<PurchaseOrder> PurchaseOrderService::listAll() const {
    if (checker_) checker_->requirePermission(ServiceAction::ManagePurchaseOrders);
    return poRepo_->findAll();
}

}  // namespace sioms
