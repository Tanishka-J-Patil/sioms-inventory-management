#ifndef SIOMS_SERVICE_PURCHASE_ORDER_SERVICE_H
#define SIOMS_SERVICE_PURCHASE_ORDER_SERVICE_H

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/Order.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Business service managing supplier Purchase Orders and partial/full stock receipts (R5).
 */
class PurchaseOrderService {
public:
    /** @brief Constructs PurchaseOrderService with PO, supplier, product repos, and InventoryService. */
    PurchaseOrderService(std::shared_ptr<IPurchaseOrderRepository> poRepo,
                         std::shared_ptr<ISupplierRepository> supplierRepo,
                         std::shared_ptr<IProductRepository> productRepo,
                         InventoryService& inventoryService);

    /** @brief Attaches optional permission checker and audit service. */
    void attachGovernance(std::shared_ptr<IPermissionChecker> checker, AuditService* audit);

    /**
     * @brief Creates a PurchaseOrder in Draft state (does NOT add stock yet).
     */
    PurchaseOrder createOrder(const std::string& orderId,
                              const std::string& supplierId,
                              const std::vector<OrderItem>& items,
                              const Date& createdDate,
                              const std::string& notes = "");

    /** @brief Transitions a Draft PurchaseOrder to Placed (no stock change yet). */
    PurchaseOrder placeOrder(const std::string& orderId);

    /**
     * @brief Receives partial or full quantities for a Placed/PartiallyReceived PO (R5).
     * @param orderId Purchase order ID.
     * @param receivedByProduct Map of productId -> quantity received now (> 0).
     * @param receivedDate Date of receipt.
     * @param expiryDates Optional map of productId -> expiry date for perishable batches.
     * @return Updated PurchaseOrder.
     */
    PurchaseOrder receiveStock(const std::string& orderId,
                               const std::map<std::string, int>& receivedByProduct,
                               const Date& receivedDate,
                               const std::map<std::string, Date>& expiryDates = {});

    /** @brief Cancels a Draft or Placed PurchaseOrder (throws if partially/fully received). */
    PurchaseOrder cancelOrder(const std::string& orderId);

    /** @brief Finds a PurchaseOrder by ID. */
    std::optional<PurchaseOrder> findById(const std::string& orderId) const;

    /** @brief Returns all PurchaseOrders for a supplier. */
    std::vector<PurchaseOrder> getOrdersBySupplier(const std::string& supplierId) const;

    /** @brief Returns all PurchaseOrders. */
    std::vector<PurchaseOrder> listAll() const;

private:
    std::shared_ptr<IPurchaseOrderRepository> poRepo_;
    std::shared_ptr<ISupplierRepository> supplierRepo_;
    std::shared_ptr<IProductRepository> productRepo_;
    InventoryService& inventoryService_;
    std::shared_ptr<IPermissionChecker> checker_;
    AuditService* audit_ = nullptr;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_PURCHASE_ORDER_SERVICE_H
