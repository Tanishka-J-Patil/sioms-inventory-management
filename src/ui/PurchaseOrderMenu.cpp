#include "sioms/ui/PurchaseOrderMenu.h"

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"

namespace sioms {

PurchaseOrderMenu::PurchaseOrderMenu(ConsoleIO& io,
                                     PurchaseOrderService& poService,
                                     ProductService& prodService)
    : io_(io), poService_(poService), prodService_(prodService) {}

void PurchaseOrderMenu::run() {
    while (true) {
        io_.printBanner("PURCHASE ORDERS");
        io_.printMenuOptions({
            "Create Purchase Order",
            "Place Draft Purchase Order",
            "Receive Stock (Partial/Full)",
            "Cancel Purchase Order",
            "List Purchase Orders",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 6);
        if (!choice.has_value() || *choice == 6) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleCreateAndPlace(); break;
                case 2: {
                    auto id = io_.readLine("PO ID to place: ");
                    if (id) {
                        poService_.placeOrder(*id);
                        io_.printSuccess("PO placed: " + *id);
                    }
                    break;
                }
                case 3: handleReceive(); break;
                case 4: handleCancel(); break;
                case 5: handleList(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void PurchaseOrderMenu::handleCreateAndPlace() {
    auto poId = io_.readLine("PO ID (e.g. PO-1001): ");
    auto supId = io_.readLine("Supplier ID: ");
    auto count = io_.readInt("Number of line items: ", 1, 50);
    if (!poId || !supId || !count) return;

    std::vector<OrderItem> items;
    for (int i = 0; i < *count; ++i) {
        auto pid = io_.readLine("  Product ID #" + std::to_string(i + 1) + ": ");
        auto qty = io_.readInt("  Quantity: ", 1, 100000);
        auto cost = io_.readPaise("  Unit Cost (Rs.): ");
        if (!pid || !qty || !cost) return;
        items.emplace_back(*pid, *qty, *cost);
    }
    poService_.createOrder(*poId, *supId, items, Date::today());
    auto placeNow = io_.confirm("Place order immediately?");
    if (placeNow.has_value() && *placeNow) {
        poService_.placeOrder(*poId);
        io_.printSuccess("PO created & placed: " + *poId);
    } else {
        io_.printSuccess("PO saved as Draft: " + *poId);
    }
}

void PurchaseOrderMenu::handleReceive() {
    auto poId = io_.readLine("PO ID to receive: ");
    if (!poId) return;
    auto opt = poService_.findById(*poId);
    if (!opt) {
        io_.printError("Purchase Order not found: " + *poId);
        return;
    }
    std::map<std::string, int> recv;
    std::map<std::string, Date> expiries;
    for (const auto& item : opt->items()) {
        const int pending = opt->pendingForProduct(item.productId());
        if (pending <= 0) continue;
        io_.println("Item " + item.productId() + " pending: " + std::to_string(pending));
        auto qty = io_.readInt("Receive qty now (0 to skip): ", 0, pending);
        if (!qty) return;
        if (*qty > 0) {
            recv[item.productId()] = *qty;
            auto prod = prodService_.findById(item.productId());
            if (prod && (*prod)->getType() == "Perishable") {
                auto exp = io_.readDate("Expiry Date (YYYY-MM-DD): ");
                if (!exp) return;
                expiries.emplace(item.productId(), *exp);
            }
        }
    }
    const auto updated = poService_.receiveStock(*poId, recv, Date::today(), expiries);
    io_.printSuccess("PO status: " + PurchaseOrder::statusToString(updated.status()));
}

void PurchaseOrderMenu::handleCancel() {
    auto poId = io_.readLine("PO ID to cancel: ");
    if (!poId) return;
    poService_.cancelOrder(*poId);
    io_.printSuccess("PO cancelled: " + *poId);
}

void PurchaseOrderMenu::handleList() {
    const auto all = poService_.listAll();
    if (all.empty()) {
        io_.println("No purchase orders.");
        return;
    }
    for (const auto& po : all) {
        io_.println(po.orderId() + " | Sup: " + po.supplierId() + " | " +
                    po.createdDate().toString() + " | " +
                    PurchaseOrder::statusToString(po.status()) + " | " +
                    Money::format(po.totalAmountPaise()));
    }
}

}  // namespace sioms
