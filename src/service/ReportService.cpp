#include "sioms/service/ReportService.h"

#include <algorithm>
#include <unordered_map>
#include <utility>

namespace sioms {

ReportService::ReportService(std::shared_ptr<ISalesOrderRepository> soRepo,
                             std::shared_ptr<IPurchaseOrderRepository> poRepo,
                             std::shared_ptr<IProductRepository> productRepo,
                             std::shared_ptr<IBatchRepository> batchRepo)
    : soRepo_(std::move(soRepo)),
      poRepo_(std::move(poRepo)),
      productRepo_(std::move(productRepo)),
      batchRepo_(std::move(batchRepo)) {}

void ReportService::setPermissionChecker(std::shared_ptr<IPermissionChecker> checker) {
    checker_ = std::move(checker);
}

void ReportService::checkReportAccess(const std::string& filterByUser) const {
    if (!checker_) {
        return;
    }
    if (!filterByUser.empty() && filterByUser == checker_->activeUsername()) {
        checker_->requirePermission(ServiceAction::ViewOwnReports);
    } else {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
}

SalesSummaryReport ReportService::dailySalesReport(const Date& day,
                                                   const std::string& filterByUser) const {
    checkReportAccess(filterByUser);
    return aggregateSales(filterByUser, true, day, day.year(), day.month());
}

SalesSummaryReport ReportService::monthlySalesReport(int year,
                                                     int month,
                                                     const std::string& filterByUser) const {
    checkReportAccess(filterByUser);
    return aggregateSales(filterByUser, false, Date(year, month, 1), year, month);
}

SalesSummaryReport ReportService::aggregateSales(const std::string& filterByUser,
                                                 bool matchDay,
                                                 const Date& day,
                                                 int year,
                                                 int month) const {
    SalesSummaryReport report;
    for (const auto& so : soRepo_->findAll()) {
        if (so.status() != SalesOrderStatus::Confirmed &&
            so.status() != SalesOrderStatus::Completed) {
            continue;
        }
        if (!filterByUser.empty() && so.createdByUser() != filterByUser) {
            continue;
        }
        if (matchDay) {
            if (so.createdDate() != day) continue;
        } else {
            if (so.createdDate().year() != year || so.createdDate().month() != month) continue;
        }
        ++report.orderCount;
        for (const auto& item : so.items()) {
            report.unitsSold += item.quantity();
            report.grossSalesPaise += item.grossAmountPaise();
            report.totalDiscountPaise += item.discountAmountPaise();
            report.netRevenuePaise += item.netAmountPaise();
            report.totalGstPaise += item.gstAmountPaise();
            report.totalBilledPaise += item.totalAmountPaise();
            report.cogsPaise += item.totalCogsPaise();
        }
    }
    report.grossProfitPaise = report.netRevenuePaise - report.cogsPaise;
    return report;
}

PurchaseSummaryReport ReportService::purchaseReport(const Date& from, const Date& to) const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
    PurchaseSummaryReport report;
    for (const auto& po : poRepo_->findAll()) {
        if (po.status() == PurchaseOrderStatus::Cancelled ||
            po.createdDate() < from || po.createdDate() > to) {
            continue;
        }
        ++report.orderCount;
        for (const auto& item : po.items()) {
            report.unitsOrdered += item.quantity();
            const int rec = po.receivedForProduct(item.productId());
            report.unitsReceived += rec;
            report.receivedCostPaise += static_cast<std::int64_t>(rec) * item.unitPricePaise();
        }
    }
    return report;
}

InventoryValuationReport ReportService::inventoryValuationReport() const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
    InventoryValuationReport report;
    for (const auto& p : productRepo_->findAll()) {
        if (!p->isActive()) {
            continue;
        }
        ++report.totalSkus;
        report.totalUnits += p->quantity();

        int batchedQty = 0;
        std::int64_t batchVal = 0;
        for (const auto& b : batchRepo_->findByProductId(p->id())) {
            batchedQty += b.remainingQty();
            batchVal += static_cast<std::int64_t>(b.remainingQty()) * b.unitCostPaise();
        }
        const int unbatchedQty = std::max(0, p->quantity() - batchedQty);
        report.totalCostValuePaise +=
            batchVal + static_cast<std::int64_t>(unbatchedQty) * p->purchasePricePaise();
    }
    return report;
}

std::vector<std::shared_ptr<Product>> ReportService::lowStockReport() const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
    std::vector<std::shared_ptr<Product>> out;
    for (const auto& p : productRepo_->findAll()) {
        if (p->isActive() && p->quantity() <= p->minStockLevel()) {
            out.push_back(p);
        }
    }
    return out;
}

std::vector<ProductSalesStat> ReportService::computeProductStats() const {
    std::unordered_map<std::string, ProductSalesStat> stats;
    for (const auto& p : productRepo_->findAll()) {
        if (p->isActive()) {
            stats[p->id()] = {p->id(), p->name(), 0, 0};
        }
    }
    for (const auto& so : soRepo_->findAll()) {
        if (so.status() != SalesOrderStatus::Confirmed &&
            so.status() != SalesOrderStatus::Completed) {
            continue;
        }
        for (const auto& item : so.items()) {
            auto it = stats.find(item.productId());
            if (it == stats.end()) {
                stats[item.productId()] = {item.productId(), item.productId(), 0, 0};
                it = stats.find(item.productId());
            }
            it->second.unitsSold += item.quantity();
            it->second.netRevenuePaise += item.netAmountPaise();
        }
    }
    std::vector<ProductSalesStat> result;
    result.reserve(stats.size());
    for (auto& kv : stats) {
        result.push_back(std::move(kv.second));
    }
    return result;
}

std::vector<ProductSalesStat> ReportService::bestSellingProducts(std::size_t topN) const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
    auto list = computeProductStats();
    std::sort(list.begin(), list.end(), [](const ProductSalesStat& a, const ProductSalesStat& b) {
        if (a.unitsSold != b.unitsSold) return a.unitsSold > b.unitsSold;
        return a.netRevenuePaise > b.netRevenuePaise;
    });
    if (list.size() > topN) list.resize(topN);
    return list;
}

std::vector<ProductSalesStat> ReportService::slowMovingProducts(std::size_t topN) const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewFullReports);
    }
    auto list = computeProductStats();
    std::sort(list.begin(), list.end(), [](const ProductSalesStat& a, const ProductSalesStat& b) {
        if (a.unitsSold != b.unitsSold) return a.unitsSold < b.unitsSold;
        return a.productId < b.productId;
    });
    if (list.size() > topN) list.resize(topN);
    return list;
}

}  // namespace sioms
