#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/service/AlertService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"

namespace sioms {
namespace {

class InvTempDir {
public:
    explicit InvTempDir(const std::string& name)
        : path_(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~InvTempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    std::string file(const std::string& f) const { return (path_ / f).string(); }

private:
    std::filesystem::path path_;
};

TEST(InventoryTest, RuleR1StockNeverNegativeOnSaleOrDamage) {
    InvTempDir dir("sioms_r1_test");
    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(dir.file("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(dir.file("movements.csv"));

    ProductService prodSvc(prodRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P1", "Bolt", "Hardware", 100, 200, 0, 5));
    invSvc.receiveStock("P1", 5, 100, Date(2026, 12, 1), std::nullopt, "PO-1");

    EXPECT_THROW(invSvc.deductForSale("P1", 6, Date(2026, 12, 6), "SO-1"),
                 InsufficientStockException);
    EXPECT_THROW(invSvc.recordDamaged("P1", 6, Date(2026, 12, 6), "Broken"),
                 InsufficientStockException);

    // Verify quantity remained untouched at 5
    EXPECT_EQ((*prodRepo->findById("P1"))->quantity(), 5);
}

TEST(InventoryTest, FefoDeductsEarliestNonExpiredBatchAndSkipsExpired) {
    InvTempDir dir("sioms_fefo_test");
    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(dir.file("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(dir.file("movements.csv"));

    ProductService prodSvc(prodRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    prodSvc.addProduct(std::make_shared<PerishableProduct>("P_MILK", "Milk", "Dairy", 4000, 6000, 0, 5, 10));

    const Date today(2026, 12, 6);
    // Batch 1: already expired (cost 3000)
    auto bExpired = invSvc.receiveStock("P_MILK", 5, 3000, Date(2026, 11, 20), Date(2026, 12, 5), "PO-1");
    // Batch 2: expires later (2026-12-15, cost 4500)
    auto bLater = invSvc.receiveStock("P_MILK", 4, 4500, Date(2026, 12, 1), Date(2026, 12, 15), "PO-2");
    // Batch 3: expires sooner (2026-12-08, cost 4000)
    auto bSooner = invSvc.receiveStock("P_MILK", 3, 4000, Date(2026, 12, 2), Date(2026, 12, 8), "PO-3");

    // Deduct 5 units: must take 3 from bSooner (cost 4000) + 2 from bLater (cost 4500), skipping bExpired
    auto res = invSvc.deductForSale("P_MILK", 5, today, "SO-1");
    EXPECT_EQ(res.totalCogsPaise, 3 * 4000 + 2 * 4500);
    EXPECT_EQ(batchRepo->findById(bExpired.batchId())->remainingQty(), 5);
    EXPECT_EQ(batchRepo->findById(bSooner.batchId())->remainingQty(), 0);
    EXPECT_EQ(batchRepo->findById(bLater.batchId())->remainingQty(), 2);

    // Remaining non-expired is only 2; selling 3 must throw ExpiredProductException
    EXPECT_THROW(invSvc.deductForSale("P_MILK", 3, today, "SO-2"), ExpiredProductException);
}

TEST(InventoryTest, AlertThresholdsAtBelowAtAndAboveBoundaries) {
    InvTempDir dir("sioms_alert_test");
    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(dir.file("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(dir.file("movements.csv"));

    ProductService prodSvc(prodRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    AlertService alertSvc(prodRepo, batchRepo);

    // min=10, highMultiplier=3 -> boundary=30
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_ZERO", "Zero", "G", 100, 200, 0, 10));
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_BELOW", "Below", "G", 100, 200, 9, 10));
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_AT", "At", "G", 100, 200, 10, 10));
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_ABOVE", "Above", "G", 100, 200, 11, 10));
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_HIGH_AT", "HighAt", "G", 100, 200, 30, 10));
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P_HIGH_OVER", "HighOver", "G", 100, 200, 31, 10));

    prodSvc.addProduct(std::make_shared<PerishableProduct>("P_EXP", "Yogurt", "D", 100, 200, 0, 1, 7));
    const Date today(2026, 12, 6);
    invSvc.receiveStock("P_EXP", 2, 100, Date(2026, 12, 1), Date(2026, 12, 5), "PO-E1");   // expired (-1d)
    invSvc.receiveStock("P_EXP", 2, 100, Date(2026, 12, 1), Date(2026, 12, 13), "PO-E2");  // exactly +7d
    invSvc.receiveStock("P_EXP", 2, 100, Date(2026, 12, 1), Date(2026, 12, 14), "PO-E3");  // +8d (not soon)

    AlertConfig cfg;
    cfg.expiryWarningDays = 7;
    cfg.highStockMultiplier = 3;
    cfg.targetStockMultiplier = 2;

    const auto alerts = alertSvc.evaluateAlerts(today, cfg);
    auto hasAlert = [&](const std::string& pid, AlertType type) {
        for (const auto& a : alerts) {
            if (a.productId == pid && a.type == type) return true;
        }
        return false;
    };

    EXPECT_TRUE(hasAlert("P_ZERO", AlertType::OutOfStock));
    EXPECT_TRUE(hasAlert("P_BELOW", AlertType::LowStock));
    EXPECT_TRUE(hasAlert("P_AT", AlertType::LowStock));
    EXPECT_FALSE(hasAlert("P_ABOVE", AlertType::LowStock));
    EXPECT_FALSE(hasAlert("P_HIGH_AT", AlertType::UnusuallyHighStock));
    EXPECT_TRUE(hasAlert("P_HIGH_OVER", AlertType::UnusuallyHighStock));
    EXPECT_TRUE(hasAlert("P_EXP", AlertType::Expired));
    EXPECT_TRUE(hasAlert("P_EXP", AlertType::ExpiringSoon));

    // Exactly 1 ExpiringSoon alert for P_EXP (the +8d batch must not trigger)
    int expSoonCount = 0;
    for (const auto& a : alerts) {
        if (a.productId == "P_EXP" && a.type == AlertType::ExpiringSoon) {
            ++expSoonCount;
        }
    }
    EXPECT_EQ(expSoonCount, 1);
    EXPECT_EQ(AlertService::suggestReplenishment(6, 20), 14);
}

TEST(InventoryTest, MovementHistoryPreservesChronologicalOrder) {
    InvTempDir dir("sioms_mov_test");
    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(dir.file("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(dir.file("movements.csv"));

    ProductService prodSvc(prodRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    prodSvc.addProduct(std::make_shared<GeneralProduct>("P1", "Cable", "Tech", 500, 1000, 0, 2));

    const Date d(2026, 12, 6);
    invSvc.receiveStock("P1", 10, 500, d, std::nullopt, "PO-1");
    invSvc.deductForSale("P1", 3, d, "SO-1");
    invSvc.recordDamaged("P1", 1, d, "Bent pin");
    invSvc.recordReturn("P1", 2, d, "SO-1", "Customer return");

    const auto hist = invSvc.getMovementHistory("P1");
    ASSERT_EQ(hist.size(), 4u);
    EXPECT_EQ(hist[0].reason(), MovementReason::Receipt);
    EXPECT_EQ(hist[0].delta(), 10);
    EXPECT_EQ(hist[1].reason(), MovementReason::Sale);
    EXPECT_EQ(hist[1].delta(), -3);
    EXPECT_EQ(hist[2].reason(), MovementReason::Damaged);
    EXPECT_EQ(hist[2].delta(), -1);
    EXPECT_EQ(hist[3].reason(), MovementReason::Returned);
    EXPECT_EQ(hist[3].delta(), 2);
}

}  // namespace
}  // namespace sioms
