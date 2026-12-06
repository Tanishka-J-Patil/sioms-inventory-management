#ifndef SIOMS_UI_SUPPLIER_MENU_H
#define SIOMS_UI_SUPPLIER_MENU_H

#include "sioms/service/SupplierService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Supplier Management.
 */
class SupplierMenu {
public:
    /** @brief Constructs SupplierMenu with ConsoleIO and SupplierService. */
    SupplierMenu(ConsoleIO& io, SupplierService& service);

    /** @brief Runs the interactive supplier menu loop until Back or EOF. */
    void run();

private:
    ConsoleIO& io_;
    SupplierService& service_;

    void handleAdd();
    void handleSearch();
    void handleList();
};

}  // namespace sioms

#endif  // SIOMS_UI_SUPPLIER_MENU_H
