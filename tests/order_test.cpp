#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvPurchaseOrderRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/repository/CsvSupplierRepository.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/PurchaseOrderService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/service/SupplierService.h"

namespace sioms {
namespace {

class OrderFixture {
public:
    explicit OrderFixture(const std::string& name)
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

        prodSvc = std::make_unique<ProductService>(prodRepo);
        supSvc = std::make_unique<SupplierService>(supRepo);
        custSvc = std::make_unique<CustomerService>(custRepo);
        invSvc = std::make_unique<InventoryService>(prodRepo, batchRepo, movRepo);
        poSvc = std::make_unique<PurchaseOrderService>(poRepo, supRepo, prodRepo, *invSvc);
        soSvc = std::make_unique<SalesOrderService>(soRepo, custRepo, prodRepo, *invSvc);

        supSvc->addSupplier(Supplier("S1", "Supplier One", "Ali", "9000", "s@x.com", "City"));
        custSvc->addCustomer(Customer("C1", "Customer One", "8000", "c@x.com", "Town"));
        prodSvc->addProduct(std::make_shared<GeneralProduct>("P1", "Widget A", "Gen", 1000, 1500, 5, 2));
        prodSvc->addProduct(std::make_shared<GeneralProduct>("P2", "Widget B", "Gen", 2000, 3000, 10, 2));
        prodSvc->addProduct(std::make_shared<PerishableProduct>("P_EXP", "Cheese", "Food", 500, 800, 0, 1, 5));
    }
    ~OrderFixture() {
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

    std::unique_ptr<ProductService> prodSvc;
    std::unique_ptr<SupplierService> supSvc;
    std::unique_ptr<CustomerService> custSvc;
    std::unique_ptr<InventoryService> invSvc;
    std::unique_ptr<PurchaseOrderService> poSvc;
    std::unique_ptr<SalesOrderService> soSvc;
};

TEST(OrderTest, RuleR5PartialReceiveAndIllegalTransitions) {
    OrderFixture fx("sioms_r5_test");
    const Date d(2026, 12, 6);
    fx.poSvc->createOrder("PO-1", "S1", {OrderItem("P1", 50, 1000)}, d);
    // Cannot receive Draft PO
    EXPECT_THROW(fx.poSvc->receiveStock("PO-1", {{"P1", 10}}, d), InvalidOrderStateException);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);

    fx.poSvc->placeOrder("PO-1");
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);  // Still 5 until received

    // Partial receive 30 of 50
    auto po = fx.poSvc->receiveStock("PO-1", {{"P1", 30}}, d);
    EXPECT_EQ(po.status(), PurchaseOrderStatus::PartiallyReceived);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 35);

    // Over-receive 25 rejected
    EXPECT_THROW(fx.poSvc->receiveStock("PO-1", {{"P1", 25}}, d), InvalidQuantityException);
    // Receive remaining 20
    po = fx.poSvc->receiveStock("PO-1", {{"P1", 20}}, d);
    EXPECT_EQ(po.status(), PurchaseOrderStatus::Received);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 55);

    // Second receive on Received PO throws InvalidOrderStateException
    EXPECT_THROW(fx.poSvc->receiveStock("PO-1", {{"P1", 1}}, d), InvalidOrderStateException);
}

TEST(OrderTest, RulesR4R6R7ConfirmDeductOnceAndCancelRestoreOnce) {
    OrderFixture fx("sioms_r467_test");
    const Date d(2026, 12, 6);

    // R4: Sell 10 when 5 exist -> reject on confirm
    fx.soSvc->createOrder("SO-TOO-MUCH", "C1", "admin", {OrderItem("P1", 10, 1500)}, d);
    EXPECT_THROW(fx.soSvc->confirmOrder("SO-TOO-MUCH", d), InsufficientStockException);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);

    // R7: Confirm deducts once, second confirm throws
    fx.soSvc->createOrder("SO-1", "C1", "admin", {OrderItem("P1", 3, 1500)}, d);
    auto so = fx.soSvc->confirmOrder("SO-1", d);
    EXPECT_EQ(so.status(), SalesOrderStatus::Confirmed);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 2);
    EXPECT_THROW(fx.soSvc->confirmOrder("SO-1", d), InvalidOrderStateException);

    // R6: Cancel restores once, second cancel throws without double-restoring
    so = fx.soSvc->cancelOrder("SO-1", d);
    EXPECT_EQ(so.status(), SalesOrderStatus::Cancelled);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);
    EXPECT_THROW(fx.soSvc->cancelOrder("SO-1", d), InvalidOrderStateException);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);
}

TEST(OrderTest, RuleR9ExpiredPerishableSaleThrowsExpiredProduct) {
    OrderFixture fx("sioms_r9_test");
    fx.invSvc->receiveStock("P_EXP", 5, 500, Date(2026, 11, 20), Date(2026, 12, 1), "PO-E");
    fx.soSvc->createOrder("SO-EXP", "C1", "admin", {OrderItem("P_EXP", 2, 800)}, Date(2026, 12, 6));
    EXPECT_THROW(fx.soSvc->confirmOrder("SO-EXP", Date(2026, 12, 6)), ExpiredProductException);
    EXPECT_EQ((*fx.prodRepo->findById("P_EXP"))->quantity(), 5);
}

TEST(OrderTest, RuleR11AtomicRollbackOnMidConfirmAndSimulatedFailure) {
    OrderFixture fx("sioms_r11_test");
    const Date d(2026, 12, 6);

    // Case 1: Item 1 (P1 qty 3) succeeds, Item 2 (P2 qty 50 > 10) fails -> P1 must remain 5
    fx.soSvc->createOrder("SO-FAIL-1", "C1", "admin",
                          {OrderItem("P1", 3, 1500), OrderItem("P2", 50, 3000)}, d);
    EXPECT_THROW(fx.soSvc->confirmOrder("SO-FAIL-1", d), InsufficientStockException);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);
    EXPECT_EQ((*fx.prodRepo->findById("P2"))->quantity(), 10);
    EXPECT_EQ(fx.soSvc->findById("SO-FAIL-1")->status(), SalesOrderStatus::Draft);

    // Case 2: All items valid, simulated mid-confirm StorageException -> rollback everything
    fx.soSvc->createOrder("SO-FAIL-2", "C1", "admin",
                          {OrderItem("P1", 2, 1500), OrderItem("P2", 4, 3000)}, d);
    EXPECT_THROW(
        fx.soSvc->confirmOrder("SO-FAIL-2", d, []() {
            throw StorageException("Simulated disk write failure mid-confirm");
        }),
        StorageException);
    EXPECT_EQ((*fx.prodRepo->findById("P1"))->quantity(), 5);
    EXPECT_EQ((*fx.prodRepo->findById("P2"))->quantity(), 10);
    EXPECT_EQ(fx.soSvc->findById("SO-FAIL-2")->status(), SalesOrderStatus::Draft);
    EXPECT_EQ(fx.movRepo->count(), 0u);
}

TEST(OrderTest, RuleR2DuplicateCustomerAndR8DeactivateReferencedProduct) {
    OrderFixture fx("sioms_r2_r8_test");
    EXPECT_THROW(fx.custSvc->addCustomer(Customer("C1", "Dup", "111", "x@y.com", "Addr")),
                 DuplicateIdException);

    fx.soSvc->createOrder("SO-REF", "C1", "admin", {OrderItem("P1", 1, 1500)}, Date(2026, 12, 6));
    EXPECT_TRUE(fx.soSvc->referencesProduct("P1"));
    EXPECT_TRUE(fx.prodSvc->removeOrDeactivate("P1", fx.soSvc->referencesProduct("P1")));
    auto p1 = fx.prodSvc->findById("P1");
    ASSERT_TRUE(p1.has_value());
    EXPECT_FALSE((*p1)->isActive());
}

}  // namespace
}  // namespace sioms
