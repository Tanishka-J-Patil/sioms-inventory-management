#include "sioms/ui/AlertMenu.h"

#include "sioms/domain/Date.h"

namespace sioms {

AlertMenu::AlertMenu(ConsoleIO& io, AlertService& alertService, AlertConfig config)
    : io_(io), alertService_(alertService), config_(config) {}

void AlertMenu::run() {
    io_.printBanner("SMART STOCK ALERTS");
    const auto alerts = alertService_.evaluateAlerts(Date::today(), config_);
    if (alerts.empty()) {
        io_.printSuccess("All stock levels and expiry windows are healthy.");
        return;
    }
    for (const auto& a : alerts) {
        std::string line = "[" + AlertService::alertTypeToString(a.type) + "] " + a.productId +
                           " (" + a.productName + "): " + a.details;
        if (a.suggestedReplenishment > 0) {
            line += " | Suggest Order: +" + std::to_string(a.suggestedReplenishment);
        }
        io_.println(line);
    }
}

}  // namespace sioms
