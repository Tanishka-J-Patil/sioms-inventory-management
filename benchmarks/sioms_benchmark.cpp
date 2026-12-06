#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/Product.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvPurchaseOrderRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/ReportService.h"
#include "sioms/service/SalesOrderService.h"

namespace {

using Clock = std::chrono::steady_clock;

double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

}  // namespace

int main() {
    using namespace sioms;

    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "sioms_perf_benchmark";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    auto pathOf = [&](const std::string& name) { return (dir / name).string(); };

    auto prodRepo = std::make_shared<CsvProductRepository>(pathOf("products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(pathOf("batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(pathOf("movements.csv"));
    auto custRepo = std::make_shared<CsvCustomerRepository>(pathOf("customers.csv"));
    auto poRepo = std::make_shared<CsvPurchaseOrderRepository>(pathOf("po.csv"), pathOf("po_items.csv"));
    auto soRepo = std::make_shared<CsvSalesOrderRepository>(pathOf("so.csv"), pathOf("so_items.csv"));

    ProductService prodSvc(prodRepo);
    CustomerService custSvc(custRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    SalesOrderService soSvc(soRepo, custRepo, prodRepo, invSvc);
    ReportService repSvc(soRepo, poRepo, prodRepo, batchRepo);

    custSvc.addCustomer(Customer("C-BENCH", "Benchmark Customer", "9000000000", "b@x.com", "City"));

    // 1. Generate 10,000 products
    std::vector<std::shared_ptr<Product>> products;
    products.reserve(10000);
    for (int i = 0; i < 10000; ++i) {
        const std::string id = "P" + std::to_string(10000 + i);
        const std::int64_t buy = 10000 + (i % 500) * 100;
        const std::int64_t sell = buy + 5000;
        if (i % 3 == 0) {
            products.push_back(std::make_shared<ElectronicProduct>(
                id, "Gadget Model " + std::to_string(i), "Electronics", buy, sell, 1000, 10, 12));
        } else {
            products.push_back(std::make_shared<GeneralProduct>(
                id, "Supply Item " + std::to_string(i), "General", buy, sell, 1000, 10));
        }
    }
    prodSvc.addProductsBatch(products);

    // 2. Benchmark confirming 1,000 sales orders (with real CSV persistence)
    const Date today(2026, 12, 6);
    std::vector<SalesOrder> draftOrders;
    draftOrders.reserve(1000);
    for (int i = 0; i < 1000; ++i) {
        const std::string soId = "SO-CONF-" + std::to_string(i);
        const std::string pid = "P" + std::to_string(10000 + (i % 10000));
        draftOrders.emplace_back(soId, "C-BENCH", "bench", today, SalesOrderStatus::Draft,
                                 std::vector<OrderItem>{OrderItem(pid, 2, 15000, 0, 1800)});
    }
    soRepo->saveAll(draftOrders);

    const auto confirmStart = Clock::now();
    for (int i = 0; i < 1000; ++i) {
        soSvc.confirmOrder("SO-CONF-" + std::to_string(i), today);
    }
    const auto confirmEnd = Clock::now();
    const double confirmMs = elapsedMs(confirmStart, confirmEnd);
    const double ordersPerSec = 1000.0 / (confirmMs / 1000.0);

    // 3. Expand dataset to 50,000 sales order items (10,000 orders x 5 items each)
    std::vector<SalesOrder> bulkOrders;
    bulkOrders.reserve(10000);
    for (int i = 0; i < 10000; ++i) {
        std::vector<OrderItem> items;
        items.reserve(5);
        for (int j = 0; j < 5; ++j) {
            const std::string pid = "P" + std::to_string(10000 + ((i * 5 + j) % 10000));
            items.emplace_back(pid, 1, 20000, 0, 1800, 12000);
        }
        bulkOrders.emplace_back("SO-BULK-" + std::to_string(i), "C-BENCH", "bench", today,
                                SalesOrderStatus::Confirmed, std::move(items));
    }

    const auto saveStart = Clock::now();
    prodRepo->saveAll(products);
    soRepo->saveAll(bulkOrders);
    const auto saveEnd = Clock::now();
    const double fullCsvSaveMs = elapsedMs(saveStart, saveEnd);

    // 4. Full CSV reload time (10k products + 50k+ order items)
    const auto loadStart = Clock::now();
    CsvProductRepository reloadedProd(pathOf("products.csv"));
    CsvSalesOrderRepository reloadedSo(pathOf("so.csv"), pathOf("so_items.csv"));
    const auto loadEnd = Clock::now();
    const double fullCsvLoadMs = elapsedMs(loadStart, loadEnd);

    // 5. Product lookup by ID (10,000 lookups -> avg and p95 in microseconds)
    std::vector<double> lookupUs;
    lookupUs.reserve(10000);
    for (int i = 0; i < 10000; ++i) {
        const std::string pid = "P" + std::to_string(10000 + ((i * 7919) % 10000));
        const auto t0 = Clock::now();
        auto found = reloadedProd.findById(pid);
        const auto t1 = Clock::now();
        if (!found.has_value()) {
            std::cerr << "Lookup failed for " << pid << "\n";
            return 1;
        }
        lookupUs.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
    }
    const double avgLookupUs =
        std::accumulate(lookupUs.begin(), lookupUs.end(), 0.0) / static_cast<double>(lookupUs.size());
    std::sort(lookupUs.begin(), lookupUs.end());
    const double p95LookupUs = lookupUs[static_cast<std::size_t>(0.95 * static_cast<double>(lookupUs.size()))];

    // 6. Search by name (100 iterations)
    const auto searchStart = Clock::now();
    std::size_t totalHits = 0;
    for (int i = 0; i < 100; ++i) {
        totalHits += reloadedProd.searchByName("Gadget Model 99").size();
    }
    const auto searchEnd = Clock::now();
    const double avgSearchMs = elapsedMs(searchStart, searchEnd) / 100.0;

    // 7. Sort by price across 10,000 products
    ProductService reloadedProdSvc(std::make_shared<CsvProductRepository>(pathOf("products.csv")));
    const auto sortStart = Clock::now();
    auto sorted = reloadedProdSvc.listSortedByPrice(true);
    const auto sortEnd = Clock::now();
    const double sortMs = elapsedMs(sortStart, sortEnd);

    // 8. Monthly sales report across 50,000+ sales order items
    const auto repStart = Clock::now();
    const auto monthly = repSvc.monthlySalesReport(2026, 12);
    const auto repEnd = Clock::now();
    const double reportMs = elapsedMs(repStart, repEnd);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "=== SIOMS PERFORMANCE BENCHMARK (10k products, 50k+ order items) ===\n";
    std::cout << "Products loaded          : " << reloadedProd.count() << "\n";
    std::cout << "Sales orders loaded      : " << reloadedSo.count() << "\n";
    std::cout << "Monthly units reported   : " << monthly.unitsSold << "\n";
    std::cout << "Search hits (check)      : " << totalHits << ", sorted: " << sorted.size() << "\n";
    std::cout << "Lookup by ID (avg us)    : " << avgLookupUs << "\n";
    std::cout << "Lookup by ID (p95 us)    : " << p95LookupUs << "\n";
    std::cout << "Search by name (ms)      : " << avgSearchMs << "\n";
    std::cout << "Sort 10k by price (ms)   : " << sortMs << "\n";
    std::cout << "Confirm 1,000 SO (ms)    : " << confirmMs << " (" << ordersPerSec << " orders/sec)\n";
    std::cout << "Monthly report (ms)      : " << reportMs << "\n";
    std::cout << "Full CSV save (ms)       : " << fullCsvSaveMs << "\n";
    std::cout << "Full CSV load (ms)       : " << fullCsvLoadMs << "\n";

    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
    return 0;
}
