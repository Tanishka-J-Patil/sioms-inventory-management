#ifndef SIOMS_UI_APPLICATION_H
#define SIOMS_UI_APPLICATION_H

#include <memory>
#include <string>

#include "sioms/domain/AppConfig.h"
#include "sioms/service/AlertService.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/AuthService.h"
#include "sioms/service/BillingService.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/PurchaseOrderService.h"
#include "sioms/service/ReportService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/service/SupplierService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Top-level console application wiring login, forced password change, and role dashboards.
 */
class Application {
public:
    /** @brief Constructs Application backed by CSV files inside dataDir. */
    Application(std::string dataDir, ConsoleIO& io);

    /** @brief Runs login and dashboard loop until Exit or EOF. */
    void run();

private:
    std::string dataDir_;
    ConsoleIO& io_;
    AppConfig config_;

    std::shared_ptr<AuthService> authService_;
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

    bool handleLogin();
    void handleForcedPasswordChange(const std::string& username, const std::string& oldPassword);
    void runAdminDashboard();
    void runOperatorDashboard();
    void runOperatorProductLookup();
    void runOperatorInventoryView();
};

}  // namespace sioms

#endif  // SIOMS_UI_APPLICATION_H
