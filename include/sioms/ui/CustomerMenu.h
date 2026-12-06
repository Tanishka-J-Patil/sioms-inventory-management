#ifndef SIOMS_UI_CUSTOMER_MENU_H
#define SIOMS_UI_CUSTOMER_MENU_H

#include "sioms/service/CustomerService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Customer Management.
 */
class CustomerMenu {
public:
    /** @brief Constructs CustomerMenu. */
    CustomerMenu(ConsoleIO& io, CustomerService& custService, SalesOrderService& soService);

    /** @brief Runs interactive customer submenu loop. */
    void run();

private:
    ConsoleIO& io_;
    CustomerService& custService_;
    SalesOrderService& soService_;

    void handleAdd();
    void handleSearch();
    void handleHistory();
    void handleList();
};

}  // namespace sioms

#endif  // SIOMS_UI_CUSTOMER_MENU_H
