#include "sioms/ui/ReportMenu.h"

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"

namespace sioms {

ReportMenu::ReportMenu(ConsoleIO& io, ReportService& reportService)
    : io_(io), reportService_(reportService) {}

void ReportMenu::run(const std::string& currentUsername, bool isAdmin) {
    while (true) {
        io_.printBanner(isAdmin ? "REPORTS & ANALYTICS" : "MY SALES REPORTS");
        if (!isAdmin) {
            io_.printMenuOptions({
                "My Daily Sales Report",
                "My Monthly Sales Report",
                "Back"
            });
            auto choice = io_.readInt("Select option: ", 1, 3);
            if (!choice || *choice == 3) return;
            try {
                if (*choice == 1) handleDailySales(currentUsername);
                else handleMonthlySales(currentUsername);
            } catch (const std::exception& ex) {
                io_.printError(ex.what());
            }
            continue;
        }

        io_.printMenuOptions({
            "Daily Sales & Gross Profit",
            "Monthly Sales & Gross Profit",
            "Purchase Report (Date Range)",
            "Inventory Valuation (at Cost)",
            "Low-Stock Report",
            "Best-Selling & Slow-Moving Products",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 7);
        if (!choice || *choice == 7) return;
        try {
            switch (*choice) {
                case 1: handleDailySales(""); break;
                case 2: handleMonthlySales(""); break;
                case 3: handlePurchases(); break;
                case 4: handleInventoryValuation(); break;
                case 5: handleLowStock(); break;
                case 6: handleProductVelocity(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void ReportMenu::printSalesSummary(const std::string& title, const SalesSummaryReport& r) const {
    io_.printBanner(title);
    io_.println("  Orders        : " + std::to_string(r.orderCount));
    io_.println("  Units Sold    : " + std::to_string(r.unitsSold));
    io_.println("  Gross Sales   : " + Money::format(r.grossSalesPaise));
    io_.println("  Discounts     : -" + Money::format(r.totalDiscountPaise));
    io_.println("  Net Revenue   : " + Money::format(r.netRevenuePaise));
    io_.println("  GST Collected : " + Money::format(r.totalGstPaise));
    io_.println("  Total Billed  : " + Money::format(r.totalBilledPaise));
    io_.println("  COGS          : " + Money::format(r.cogsPaise));
    io_.println("  Gross Profit  : " + Money::format(r.grossProfitPaise));
}

void ReportMenu::handleDailySales(const std::string& filterUser) {
    auto day = io_.readDate("Report Date (YYYY-MM-DD): ");
    if (!day) return;
    printSalesSummary("DAILY SALES (" + day->toString() + ")",
                      reportService_.dailySalesReport(*day, filterUser));
}

void ReportMenu::handleMonthlySales(const std::string& filterUser) {
    auto year = io_.readInt("Year (e.g. 2026): ", 1900, 9999);
    auto month = io_.readInt("Month (1-12): ", 1, 12);
    if (!year || !month) return;
    printSalesSummary("MONTHLY SALES (" + std::to_string(*year) + "-" + std::to_string(*month) + ")",
                      reportService_.monthlySalesReport(*year, *month, filterUser));
}

void ReportMenu::handlePurchases() {
    auto from = io_.readDate("From Date (YYYY-MM-DD): ");
    auto to = io_.readDate("To Date (YYYY-MM-DD): ");
    if (!from || !to) return;
    const auto r = reportService_.purchaseReport(*from, *to);
    io_.printBanner("PURCHASE REPORT");
    io_.println("  PO Count       : " + std::to_string(r.orderCount));
    io_.println("  Units Ordered  : " + std::to_string(r.unitsOrdered));
    io_.println("  Units Received : " + std::to_string(r.unitsReceived));
    io_.println("  Received Cost  : " + Money::format(r.receivedCostPaise));
}

void ReportMenu::handleInventoryValuation() {
    const auto r = reportService_.inventoryValuationReport();
    io_.printBanner("INVENTORY VALUATION");
    io_.println("  Active SKUs     : " + std::to_string(r.totalSkus));
    io_.println("  Total Units     : " + std::to_string(r.totalUnits));
    io_.println("  Valuation (Cost): " + Money::format(r.totalCostValuePaise));
}

void ReportMenu::handleLowStock() {
    const auto list = reportService_.lowStockReport();
    if (list.empty()) {
        io_.printSuccess("No products are at or below minimum stock level.");
        return;
    }
    for (const auto& p : list) {
        io_.println(p->id() + " | " + p->name() + " | Qty: " + std::to_string(p->quantity()) +
                    " | Min: " + std::to_string(p->minStockLevel()));
    }
}

void ReportMenu::handleProductVelocity() {
    io_.println("--- Top 5 Best-Selling Products ---");
    for (const auto& s : reportService_.bestSellingProducts(5)) {
        io_.println(s.productId + " | " + s.productName + " | Sold: " +
                    std::to_string(s.unitsSold) + " | Rev: " + Money::format(s.netRevenuePaise));
    }
    io_.println("--- Top 5 Slow-Moving Products ---");
    for (const auto& s : reportService_.slowMovingProducts(5)) {
        io_.println(s.productId + " | " + s.productName + " | Sold: " +
                    std::to_string(s.unitsSold));
    }
}

}  // namespace sioms
