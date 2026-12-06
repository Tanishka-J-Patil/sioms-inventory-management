#ifndef SIOMS_SERVICE_SALES_ORDER_SERVICE_H
#define SIOMS_SERVICE_SALES_ORDER_SERVICE_H

#include <functional>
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
 * @brief Business service managing customer Sales Orders with atomic confirm/cancel (R4, R6, R7, R9, R11).
 */
class SalesOrderService {
public:
    /** @brief Constructs SalesOrderService with order, customer, product repos, and InventoryService. */
    SalesOrderService(std::shared_ptr<ISalesOrderRepository> soRepo,
                      std::shared_ptr<ICustomerRepository> customerRepo,
                      std::shared_ptr<IProductRepository> productRepo,
                      InventoryService& inventoryService);

    /** @brief Attaches optional permission checker and audit service. */
    void attachGovernance(std::shared_ptr<IPermissionChecker> checker, AuditService* audit);

    /**
     * @brief Creates a SalesOrder in Draft state (does NOT deduct stock yet).
     */
    SalesOrder createOrder(const std::string& orderId,
                           const std::string& customerId,
                           const std::string& createdByUser,
                           const std::vector<OrderItem>& items,
                           const Date& createdDate);

    /**
     * @brief Atomically validates stock/expiry and deducts inventory exactly once (R4, R7, R9, R11).
     * @param preCommitHook Optional hook invoked mid-commit (used in R11 failure tests).
     */
    SalesOrder confirmOrder(const std::string& orderId,
                            const Date& today,
                            std::function<void()> preCommitHook = nullptr);

    /**
     * @brief Cancels a Draft or Confirmed sales order; restores stock once if Confirmed (R6).
     */
    SalesOrder cancelOrder(const std::string& orderId, const Date& today);

    /** @brief Marks a Confirmed sales order as Completed. */
    SalesOrder markCompleted(const std::string& orderId);

    /** @brief Finds a SalesOrder by ID. */
    std::optional<SalesOrder> findById(const std::string& orderId) const;

    /** @brief Returns all SalesOrders for a customer. */
    std::vector<SalesOrder> getOrdersByCustomer(const std::string& customerId) const;

    /** @brief Returns all SalesOrders created by a specific user. */
    std::vector<SalesOrder> getOrdersByUser(const std::string& username) const;

    /** @brief Returns all SalesOrders. */
    std::vector<SalesOrder> listAll() const;

    /** @brief Returns true if productId appears in any persisted sales order (for R8). */
    bool referencesProduct(const std::string& productId) const;

private:
    std::shared_ptr<ISalesOrderRepository> soRepo_;
    std::shared_ptr<ICustomerRepository> customerRepo_;
    std::shared_ptr<IProductRepository> productRepo_;
    InventoryService& inventoryService_;
    std::shared_ptr<IPermissionChecker> checker_;
    AuditService* audit_ = nullptr;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_SALES_ORDER_SERVICE_H
