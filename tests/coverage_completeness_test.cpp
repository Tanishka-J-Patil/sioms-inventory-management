#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

#include "sioms/domain/Batch.h"
#include "sioms/domain/Customer.h"
#include "sioms/domain/Invoice.h"
#include "sioms/domain/Order.h"
#include "sioms/domain/Payment.h"
#include "sioms/domain/PaymentMethod.h"
#include "sioms/domain/Product.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/domain/StockMovement.h"
#include "sioms/domain/Supplier.h"
#include "sioms/domain/User.h"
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

class CovDir {
public:
    explicit CovDir(const std::string& name)
        : path_(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~CovDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    std::string file(const std::string& f) const { return (path_ / f).string(); }

private:
    std::filesystem::path path_;
};

TEST(CoverageCompletenessTest, DomainValidationAndMutators) {
    // Product mutators and error branches
    ElectronicProduct ep("E1", "Phone", "Mob", 10000, 15000, 5, 2, 12);
    ep.setName("Phone Pro");
    ep.setCategory("Smartphones");
    ep.setPurchasePricePaise(11000);
    ep.setSellingPricePaise(16000);
    ep.setQuantity(8);
    ep.setMinStockLevel(3);
    ep.setWarrantyMonths(24);
    ep.deactivate();
    EXPECT_FALSE(ep.isSellable(Date(2026, 12, 6)));
    ep.activate();
    EXPECT_TRUE(ep.isSellable(Date(2026, 12, 6)));

    EXPECT_THROW(ep.setName(""), InvalidQuantityException);
    EXPECT_THROW(ep.setCategory(""), InvalidQuantityException);
    EXPECT_THROW(ep.setPurchasePricePaise(-1), InvalidQuantityException);
    EXPECT_THROW(ep.setSellingPricePaise(-1), InvalidQuantityException);
    EXPECT_THROW(ep.setQuantity(-1), InvalidQuantityException);
    EXPECT_THROW(ep.setMinStockLevel(-1), InvalidQuantityException);
    EXPECT_THROW(ep.setWarrantyMonths(-1), InvalidQuantityException);
    EXPECT_THROW(ElectronicProduct("E2", "X", "Y", 1, 2, 1, 0, -1), InvalidQuantityException);

    PerishableProduct pp("P1", "Milk", "Dairy", 400, 600, 3, 1, 7);
    pp.setDefaultShelfLifeDays(10);
    EXPECT_EQ(pp.defaultShelfLifeDays(), 10);
    EXPECT_THROW(pp.setDefaultShelfLifeDays(0), InvalidQuantityException);
    EXPECT_THROW(PerishableProduct("P2", "X", "Y", 1, 2, 1, 0, 0), InvalidQuantityException);
    EXPECT_EQ(GeneralProduct("G1", "Box", "Pack", 10, 20, 1, 0).describe(), "Box [General]");

    // Batch mutators & errors
    Batch b("B1", "P1", Date(2026, 12, 1), Date(2026, 12, 10), 5, 5, 100);
    b.deduct(2);
    EXPECT_EQ(b.remainingQty(), 3);
    b.restore(4);  // exceeds initial 5 -> updates initialQty cleanly
    EXPECT_EQ(b.remainingQty(), 7);
    EXPECT_THROW(b.deduct(0), InvalidQuantityException);
    EXPECT_THROW(b.deduct(100), InsufficientStockException);
    EXPECT_THROW(b.restore(0), InvalidQuantityException);
    EXPECT_THROW(Batch("", "P1", Date(2026, 12, 1), std::nullopt, 5, 5, 100), InvalidQuantityException);
    EXPECT_THROW(Batch("B2", "P1", Date(2026, 12, 1), std::nullopt, 0, 0, 100), InvalidQuantityException);
    EXPECT_THROW(Batch("B2", "P1", Date(2026, 12, 1), std::nullopt, 5, 5, -1), InvalidQuantityException);

    // Supplier, Customer, User, StockMovement, Invoice, Payment, OrderItem validation
    Supplier s("S1", "Co", "Ken", "111", "a@b.c", "Addr");
    s.setCompany("Co Updated");
    s.setContactPerson("Ben");
    s.setPhone("222");
    s.setEmail("b@c.d");
    s.setAddress("New Addr");
    s.addSuppliedProduct("");
    s.addSuppliedProduct("P1");
    s.addSuppliedProduct("P1");
    EXPECT_EQ(s.suppliedProductIds().size(), 1u);
    EXPECT_THROW(s.setCompany(""), InvalidQuantityException);
    EXPECT_THROW(Supplier("", "Co", "", "", "", ""), InvalidQuantityException);

    Customer c("C1", "Alice", "111", "a@b.c", "Addr");
    c.setName("Alice B");
    c.setPhone("222");
    c.setEmail("x@y.z");
    c.setAddress("Town");
    EXPECT_THROW(c.setName(""), InvalidQuantityException);
    EXPECT_THROW(Customer("", "Alice", "", "", ""), InvalidQuantityException);

    EXPECT_THROW(StockMovement::reasonFromString("BadReason"), InvalidQuantityException);
    EXPECT_THROW(StockMovement("", "P1", "", 1, MovementReason::Receipt, "", Date(2026, 12, 1)),
                 InvalidQuantityException);
    EXPECT_THROW(StockMovement("M1", "P1", "", 0, MovementReason::Receipt, "", Date(2026, 12, 1)),
                 InvalidQuantityException);

    EXPECT_THROW(Invoice::statusFromString("Bad"), InvalidQuantityException);
    EXPECT_THROW(Invoice("", "SO1", "C1", Date(2026, 12, 1), 10, 0, 0, 10), InvalidQuantityException);
    EXPECT_THROW(Invoice("I1", "SO1", "C1", Date(2026, 12, 1), 10, 0, 0, 10, 20), InvalidQuantityException);
    EXPECT_THROW(Payment("", "I1", Date(2026, 12, 1), 10, "Cash", "R"), InvalidQuantityException);
    EXPECT_THROW(Payment("P1", "I1", Date(2026, 12, 1), 0, "Cash", "R"), InvalidQuantityException);
    EXPECT_FALSE(CashPayment().validate(0));
    EXPECT_FALSE(CardPayment("12ab", "AUTH").validate(100));

    EXPECT_THROW(User::roleFromString("Guest"), InvalidQuantityException);
    EXPECT_THROW(User("", UserRole::SalesOperator, "s", "h"), InvalidQuantityException);
    EXPECT_THROW(OrderItem("", 1, 10), InvalidQuantityException);
    EXPECT_THROW(OrderItem("P1", 0, 10), InvalidQuantityException);
    EXPECT_THROW(OrderItem("P1", 1, -10), InvalidQuantityException);

    // Order base & status strings
    PurchaseOrder po("PO-1", "S1", Date(2026, 12, 1));
    po.addItem(OrderItem("P1", 5, 100));
    EXPECT_EQ(po.grossSubtotalPaise(), 500);
    EXPECT_EQ(po.totalAmountPaise(), 500);
    po.place();
    po.cancel();
    EXPECT_EQ(po.status(), PurchaseOrderStatus::Cancelled);
    EXPECT_THROW(PurchaseOrder::statusFromString("BadStatus"), InvalidOrderStateException);
    EXPECT_THROW(SalesOrder::statusFromString("BadStatus"), InvalidOrderStateException);
}

TEST(CoverageCompletenessTest, ServicesReportsSupplierCustomerAuthAndConfig) {
    CovDir dir("sioms_cov_full");
    CsvConfigRepository cfgRepo(dir.file("config.csv"));
    AppConfig cfg;
    cfg.defaultGstBps = 1200;
    cfgRepo.save(cfg);
    EXPECT_EQ(cfgRepo.load().defaultGstBps, 1200);

    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(dir.file("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(dir.file("movements.csv"));
    auto supRepo = std::make_shared<CsvSupplierRepository>(dir.file("suppliers.csv"));
    auto custRepo = std::make_shared<CsvCustomerRepository>(dir.file("customers.csv"));
    auto poRepo = std::make_shared<CsvPurchaseOrderRepository>(dir.file("po.csv"), dir.file("po_items.csv"));
    auto soRepo = std::make_shared<CsvSalesOrderRepository>(dir.file("so.csv"), dir.file("so_items.csv"));
    auto invRepo = std::make_shared<CsvInvoiceRepository>(dir.file("invoices.csv"));
    auto payRepo = std::make_shared<CsvPaymentRepository>(dir.file("payments.csv"));
    auto userRepo = std::make_shared<CsvUserRepository>(dir.file("users.csv"));
    auto auditRepo = std::make_shared<CsvAuditRepository>(dir.file("audit.csv"));

    AuthService authSvc(userRepo);
    AuditService auditSvc(auditRepo);
    ProductService prodSvc(prodRepo);
    SupplierService supSvc(supRepo);
    CustomerService custSvc(custRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    PurchaseOrderService poSvc(poRepo, supRepo, prodRepo, invSvc);
    SalesOrderService soSvc(soRepo, custRepo, prodRepo, invSvc);
    BillingService billSvc(invRepo, payRepo, soRepo, custRepo, prodRepo);
    ReportService repSvc(soRepo, poRepo, prodRepo, batchRepo);

    authSvc.seedDefaultAdminIfEmpty();
    auto admin = authSvc.login("admin", "admin123");
    authSvc.createUser("op1", UserRole::SalesOperator, "Op#123");
    authSvc.resetPassword("op1", "Op#456", false);
    authSvc.setUserActive("op1", false);
    EXPECT_THROW(authSvc.login("op1", "Op#456"), AuthenticationException);
    authSvc.setUserActive("op1", true);
    EXPECT_EQ(authSvc.listAllUsers().size(), 2u);
    EXPECT_THROW(authSvc.setUserActive("admin", false), InvalidOrderStateException);
    EXPECT_THROW(authSvc.login("admin", "wrong"), AuthenticationException);

    // Supplier & Customer full CRUD & search
    supSvc.addSupplier(Supplier("S1", "Apex Co", "Rohan", "9111", "a@apex.in", "Delhi"));
    Supplier sUpd("S1", "Apex Global", "Rohan M", "9111", "a@apex.in", "Noida");
    supSvc.updateSupplier(sUpd);
    supSvc.linkSuppliedProduct("S1", "P1");
    EXPECT_EQ(supSvc.findById("S1")->company(), "Apex Global");
    EXPECT_EQ(supSvc.searchByName("apex").size(), 1u);
    EXPECT_EQ(supSvc.listAll().size(), 1u);

    custSvc.addCustomer(Customer("C1", "Priya", "9222", "p@x.com", "Pune"));
    custSvc.updateCustomer(Customer("C1", "Priya Patel", "9222", "p@x.com", "Mumbai"));
    EXPECT_EQ(custSvc.findById("C1")->name(), "Priya Patel");
    EXPECT_EQ(custSvc.searchByName("9222").size(), 1u);
    EXPECT_EQ(custSvc.listAll().size(), 1u);

    // Product batch add, update, quantity sort
    auto p1 = std::make_shared<GeneralProduct>("P1", "Mouse", "Tech", 500, 1000, 10, 5);
    auto p2 = std::make_shared<GeneralProduct>("P2", "Pad", "Tech", 200, 400, 0, 5);
    auto p3 = std::make_shared<GeneralProduct>("P3", "Desk", "Office", 5000, 8000, 3, 5);
    prodSvc.addProductsBatch({p1, p2, p3});
    p1->setName("Mouse V2");
    prodSvc.updateProduct(p1);
    EXPECT_EQ(prodSvc.listSortedByQuantity(true)[0]->id(), "P2");

    // Inventory queries
    EXPECT_EQ(invSvc.getOutOfStockProducts().size(), 1u);
    EXPECT_EQ(invSvc.getLowStockProducts().size(), 1u);
    EXPECT_FALSE(invSvc.hasTransactionHistory("P2"));

    // Purchase order -> receive -> cancel draft -> reports
    const Date d(2026, 12, 6);
    poSvc.createOrder("PO-1", "S1", {OrderItem("P1", 10, 500)}, d);
    poSvc.placeOrder("PO-1");
    poSvc.receiveStock("PO-1", {{"P1", 10}}, d);
    EXPECT_EQ(poSvc.getOrdersBySupplier("S1").size(), 1u);
    EXPECT_EQ(poSvc.listAll().size(), 1u);

    poSvc.createOrder("PO-2", "S1", {OrderItem("P3", 5, 5000)}, d);
    poSvc.cancelOrder("PO-2");

    soSvc.createOrder("SO-1", "C1", "admin", {OrderItem("P1", 4, 1000, 0, 1800)}, d);
    soSvc.confirmOrder("SO-1", d);
    EXPECT_EQ(soSvc.getOrdersByCustomer("C1").size(), 1u);
    EXPECT_EQ(soSvc.getOrdersByUser("admin").size(), 1u);
    EXPECT_EQ(soSvc.listAll().size(), 1u);

    billSvc.generateInvoice("SO-1", d);
    EXPECT_EQ(billSvc.listAllInvoices().size(), 1u);
    EXPECT_TRUE(billSvc.findBySalesOrderId("SO-1").has_value());

    // Reports
    const auto daily = repSvc.dailySalesReport(d);
    EXPECT_EQ(daily.unitsSold, 4);
    const auto pur = repSvc.purchaseReport(d, d);
    EXPECT_EQ(pur.unitsReceived, 10);
    EXPECT_EQ(repSvc.lowStockReport().size(), 2u);
    const auto best = repSvc.bestSellingProducts(2);
    ASSERT_FALSE(best.empty());
    EXPECT_EQ(best[0].productId, "P1");
    const auto slow = repSvc.slowMovingProducts(2);
    ASSERT_EQ(slow.size(), 2u);
    EXPECT_EQ(slow[0].unitsSold, 0);

    auditSvc.record("admin", "TEST", "P1", "Details", d);
    EXPECT_EQ(auditSvc.findByUsername("admin").size(), 1u);
    EXPECT_EQ(invSvc.getAllMovements().size(), 2u);
    EXPECT_EQ(invSvc.getAllBatches().size(), 1u);
}

}  // namespace
}  // namespace sioms
