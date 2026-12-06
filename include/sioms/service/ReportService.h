#ifndef SIOMS_SERVICE_REPORT_SERVICE_H
#define SIOMS_SERVICE_REPORT_SERVICE_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/Product.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/** @brief Aggregated sales metrics including COGS-based gross profit (R12). */
struct SalesSummaryReport {
    int orderCount = 0;
    int unitsSold = 0;
    std::int64_t grossSalesPaise = 0;
    std::int64_t totalDiscountPaise = 0;
    std::int64_t netRevenuePaise = 0;
    std::int64_t totalGstPaise = 0;
    std::int64_t totalBilledPaise = 0;
    std::int64_t cogsPaise = 0;
    std::int64_t grossProfitPaise = 0;
};

/** @brief Aggregated purchase metrics for a date range. */
struct PurchaseSummaryReport {
    int orderCount = 0;
    int unitsOrdered = 0;
    int unitsReceived = 0;
    std::int64_t receivedCostPaise = 0;
};

/** @brief Inventory valuation summary at purchase cost. */
struct InventoryValuationReport {
    int totalSkus = 0;
    int totalUnits = 0;
    std::int64_t totalCostValuePaise = 0;
};

/** @brief Product sales velocity record for best/slow-moving rankings. */
struct ProductSalesStat {
    std::string productId;
    std::string productName;
    int unitsSold = 0;
    std::int64_t netRevenuePaise = 0;
};

/**
 * @brief Computes sales, purchase, inventory valuation, velocity, and COGS profit reports (R12).
 */
class ReportService {
public:
    /** @brief Constructs ReportService with read repositories. */
    ReportService(std::shared_ptr<ISalesOrderRepository> soRepo,
                  std::shared_ptr<IPurchaseOrderRepository> poRepo,
                  std::shared_ptr<IProductRepository> productRepo,
                  std::shared_ptr<IBatchRepository> batchRepo);

    /** @brief Attaches optional permission checker. */
    void setPermissionChecker(std::shared_ptr<IPermissionChecker> checker);

    /** @brief Generates daily sales + COGS profit report (optionally scoped to one operator). */
    SalesSummaryReport dailySalesReport(const Date& day,
                                        const std::string& filterByUser = "") const;

    /** @brief Generates monthly sales + COGS profit report (optionally scoped to one operator). */
    SalesSummaryReport monthlySalesReport(int year,
                                          int month,
                                          const std::string& filterByUser = "") const;

    /** @brief Generates purchase report over inclusive [from, to] dates. */
    PurchaseSummaryReport purchaseReport(const Date& from, const Date& to) const;

    /** @brief Computes current inventory valuation at actual batch/purchase cost. */
    InventoryValuationReport inventoryValuationReport() const;

    /** @brief Returns active products at or below minStockLevel (including out of stock). */
    std::vector<std::shared_ptr<Product>> lowStockReport() const;

    /** @brief Returns top N best-selling products by units sold. */
    std::vector<ProductSalesStat> bestSellingProducts(std::size_t topN = 5) const;

    /** @brief Returns slowest-moving active products (ascending units sold). */
    std::vector<ProductSalesStat> slowMovingProducts(std::size_t topN = 5) const;

private:
    std::shared_ptr<ISalesOrderRepository> soRepo_;
    std::shared_ptr<IPurchaseOrderRepository> poRepo_;
    std::shared_ptr<IProductRepository> productRepo_;
    std::shared_ptr<IBatchRepository> batchRepo_;
    std::shared_ptr<IPermissionChecker> checker_;

    void checkReportAccess(const std::string& filterByUser) const;
    SalesSummaryReport aggregateSales(const std::string& filterByUser,
                                      bool matchDay,
                                      const Date& day,
                                      int year,
                                      int month) const;
    std::vector<ProductSalesStat> computeProductStats() const;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_REPORT_SERVICE_H
