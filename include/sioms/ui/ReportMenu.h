#ifndef SIOMS_UI_REPORT_MENU_H
#define SIOMS_UI_REPORT_MENU_H

#include <string>

#include "sioms/service/ReportService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for sales, purchase, valuation, and COGS profit reports.
 */
class ReportMenu {
public:
    /** @brief Constructs ReportMenu. */
    ReportMenu(ConsoleIO& io, ReportService& reportService);

    /** @brief Runs reports submenu scoped to the active role/username. */
    void run(const std::string& currentUsername, bool isAdmin);

private:
    ConsoleIO& io_;
    ReportService& reportService_;

    void printSalesSummary(const std::string& title, const SalesSummaryReport& r) const;
    void handleDailySales(const std::string& filterUser);
    void handleMonthlySales(const std::string& filterUser);
    void handlePurchases();
    void handleInventoryValuation();
    void handleLowStock();
    void handleProductVelocity();
};

}  // namespace sioms

#endif  // SIOMS_UI_REPORT_MENU_H
