#include "sioms/ui/SalesOrderMenu.h"

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"

namespace sioms {

SalesOrderMenu::SalesOrderMenu(ConsoleIO& io,
                               SalesOrderService& soService,
                               ProductService& prodService,
                               int defaultGstBps,
                               int defaultDiscountBps)
    : io_(io),
      soService_(soService),
      prodService_(prodService),
      defaultGstBps_(defaultGstBps),
      defaultDiscountBps_(defaultDiscountBps) {}

void SalesOrderMenu::run(const std::string& currentUsername, bool canViewAll) {
    while (true) {
        io_.printBanner("SALES ORDERS");
        io_.printMenuOptions({
            "Create Sales Order",
            "Confirm Sales Order (Deduct Stock)",
            "Cancel Sales Order",
            "View Sales Orders",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 5);
        if (!choice.has_value() || *choice == 5) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleCreate(currentUsername); break;
                case 2: handleConfirm(); break;
                case 3: handleCancel(); break;
                case 4: handleList(currentUsername, canViewAll); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void SalesOrderMenu::handleCreate(const std::string& username) {
    auto soId = io_.readLine("Sales Order ID (e.g. SO-1001): ");
    auto custId = io_.readLine("Customer ID: ");
    auto count = io_.readInt("Number of line items: ", 1, 50);
    if (!soId || !custId || !count) return;

    std::vector<OrderItem> items;
    for (int i = 0; i < *count; ++i) {
        auto pid = io_.readLine("  Product ID #" + std::to_string(i + 1) + ": ");
        auto qty = io_.readInt("  Quantity: ", 1, 100000);
        auto discPct = io_.readInt("  Discount % (0-50): ", 0, 50);
        if (!pid || !qty || !discPct) return;
        auto prodOpt = prodService_.findById(*pid);
        if (!prodOpt) {
            io_.printError("Product not found: " + *pid);
            return;
        }
        const int discBps = (*discPct > 0) ? (*discPct * 100) : defaultDiscountBps_;
        items.emplace_back(*pid, *qty, (*prodOpt)->sellingPricePaise(), discBps, defaultGstBps_);
    }
    soService_.createOrder(*soId, *custId, username, items, Date::today());
    auto confirmNow = io_.confirm("Confirm order now?");
    if (confirmNow.has_value() && *confirmNow) {
        soService_.confirmOrder(*soId, Date::today());
        io_.printSuccess("Sales order created & confirmed: " + *soId);
    } else {
        io_.printSuccess("Sales order saved as Draft: " + *soId);
    }
}

void SalesOrderMenu::handleConfirm() {
    auto soId = io_.readLine("Sales Order ID to confirm: ");
    if (!soId) return;
    soService_.confirmOrder(*soId, Date::today());
    io_.printSuccess("Sales order confirmed and stock deducted: " + *soId);
}

void SalesOrderMenu::handleCancel() {
    auto soId = io_.readLine("Sales Order ID to cancel: ");
    if (!soId) return;
    soService_.cancelOrder(*soId, Date::today());
    io_.printSuccess("Sales order cancelled: " + *soId);
}

void SalesOrderMenu::handleList(const std::string& username, bool canViewAll) {
    const auto list = canViewAll ? soService_.listAll() : soService_.getOrdersByUser(username);
    if (list.empty()) {
        io_.println("No sales orders found.");
        return;
    }
    for (const auto& so : list) {
        io_.println(so.orderId() + " | Cust: " + so.customerId() + " | By: " +
                    so.createdByUser() + " | " + SalesOrder::statusToString(so.status()) +
                    " | " + Money::format(so.totalAmountPaise()));
    }
}

}  // namespace sioms
