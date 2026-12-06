#ifndef SIOMS_WEB_API_CONTROLLER_H
#define SIOMS_WEB_API_CONTROLLER_H

#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "sioms/domain/AppConfig.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/AlertService.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/BillingService.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/PurchaseOrderService.h"
#include "sioms/service/ReportService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/service/SupplierService.h"
#include "sioms/web/WebAuth.h"

namespace sioms {
namespace web {

/** @brief Framework-agnostic HTTP JSON response produced by ApiController. */
struct ApiResponse {
    int status = 200;
    std::string body;
    std::string contentType = "application/json";
};

/**
 * @brief Thin, thread-safe REST adapter delegating every operation to existing SIOMS services.
 */
class ApiController {
public:
    /** @brief Initializes CSV repositories, services, and session governance for dataDir. */
    explicit ApiController(std::string dataDir);

    /** @brief Health check endpoint (GET /api/health). */
    ApiResponse health();

    /** @brief Authenticates user and returns Bearer token (POST /api/login). */
    ApiResponse login(const std::string& body);

    /** @brief Invalidates session token (POST /api/logout). */
    ApiResponse logout(const std::string& authHeader);

    /** @brief Returns active session profile and config (GET /api/me). */
    ApiResponse me(const std::string& authHeader);

    /** @brief Changes password for active user (POST /api/change-password). */
    ApiResponse changePassword(const std::string& authHeader, const std::string& body);

    // Products
    /** @brief Lists/searches/filters/sorts products (GET /api/products). */
    ApiResponse listProducts(const std::string& authHeader,
                             const std::string& query,
                             const std::string& category,
                             const std::string& activeFilter,
                             const std::string& sortBy,
                             const std::string& sortDir);
    /** @brief Fetches single product by ID (GET /api/products/:id). */
    ApiResponse getProduct(const std::string& authHeader, const std::string& id);
    /** @brief Creates a product (POST /api/products). */
    ApiResponse createProduct(const std::string& authHeader, const std::string& body);
    /** @brief Updates a product (PUT /api/products/:id). */
    ApiResponse updateProduct(const std::string& authHeader,
                              const std::string& id,
                              const std::string& body);
    /** @brief Soft-deactivates or deletes unreferenced product (DELETE /api/products/:id). */
    ApiResponse deactivateProduct(const std::string& authHeader, const std::string& id);

    // Suppliers
    /** @brief Lists/searches suppliers (GET /api/suppliers). */
    ApiResponse listSuppliers(const std::string& authHeader, const std::string& query);
    /** @brief Creates a supplier (POST /api/suppliers). */
    ApiResponse createSupplier(const std::string& authHeader, const std::string& body);
    /** @brief Updates a supplier (PUT /api/suppliers/:id). */
    ApiResponse updateSupplier(const std::string& authHeader,
                               const std::string& id,
                               const std::string& body);

    // Customers
    /** @brief Lists/searches customers (GET /api/customers). */
    ApiResponse listCustomers(const std::string& authHeader, const std::string& query);
    /** @brief Creates a customer (POST /api/customers). */
    ApiResponse createCustomer(const std::string& authHeader, const std::string& body);
    /** @brief Updates a customer (PUT /api/customers/:id). */
    ApiResponse updateCustomer(const std::string& authHeader,
                               const std::string& id,
                               const std::string& body);

    // Inventory
    /** @brief Returns stock levels, batches, low-stock and out-of-stock lists (GET /api/inventory). */
    ApiResponse getInventory(const std::string& authHeader);
    /** @brief Returns stock movements, optionally filtered by productId (GET /api/inventory/movements). */
    ApiResponse listMovements(const std::string& authHeader, const std::string& productId);
    /** @brief Records damaged stock (POST /api/inventory/damaged). */
    ApiResponse recordDamaged(const std::string& authHeader, const std::string& body);
    /** @brief Records returned stock (POST /api/inventory/returned). */
    ApiResponse recordReturned(const std::string& authHeader, const std::string& body);

    // Alerts
    /** @brief Evaluates smart stock alerts (GET /api/alerts). */
    ApiResponse listAlerts(const std::string& authHeader, const std::string& dateStr);

    // Purchase Orders
    /** @brief Lists all purchase orders (GET /api/purchase-orders). */
    ApiResponse listPurchaseOrders(const std::string& authHeader);
    /** @brief Gets a single purchase order by ID (GET /api/purchase-orders/:id). */
    ApiResponse getPurchaseOrder(const std::string& authHeader, const std::string& id);
    /** @brief Creates a purchase order (POST /api/purchase-orders). */
    ApiResponse createPurchaseOrder(const std::string& authHeader, const std::string& body);
    /** @brief Places a Draft purchase order (POST /api/purchase-orders/:id/place). */
    ApiResponse placePurchaseOrder(const std::string& authHeader, const std::string& id);
    /** @brief Receives partial/full stock on a PO (POST /api/purchase-orders/:id/receive). */
    ApiResponse receivePurchaseOrder(const std::string& authHeader,
                                     const std::string& id,
                                     const std::string& body);
    /** @brief Cancels a Draft/Placed purchase order (POST /api/purchase-orders/:id/cancel). */
    ApiResponse cancelPurchaseOrder(const std::string& authHeader, const std::string& id);

    // Sales Orders
    /** @brief Lists sales orders (all for Admin, own for SalesOperator) (GET /api/sales-orders). */
    ApiResponse listSalesOrders(const std::string& authHeader);
    /** @brief Gets a single sales order by ID (GET /api/sales-orders/:id). */
    ApiResponse getSalesOrder(const std::string& authHeader, const std::string& id);
    /** @brief Creates a sales order (POST /api/sales-orders). */
    ApiResponse createSalesOrder(const std::string& authHeader, const std::string& body);
    /** @brief Atomically confirms a Draft sales order (POST /api/sales-orders/:id/confirm). */
    ApiResponse confirmSalesOrder(const std::string& authHeader,
                                  const std::string& id,
                                  const std::string& body);
    /** @brief Cancels a sales order and restores stock once if Confirmed (POST /api/sales-orders/:id/cancel). */
    ApiResponse cancelSalesOrder(const std::string& authHeader,
                                 const std::string& id,
                                 const std::string& body);

    // Invoices & Payments
    /** @brief Lists all invoices (GET /api/invoices). */
    ApiResponse listInvoices(const std::string& authHeader);
    /** @brief Gets full invoice detail with order items & payments (GET /api/invoices/:id). */
    ApiResponse getInvoice(const std::string& authHeader, const std::string& id);
    /** @brief Generates an invoice idempotently for a Confirmed/Completed SO (POST /api/invoices). */
    ApiResponse generateInvoice(const std::string& authHeader, const std::string& body);
    /** @brief Records a payment against an invoice (POST /api/invoices/:id/payments). */
    ApiResponse recordPayment(const std::string& authHeader,
                              const std::string& id,
                              const std::string& body);

    // Reports
    /** @brief Dashboard KPI summary and 7-day sales trend (GET /api/reports/dashboard). */
    ApiResponse dashboardReport(const std::string& authHeader, const std::string& dateStr);
    /** @brief Daily sales & COGS profit report (GET /api/reports/daily). */
    ApiResponse dailySalesReport(const std::string& authHeader, const std::string& dateStr);
    /** @brief Monthly sales & COGS profit report (GET /api/reports/monthly). */
    ApiResponse monthlySalesReport(const std::string& authHeader, int year, int month);
    /** @brief Purchase summary report (GET /api/reports/purchases). */
    ApiResponse purchaseReport(const std::string& authHeader,
                               const std::string& fromStr,
                               const std::string& toStr);
    /** @brief Inventory valuation at purchase cost (GET /api/reports/inventory-valuation). */
    ApiResponse inventoryValuationReport(const std::string& authHeader);
    /** @brief Product velocity (best/slow) and low-stock report (GET /api/reports/products). */
    ApiResponse productPerformanceReport(const std::string& authHeader, std::size_t topN);

    // Users & Audit (Admin only)
    /** @brief Lists all users (GET /api/users). */
    ApiResponse listUsers(const std::string& authHeader);
    /** @brief Creates a user (POST /api/users). */
    ApiResponse createUser(const std::string& authHeader, const std::string& body);
    /** @brief Resets a user's password (POST /api/users/:username/reset-password). */
    ApiResponse resetUserPassword(const std::string& authHeader,
                                  const std::string& username,
                                  const std::string& body);
    /** @brief Activates or deactivates a user (POST /api/users/:username/status). */
    ApiResponse setUserActive(const std::string& authHeader,
                              const std::string& username,
                              const std::string& body);
    /** @brief Lists audit trail entries (GET /api/audit). */
    ApiResponse listAuditLog(const std::string& authHeader);

private:
    std::string dataDir_;
    AppConfig config_;
    mutable std::mutex mutex_;

    std::shared_ptr<IUserRepository> userRepo_;
    std::shared_ptr<WebPermissionContext> permContext_;
    std::unique_ptr<WebSessionManager> sessionManager_;
    std::unique_ptr<AuditService> auditService_;
    std::unique_ptr<ProductService> productService_;
    std::unique_ptr<SupplierService> supplierService_;
    std::unique_ptr<CustomerService> customerService_;
    std::unique_ptr<InventoryService> inventoryService_;
    std::unique_ptr<PurchaseOrderService> poService_;
    std::unique_ptr<SalesOrderService> soService_;
    std::unique_ptr<BillingService> billingService_;
    std::unique_ptr<AlertService> alertService_;
    std::unique_ptr<ReportService> reportService_;

    ApiResponse executeAuth(const std::string& authHeader,
                            bool allowForceChange,
                            const std::function<ApiResponse(AuthService&)>& fn);
    static ApiResponse mapException(const std::exception& ex);
};

}  // namespace web
}  // namespace sioms

#endif  // SIOMS_WEB_API_CONTROLLER_H
