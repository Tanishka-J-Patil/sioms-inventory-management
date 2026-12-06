#ifndef SIOMS_UI_SALES_ORDER_MENU_H
#define SIOMS_UI_SALES_ORDER_MENU_H

#include <string>

#include "sioms/service/ProductService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Sales Orders (create, confirm, cancel, history).
 */
class SalesOrderMenu {
public:
    /** @brief Constructs SalesOrderMenu with default GST/discount rates in basis points. */
    SalesOrderMenu(ConsoleIO& io,
                   SalesOrderService& soService,
                   ProductService& prodService,
                   int defaultGstBps = 1800,
                   int defaultDiscountBps = 0);

    /** @brief Runs interactive sales order menu for the logged-in user. */
    void run(const std::string& currentUsername, bool canViewAll);

private:
    ConsoleIO& io_;
    SalesOrderService& soService_;
    ProductService& prodService_;
    int defaultGstBps_;
    int defaultDiscountBps_;

    void handleCreate(const std::string& username);
    void handleConfirm();
    void handleCancel();
    void handleList(const std::string& username, bool canViewAll);
};

}  // namespace sioms

#endif  // SIOMS_UI_SALES_ORDER_MENU_H
