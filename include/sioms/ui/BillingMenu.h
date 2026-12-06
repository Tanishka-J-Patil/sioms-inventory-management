#ifndef SIOMS_UI_BILLING_MENU_H
#define SIOMS_UI_BILLING_MENU_H

#include "sioms/service/BillingService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Invoice generation, viewing, and payments.
 */
class BillingMenu {
public:
    /** @brief Constructs BillingMenu. */
    BillingMenu(ConsoleIO& io, BillingService& billingService);

    /** @brief Runs interactive billing submenu loop. */
    void run();

private:
    ConsoleIO& io_;
    BillingService& billingService_;

    void handleGenerateInvoice();
    void handleViewInvoice();
    void handleRecordPayment();
    void handleListInvoices();
};

}  // namespace sioms

#endif  // SIOMS_UI_BILLING_MENU_H
