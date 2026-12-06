#ifndef SIOMS_UI_PURCHASE_ORDER_MENU_H
#define SIOMS_UI_PURCHASE_ORDER_MENU_H

#include "sioms/service/ProductService.h"
#include "sioms/service/PurchaseOrderService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Purchase Order creation, placement, and partial/full receipt.
 */
class PurchaseOrderMenu {
public:
    /** @brief Constructs PurchaseOrderMenu. */
    PurchaseOrderMenu(ConsoleIO& io, PurchaseOrderService& poService, ProductService& prodService);

    /** @brief Runs interactive purchase order menu loop. */
    void run();

private:
    ConsoleIO& io_;
    PurchaseOrderService& poService_;
    ProductService& prodService_;

    void handleCreateAndPlace();
    void handleReceive();
    void handleCancel();
    void handleList();
};

}  // namespace sioms

#endif  // SIOMS_UI_PURCHASE_ORDER_MENU_H
