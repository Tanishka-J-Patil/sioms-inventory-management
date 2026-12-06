#ifndef SIOMS_UI_ALERT_MENU_H
#define SIOMS_UI_ALERT_MENU_H

#include "sioms/service/AlertService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console view for rule-based smart stock alerts and replenishment suggestions.
 */
class AlertMenu {
public:
    /** @brief Constructs AlertMenu with ConsoleIO, AlertService, and config. */
    AlertMenu(ConsoleIO& io, AlertService& alertService, AlertConfig config = AlertConfig{});

    /** @brief Displays current stock alerts and replenishment suggestions. */
    void run();

    /** @brief Updates alert thresholds. */
    void setConfig(const AlertConfig& config) { config_ = config; }

private:
    ConsoleIO& io_;
    AlertService& alertService_;
    AlertConfig config_;
};

}  // namespace sioms

#endif  // SIOMS_UI_ALERT_MENU_H
