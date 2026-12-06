#include "sioms/ui/CustomerMenu.h"

#include "sioms/domain/Money.h"

namespace sioms {

CustomerMenu::CustomerMenu(ConsoleIO& io,
                           CustomerService& custService,
                           SalesOrderService& soService)
    : io_(io), custService_(custService), soService_(soService) {}

void CustomerMenu::run() {
    while (true) {
        io_.printBanner("CUSTOMER MANAGEMENT");
        io_.printMenuOptions({
            "Add Customer",
            "Search Customer",
            "Customer Purchase History",
            "List All Customers",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 5);
        if (!choice.has_value() || *choice == 5) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleAdd(); break;
                case 2: handleSearch(); break;
                case 3: handleHistory(); break;
                case 4: handleList(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void CustomerMenu::handleAdd() {
    auto id = io_.readLine("Customer ID (e.g. C1001): ");
    auto name = io_.readLine("Name: ");
    auto phone = io_.readLine("Phone: ");
    auto email = io_.readLine("Email: ");
    auto addr = io_.readLine("Address: ");
    if (!id || !name || !phone || !email || !addr) return;
    custService_.addCustomer(Customer(*id, *name, *phone, *email, *addr));
    io_.printSuccess("Customer added: " + *id);
}

void CustomerMenu::handleSearch() {
    auto q = io_.readLine("Customer ID or Name/Phone keyword: ");
    if (!q) return;
    if (auto exact = custService_.findById(*q)) {
        io_.println(exact->id() + " | " + exact->name() + " | " + exact->phone());
        return;
    }
    const auto matches = custService_.searchByName(*q);
    if (matches.empty()) {
        io_.println("No customers found.");
        return;
    }
    for (const auto& c : matches) {
        io_.println(c.id() + " | " + c.name() + " | " + c.phone());
    }
}

void CustomerMenu::handleHistory() {
    auto cid = io_.readLine("Customer ID: ");
    if (!cid) return;
    const auto orders = soService_.getOrdersByCustomer(*cid);
    if (orders.empty()) {
        io_.println("No orders found for customer " + *cid);
        return;
    }
    for (const auto& o : orders) {
        io_.println(o.orderId() + " | " + o.createdDate().toString() + " | " +
                    SalesOrder::statusToString(o.status()) + " | " +
                    Money::format(o.totalAmountPaise()));
    }
}

void CustomerMenu::handleList() {
    const auto all = custService_.listAll();
    if (all.empty()) {
        io_.println("No customers registered.");
        return;
    }
    for (const auto& c : all) {
        io_.println(c.id() + " | " + c.name() + " | " + c.phone() + " | " + c.email());
    }
}

}  // namespace sioms
