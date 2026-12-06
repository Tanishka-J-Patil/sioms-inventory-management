#ifndef SIOMS_UI_INVENTORY_MENU_H
#define SIOMS_UI_INVENTORY_MENU_H

#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Inventory Management.
 */
class InventoryMenu {
public:
    /** @brief Constructs InventoryMenu. */
    InventoryMenu(ConsoleIO& io, InventoryService& invService, ProductService& prodService);

    /** @brief Runs interactive inventory submenu loop. */
    void run();

private:
    ConsoleIO& io_;
    InventoryService& invService_;
    ProductService& prodService_;

    void handleViewStock();
    void handleDamaged();
    void handleReturn();
    void handleMovements();
    void handleLowAndOut();
};

}  // namespace sioms

#endif  // SIOMS_UI_INVENTORY_MENU_H
