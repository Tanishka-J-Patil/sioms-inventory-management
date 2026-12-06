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
