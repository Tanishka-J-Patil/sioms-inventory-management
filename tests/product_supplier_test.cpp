#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <sstream>

#include "sioms/domain/Product.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvSupplierRepository.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/SupplierService.h"

namespace sioms {
namespace {

class TempDir {
public:
    explicit TempDir(const std::string& name)
        : path_(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    std::string file(const std::string& filename) const {
        return (path_ / filename).string();
    }

private:
    std::filesystem::path path_;
};

TEST(ProductSupplierTest, PolymorphicBehaviorAndOperators) {
    ElectronicProduct ep("P1001", "Router", "Networking", 150000, 220000, 10, 3, 24);
    PerishableProduct pp("P1002", "Milk 1L", "Dairy", 4500, 6000, 20, 5, 7);
    GeneralProduct gp("P1003", "Notebook", "Stationery", 3000, 6000, 50, 10);

    EXPECT_EQ(ep.getType(), "Electronic");
    EXPECT_EQ(pp.getType(), "Perishable");
    EXPECT_EQ(gp.getType(), "General");
    EXPECT_NE(ep.describe().find("24 mo"), std::string::npos);
    EXPECT_NE(pp.describe().find("7 d"), std::string::npos);

    const Date today(2026, 12, 6);
    EXPECT_TRUE(ep.isSellable(today));
    EXPECT_TRUE(pp.isSellable(today));
    EXPECT_TRUE(gp < ep);
    EXPECT_TRUE(pp == gp);

    auto cloned = ep.clone();
    EXPECT_EQ(cloned->getType(), "Electronic");
    EXPECT_EQ(cloned->id(), "P1001");

    std::ostringstream oss;
    oss << ep;
    EXPECT_NE(oss.str().find("Rs. 2,200.00"), std::string::npos);
}

TEST(ProductSupplierTest, RuleR2RejectsDuplicateProductAndSupplierIds) {
    TempDir dir("sioms_r2_test");
    auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    auto supRepo = std::make_shared<CsvSupplierRepository>(dir.file("suppliers.csv"));
    ProductService prodSvc(prodRepo);
    SupplierService supSvc(supRepo);

    prodSvc.addProduct(std::make_shared<GeneralProduct>("P1001", "Pen", "Stationery", 500, 1000, 10, 2));
    EXPECT_THROW(
        prodSvc.addProduct(std::make_shared<GeneralProduct>("P1001", "Pen 2", "Stationery", 500, 1000, 5, 2)),
        DuplicateIdException);

    supSvc.addSupplier(Supplier("S1001", "Acme Corp", "Ravi", "9999999999", "a@b.com", "Delhi"));
    EXPECT_THROW(
        supSvc.addSupplier(Supplier("S1001", "Dup Corp", "Sam", "8888888888", "x@y.com", "Mumbai")),
        DuplicateIdException);
}

TEST(ProductSupplierTest, RuleR3RejectsNegativePriceAndInvalidQuantity) {
    EXPECT_THROW(GeneralProduct("P1", "BadPrice", "Cat", -100, 500, 1, 0), InvalidQuantityException);
    EXPECT_THROW(GeneralProduct("P1", "BadSell", "Cat", 100, -1, 1, 0), InvalidQuantityException);
    EXPECT_THROW(GeneralProduct("P1", "BadQty", "Cat", 100, 200, -5, 0), InvalidQuantityException);

    GeneralProduct p("P1", "Item", "Cat", 100, 200, 5, 1);
    EXPECT_THROW(p.addStock(0), InvalidQuantityException);
    EXPECT_THROW(p.addStock(-3), InvalidQuantityException);
    EXPECT_THROW(p.deductStock(0), InvalidQuantityException);
}

TEST(ProductSupplierTest, OverloadedFindSearchSortAndCsvPersistence) {
    TempDir dir("sioms_search_test");
    {
        auto prodRepo = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
        ProductService svc(prodRepo);
        svc.addProduct(std::make_shared<ElectronicProduct>("P1001", "USB Mouse", "Peripherals", 30000, 50000, 15, 5, 12));
        svc.addProduct(std::make_shared<PerishableProduct>("P1002", "Cheese Block", "Dairy", 15000, 25000, 8, 4, 14));
        svc.addProduct(std::make_shared<GeneralProduct>("P1003", "Desk Lamp", "Office", 40000, 80000, 3, 2));

        // Overloaded find(ProductId) vs find(name)
        auto byId = svc.find(ProductId("P1001"));
        ASSERT_TRUE(byId.has_value());
        EXPECT_EQ((*byId)->getType(), "Electronic");

        auto byName = svc.find("cheese");
        ASSERT_EQ(byName.size(), 1u);
        EXPECT_EQ(byName[0]->id(), "P1002");

        // Overloaded search by price range & category
        EXPECT_EQ(svc.search(20000, 60000).size(), 2u);
        EXPECT_EQ(svc.search("Office", true).size(), 1u);

        auto sortedPrice = svc.listSortedByPrice(true);
        ASSERT_EQ(sortedPrice.size(), 3u);
        EXPECT_EQ(sortedPrice[0]->id(), "P1002");
        EXPECT_EQ(sortedPrice[2]->id(), "P1003");

        // R8: deactivate when referenced by history vs remove when unreferenced
        EXPECT_TRUE(svc.removeOrDeactivate("P1001", true));
        auto reloaded = svc.findById("P1001");
        ASSERT_TRUE(reloaded.has_value());
        EXPECT_FALSE((*reloaded)->isActive());
        EXPECT_TRUE(svc.removeOrDeactivate("P1003", false));
        EXPECT_FALSE(svc.findById("P1003").has_value());
    }

    // Verify persistence across repository reload
    auto repo2 = std::make_shared<CsvProductRepository>(dir.file("products.csv"));
    EXPECT_EQ(repo2->count(), 2u);
    auto p1 = repo2->findById("P1001");
    ASSERT_TRUE(p1.has_value());
    EXPECT_EQ((*p1)->getType(), "Electronic");
    EXPECT_FALSE((*p1)->isActive());
}

}  // namespace
}  // namespace sioms
