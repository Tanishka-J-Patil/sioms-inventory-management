#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvAuditRepository.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvInvoiceRepository.h"
#include "sioms/repository/CsvPaymentRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvPurchaseOrderRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/repository/CsvSupplierRepository.h"
#include "sioms/repository/CsvUserRepository.h"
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

namespace sioms {
namespace {

class GovernanceFixture {
public:
    explicit GovernanceFixture(const std::string& name)
        : dir(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);

        prodRepo = std::make_shared<CsvProductRepository>(file("products.csv"));
        batchRepo = std::make_shared<CsvBatchRepository>(file("batches.csv"));
        movRepo = std::make_shared<CsvStockMovementRepository>(file("movements.csv"));
        supRepo = std::make_shared<CsvSupplierRepository>(file("suppliers.csv"));
        custRepo = std::make_shared<CsvCustomerRepository>(file("customers.csv"));
        poRepo = std::make_shared<CsvPurchaseOrderRepository>(file("po.csv"), file("po_items.csv"));
        soRepo = std::make_shared<CsvSalesOrderRepository>(file("so.csv"), file("so_items.csv"));
        invRepo = std::make_shared<CsvInvoiceRepository>(file("invoices.csv"));
        payRepo = std::make_shared<CsvPaymentRepository>(file("payments.csv"));
        userRepo = std::make_shared<CsvUserRepository>(file("users.csv"));
        auditRepo = std::make_shared<CsvAuditRepository>(file("audit.csv"));

        authSvc = std::make_shared<AuthService>(userRepo);
        auditSvc = std::make_unique<AuditService>(auditRepo);
        auditSvc->setPermissionChecker(authSvc);

        prodSvc = std::make_unique<ProductService>(prodRepo);
        supSvc = std::make_unique<SupplierService>(supRepo);
        custSvc = std::make_unique<CustomerService>(custRepo);
        invSvc = std::make_unique<InventoryService>(prodRepo, batchRepo, movRepo);
        poSvc = std::make_unique<PurchaseOrderService>(poRepo, supRepo, prodRepo, *invSvc);
        soSvc = std::make_unique<SalesOrderService>(soRepo, custRepo, prodRepo, *invSvc);
        billSvc = std::make_unique<BillingService>(invRepo, payRepo, soRepo, custRepo, prodRepo);
        alertSvc = std::make_unique<AlertService>(prodRepo, batchRepo);
        repSvc = std::make_unique<ReportService>(soRepo, poRepo, prodRepo, batchRepo);

        prodSvc->attachGovernance(authSvc, auditSvc.get());
        supSvc->attachGovernance(authSvc, auditSvc.get());
        custSvc->attachGovernance(authSvc, auditSvc.get());
        invSvc->attachGovernance(authSvc, auditSvc.get());
        poSvc->attachGovernance(authSvc, auditSvc.get());
        soSvc->attachGovernance(authSvc, auditSvc.get());
        billSvc->attachGovernance(authSvc, auditSvc.get());
        alertSvc->setPermissionChecker(authSvc);
        repSvc->setPermissionChecker(authSvc);
    }
    ~GovernanceFixture() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
    std::string file(const std::string& f) const { return (dir / f).string(); }

    std::filesystem::path dir;
    std::shared_ptr<CsvProductRepository> prodRepo;
    std::shared_ptr<CsvBatchRepository> batchRepo;
    std::shared_ptr<CsvStockMovementRepository> movRepo;
    std::shared_ptr<CsvSupplierRepository> supRepo;
    std::shared_ptr<CsvCustomerRepository> custRepo;
    std::shared_ptr<CsvPurchaseOrderRepository> poRepo;
    std::shared_ptr<CsvSalesOrderRepository> soRepo;
    std::shared_ptr<CsvInvoiceRepository> invRepo;
    std::shared_ptr<CsvPaymentRepository> payRepo;
    std::shared_ptr<CsvUserRepository> userRepo;
    std::shared_ptr<CsvAuditRepository> auditRepo;

    std::shared_ptr<AuthService> authSvc;
    std::unique_ptr<AuditService> auditSvc;
    std::unique_ptr<ProductService> prodSvc;
    std::unique_ptr<SupplierService> supSvc;
    std::unique_ptr<CustomerService> custSvc;
    std::unique_ptr<InventoryService> invSvc;
    std::unique_ptr<PurchaseOrderService> poSvc;
    std::unique_ptr<SalesOrderService> soSvc;
    std::unique_ptr<BillingService> billSvc;
    std::unique_ptr<AlertService> alertSvc;
    std::unique_ptr<ReportService> repSvc;
};

TEST(AuthReportTest, PermissionMatrixAcrossAllRolesAndServiceEntryPoints) {
    GovernanceFixture fx("sioms_rbac_test");
    fx.authSvc->seedDefaultAdminIfEmpty();

    // Unauthenticated calls must throw AuthenticationException
    EXPECT_THROW(fx.prodSvc->listAll(), AuthenticationException);

    // Exhaustive role/action static matrix check
    const ServiceAction allActions[] = {
        ServiceAction::ViewProducts, ServiceAction::ManageProducts,
        ServiceAction::ViewSuppliers, ServiceAction::ManageSuppliers,
        ServiceAction::ViewCustomers, ServiceAction::ManageCustomers,
        ServiceAction::ViewInventory, ServiceAction::ManageInventory,
        ServiceAction::ManagePurchaseOrders, ServiceAction::CreateSalesOrder,
        ServiceAction::ViewAllSalesOrders, ServiceAction::ViewOwnSalesOrders,
        ServiceAction::ManageBilling, ServiceAction::ViewAlerts,
        ServiceAction::ViewFullReports, ServiceAction::ViewOwnReports,
        ServiceAction::ManageUsers, ServiceAction::ViewAuditLog
    };
    for (ServiceAction a : allActions) {
        EXPECT_TRUE(AuthService::hasPermission(UserRole::Administrator, a));
    }
    EXPECT_TRUE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ViewProducts));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ManageProducts));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ManageSuppliers));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ManagePurchaseOrders));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ManageInventory));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ViewAllSalesOrders));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ViewFullReports));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ManageUsers));
    EXPECT_FALSE(AuthService::hasPermission(UserRole::SalesOperator, ServiceAction::ViewAuditLog));

    // Login as admin, seed fixtures & create operator
    User admin = fx.authSvc->login("admin", "admin123");
    EXPECT_TRUE(admin.mustChangePassword());
    fx.authSvc->changePassword("admin", "admin123", "AdminNew#1");
    EXPECT_FALSE(fx.authSvc->currentUser()->mustChangePassword());

    fx.authSvc->createUser("op1", UserRole::SalesOperator, "OpPass#1");
    EXPECT_THROW(fx.authSvc->createUser("op1", UserRole::SalesOperator, "Dup"), DuplicateIdException);

    fx.prodSvc->addProduct(std::make_shared<GeneralProduct>("P1", "Stapler", "Office", 1000, 2000, 10, 2));
    fx.supSvc->addSupplier(Supplier("S1", "Sup", "Bob", "900", "s@x.com", "City"));
    fx.custSvc->addCustomer(Customer("C1", "Cust", "800", "c@x.com", "Town"));
    fx.authSvc->logout();

    // Login as SalesOperator and test service entry points
    fx.authSvc->login("op1", "OpPass#1");
    EXPECT_NO_THROW(fx.prodSvc->listAll());
    EXPECT_NO_THROW(fx.custSvc->listAll());
    EXPECT_NO_THROW(fx.alertSvc->evaluateAlerts(Date(2026, 12, 6)));
    EXPECT_NO_THROW(fx.soSvc->createOrder("SO-OP1", "C1", "op1", {OrderItem("P1", 2, 2000)}, Date(2026, 12, 6)));
    EXPECT_NO_THROW(fx.soSvc->confirmOrder("SO-OP1", Date(2026, 12, 6)));
    EXPECT_NO_THROW(fx.billSvc->generateInvoice("SO-OP1", Date(2026, 12, 6)));
    EXPECT_NO_THROW(fx.soSvc->getOrdersByUser("op1"));
    EXPECT_NO_THROW(fx.repSvc->dailySalesReport(Date(2026, 12, 6), "op1"));

    // Forbidden operations for SalesOperator
    EXPECT_THROW(fx.prodSvc->addProduct(std::make_shared<GeneralProduct>("P2", "X", "Y", 10, 20, 1, 0)),
                 PermissionDeniedException);
    EXPECT_THROW(fx.supSvc->addSupplier(Supplier("S2", "S2", "A", "1", "a@b", "Z")),
                 PermissionDeniedException);
    EXPECT_THROW(fx.invSvc->recordDamaged("P1", 1, Date(2026, 12, 6)), PermissionDeniedException);
    EXPECT_THROW(fx.poSvc->createOrder("PO-X", "S1", {OrderItem("P1", 5, 1000)}, Date(2026, 12, 6)),
                 PermissionDeniedException);
    EXPECT_THROW(fx.soSvc->listAll(), PermissionDeniedException);
    EXPECT_THROW(fx.repSvc->dailySalesReport(Date(2026, 12, 6)), PermissionDeniedException);
    EXPECT_THROW(fx.authSvc->createUser("op2", UserRole::SalesOperator, "x"),
                 PermissionDeniedException);
    EXPECT_THROW(fx.auditSvc->listAll(), PermissionDeniedException);
}

TEST(AuthReportTest, RuleR12GrossProfitUsesMixedBatchCogsNotTotalPurchases) {
    GovernanceFixture fx("sioms_r12_test");
    fx.authSvc->seedDefaultAdminIfEmpty();
    fx.authSvc->login("admin", "admin123");

    fx.prodSvc->addProduct(std::make_shared<PerishableProduct>("P_JUICE", "Juice", "Bev", 10000, 25000, 0, 5, 30));
    fx.supSvc->addSupplier(Supplier("S1", "FreshCo", "Ken", "999", "k@f.com", "Delhi"));
    fx.custSvc->addCustomer(Customer("C1", "Retailer", "888", "r@c.com", "Mumbai"));

    const Date d(2026, 12, 6);
    // Batch 1: 10 @ Rs. 100.00 (10000 paise), earlier expiry
    fx.poSvc->createOrder("PO-1", "S1", {OrderItem("P_JUICE", 10, 10000)}, d);
    fx.poSvc->placeOrder("PO-1");
    fx.poSvc->receiveStock("PO-1", {{"P_JUICE", 10}}, d, {{"P_JUICE", Date(2026, 12, 10)}});

    // Batch 2: 10 @ Rs. 150.00 (15000 paise), later expiry
    fx.poSvc->createOrder("PO-2", "S1", {OrderItem("P_JUICE", 10, 15000)}, d);
    fx.poSvc->placeOrder("PO-2");
    fx.poSvc->receiveStock("PO-2", {{"P_JUICE", 10}}, d, {{"P_JUICE", Date(2026, 12, 20)}});

    // Sell 15 units @ Rs. 250.00 (25000 paise)
    // Net Revenue = 15 * 25000 = 375000 paise
    // FEFO COGS = 10 * 10000 + 5 * 15000 = 175000 paise
    // Gross Profit = 375000 - 175000 = 200000 paise (NOT 375000 - 250000 = 125000)
    fx.soSvc->createOrder("SO-1", "C1", "admin",
                          {OrderItem("P_JUICE", 15, 25000, 0, 1800)}, d);
    fx.soSvc->confirmOrder("SO-1", d);

    const auto monthly = fx.repSvc->monthlySalesReport(2026, 12);
    EXPECT_EQ(monthly.unitsSold, 15);
    EXPECT_EQ(monthly.netRevenuePaise, 375000);
    EXPECT_EQ(monthly.cogsPaise, 175000);
    EXPECT_EQ(monthly.grossProfitPaise, 200000);

    // Remaining inventory: 5 units @ 15000 = 75000 paise
    const auto val = fx.repSvc->inventoryValuationReport();
    EXPECT_EQ(val.totalUnits, 5);
    EXPECT_EQ(val.totalCostValuePaise, 75000);
}

TEST(AuthReportTest, RuleR13UsersCsvNeverStoresPlaintextPasswordsAndAuditRecordsActions) {
    GovernanceFixture fx("sioms_r13_test");
    fx.authSvc->seedDefaultAdminIfEmpty();
    fx.authSvc->login("admin", "admin123");
    fx.authSvc->createUser("cashier1", UserRole::SalesOperator, "SuperSecret#2026");
    fx.auditSvc->record("admin", "CREATE_USER", "cashier1", "Created operator");

    std::ifstream in(fx.file("users.csv"));
    ASSERT_TRUE(in.is_open());
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string csvText = ss.str();

    EXPECT_EQ(csvText.find("admin123"), std::string::npos);
    EXPECT_EQ(csvText.find("SuperSecret#2026"), std::string::npos);
    EXPECT_NE(csvText.find("cashier1"), std::string::npos);
    EXPECT_GE(fx.auditSvc->listAll().size(), 1u);
}

}  // namespace
}  // namespace sioms
