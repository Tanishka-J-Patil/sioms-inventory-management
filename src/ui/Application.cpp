#include "sioms/ui/Application.h"

#include <filesystem>
#include <sstream>

#include "sioms/repository/CsvAuditRepository.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvConfigRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvInvoiceRepository.h"
#include "sioms/repository/CsvPaymentRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvPurchaseOrderRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/repository/CsvSupplierRepository.h"
#include "sioms/repository/CsvUserRepository.h"
#include "sioms/ui/AlertMenu.h"
#include "sioms/ui/BillingMenu.h"
#include "sioms/ui/CustomerMenu.h"
#include "sioms/ui/InventoryMenu.h"
#include "sioms/ui/ProductMenu.h"
#include "sioms/ui/PurchaseOrderMenu.h"
#include "sioms/ui/ReportMenu.h"
#include "sioms/ui/SalesOrderMenu.h"
#include "sioms/ui/SupplierMenu.h"
#include "sioms/ui/UserMenu.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

std::string joinPath(const std::string& dir, const std::string& file) {
    return (std::filesystem::path(dir) / file).string();
}

}  // namespace

Application::Application(std::string dataDir, ConsoleIO& io)
    : dataDir_(std::move(dataDir)), io_(io) {
    Logger::setLogFile(joinPath(dataDir_, "sioms.log"));
    CsvConfigRepository cfgRepo(joinPath(dataDir_, "config.csv"));
    config_ = cfgRepo.load();

    auto prodRepo = std::make_shared<CsvProductRepository>(joinPath(dataDir_, "products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(joinPath(dataDir_, "product_batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(joinPath(dataDir_, "stock_movements.csv"));
    auto supRepo = std::make_shared<CsvSupplierRepository>(joinPath(dataDir_, "suppliers.csv"));
    auto custRepo = std::make_shared<CsvCustomerRepository>(joinPath(dataDir_, "customers.csv"));
    auto poRepo = std::make_shared<CsvPurchaseOrderRepository>(
        joinPath(dataDir_, "purchase_orders.csv"), joinPath(dataDir_, "purchase_order_items.csv"));
    auto soRepo = std::make_shared<CsvSalesOrderRepository>(
        joinPath(dataDir_, "sales_orders.csv"), joinPath(dataDir_, "sales_order_items.csv"));
    auto invRepo = std::make_shared<CsvInvoiceRepository>(joinPath(dataDir_, "invoices.csv"));
    auto payRepo = std::make_shared<CsvPaymentRepository>(joinPath(dataDir_, "payments.csv"));
    auto userRepo = std::make_shared<CsvUserRepository>(joinPath(dataDir_, "users.csv"));
    auto auditRepo = std::make_shared<CsvAuditRepository>(joinPath(dataDir_, "audit_log.csv"));

    authService_ = std::make_shared<AuthService>(userRepo);
    authService_->seedDefaultAdminIfEmpty();
    auditService_ = std::make_unique<AuditService>(auditRepo);
    auditService_->setPermissionChecker(authService_);

    productService_ = std::make_unique<ProductService>(prodRepo);
    supplierService_ = std::make_unique<SupplierService>(supRepo);
    customerService_ = std::make_unique<CustomerService>(custRepo);
    inventoryService_ = std::make_unique<InventoryService>(prodRepo, batchRepo, movRepo);
    poService_ = std::make_unique<PurchaseOrderService>(poRepo, supRepo, prodRepo, *inventoryService_);
    soService_ = std::make_unique<SalesOrderService>(soRepo, custRepo, prodRepo, *inventoryService_);
    billingService_ = std::make_unique<BillingService>(invRepo, payRepo, soRepo, custRepo, prodRepo);
    alertService_ = std::make_unique<AlertService>(prodRepo, batchRepo);
    reportService_ = std::make_unique<ReportService>(soRepo, poRepo, prodRepo, batchRepo);

    productService_->attachGovernance(authService_, auditService_.get());
    supplierService_->attachGovernance(authService_, auditService_.get());
    customerService_->attachGovernance(authService_, auditService_.get());
    inventoryService_->attachGovernance(authService_, auditService_.get());
    poService_->attachGovernance(authService_, auditService_.get());
    soService_->attachGovernance(authService_, auditService_.get());
    billingService_->attachGovernance(authService_, auditService_.get());
    alertService_->setPermissionChecker(authService_);
    reportService_->setPermissionChecker(authService_);
}

void Application::run() {
    while (true) {
        io_.printBanner("SMART INVENTORY & ORDER MANAGEMENT");
        io_.printMenuOptions({"Login", "Exit"});
        auto choice = io_.readInt("Select option: ", 1, 2);
        if (!choice.has_value() || *choice == 2) {
            io_.println("Goodbye!");
            return;
        }
        if (handleLogin()) {
            const auto user = authService_->currentUser();
            if (user && user->role() == UserRole::Administrator) {
                runAdminDashboard();
            } else if (user) {
                runOperatorDashboard();
            }
            authService_->logout();
        }
    }
}

bool Application::handleLogin() {
    auto username = io_.readLine("Username: ");
    auto password = io_.readLine("Password: ");
    if (!username || !password) return false;
    try {
        User u = authService_->login(*username, *password);
        auditService_->record(u.username(), "LOGIN", u.username(), "Success");
        if (u.mustChangePassword()) {
            handleForcedPasswordChange(u.username(), *password);
        }
        return authService_->currentUser().has_value();
    } catch (const std::exception& ex) {
        io_.printError(ex.what());
        return false;
    }
}

void Application::handleForcedPasswordChange(const std::string& username,
                                             const std::string& oldPassword) {
    io_.printBanner("FIRST LOGIN PASSWORD CHANGE");
    io_.println("Security policy requires changing the default password.");
    while (true) {
        auto newPass = io_.readLine("Enter new password: ");
        auto confirmPass = io_.readLine("Confirm new password: ");
        if (!newPass || !confirmPass) {
            authService_->logout();
            return;
        }
        if (*newPass != *confirmPass || *newPass == oldPassword) {
            io_.printError("Passwords must match and differ from the temporary password.");
            continue;
        }
        try {
            authService_->changePassword(username, oldPassword, *newPass);
            auditService_->record(username, "FORCE_PASSWORD_CHANGE", username, "");
            io_.printSuccess("Password updated successfully.");
            return;
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void Application::runAdminDashboard() {
    AlertConfig alertCfg{config_.alertExpiryDays, config_.highStockMultiplier,
                         config_.targetStockMultiplier};
    while (true) {
        io_.printBanner("ADMIN DASHBOARD");
        io_.printMenuOptions({
            "Product",
            "Supplier",
            "Customer",
            "Inventory",
            "Purchase Orders",
            "Sales Orders",
            "Billing & Invoices",
            "Stock Alerts",
            "Reports & Analytics",
            "User Management",
            "Logout"
        });
        auto choice = io_.readInt("Select option: ", 1, 11);
        if (!choice.has_value() || *choice == 11) return;
        try {
            switch (*choice) {
                case 1: ProductMenu(io_, *productService_).run(); break;
                case 2: SupplierMenu(io_, *supplierService_).run(); break;
                case 3: CustomerMenu(io_, *customerService_, *soService_).run(); break;
                case 4: InventoryMenu(io_, *inventoryService_, *productService_).run(); break;
                case 5: PurchaseOrderMenu(io_, *poService_, *productService_).run(); break;
                case 6: SalesOrderMenu(io_, *soService_, *productService_, config_.defaultGstBps,
                                       config_.defaultDiscountBps).run(
                                           authService_->activeUsername(), true); break;
                case 7: BillingMenu(io_, *billingService_).run(); break;
                case 8: AlertMenu(io_, *alertService_, alertCfg).run(); break;
                case 9: ReportMenu(io_, *reportService_).run(authService_->activeUsername(), true); break;
                case 10: UserMenu(io_, *authService_, *auditService_).run(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void Application::runOperatorDashboard() {
    AlertConfig alertCfg{config_.alertExpiryDays, config_.highStockMultiplier,
                         config_.targetStockMultiplier};
    while (true) {
        io_.printBanner("SALES OPERATOR DASHBOARD");
        io_.printMenuOptions({
            "View / Search Products",
            "Customer Management",
            "View Inventory",
            "Sales Orders",
            "Billing & Invoices",
            "Stock Alerts",
            "My Sales Reports",
            "Change Password",
            "Logout"
        });
        auto choice = io_.readInt("Select option: ", 1, 9);
        if (!choice.has_value() || *choice == 9) return;
        try {
            switch (*choice) {
                case 1: runOperatorProductLookup(); break;
                case 2: CustomerMenu(io_, *customerService_, *soService_).run(); break;
                case 3: runOperatorInventoryView(); break;
                case 4: SalesOrderMenu(io_, *soService_, *productService_, config_.defaultGstBps,
                                       config_.defaultDiscountBps).run(
                                           authService_->activeUsername(), false); break;
                case 5: BillingMenu(io_, *billingService_).run(); break;
                case 6: AlertMenu(io_, *alertService_, alertCfg).run(); break;
                case 7: ReportMenu(io_, *reportService_).run(authService_->activeUsername(), false); break;
                case 8: {
                    auto oldP = io_.readLine("Current Password: ");
                    auto newP = io_.readLine("New Password: ");
                    if (oldP && newP) {
                        authService_->changePassword(authService_->activeUsername(), *oldP, *newP);
                        io_.printSuccess("Password changed.");
                    }
                    break;
                }
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void Application::runOperatorProductLookup() {
    io_.printBanner("PRODUCTS (READ-ONLY)");
    for (const auto& p : productService_->listAll(true)) {
        std::ostringstream oss;
        oss << *p;
        io_.println(oss.str());
    }
}

void Application::runOperatorInventoryView() {
    io_.printBanner("INVENTORY (READ-ONLY)");
    for (const auto& p : productService_->listAll(true)) {
        io_.println(p->id() + " | " + p->name() + " | Qty: " + std::to_string(p->quantity()) +
                    " | Min: " + std::to_string(p->minStockLevel()));
    }
}

}  // namespace sioms
