#ifndef SIOMS_UI_PRODUCT_MENU_H
#define SIOMS_UI_PRODUCT_MENU_H

#include "sioms/service/ProductService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Product Management.
 */
class ProductMenu {
public:
    /** @brief Constructs ProductMenu with ConsoleIO and ProductService. */
    ProductMenu(ConsoleIO& io, ProductService& service);

    /** @brief Runs the interactive product management menu loop until Back or EOF. */
    void run();

private:
    ConsoleIO& io_;
    ProductService& service_;

    void handleAdd();
    void handleUpdate();
    void handleDeactivate();
    void handleSearch();
    void handleList(int mode);
};

}  // namespace sioms

#endif  // SIOMS_UI_PRODUCT_MENU_H
