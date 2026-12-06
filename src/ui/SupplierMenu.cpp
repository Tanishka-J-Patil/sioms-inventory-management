#include "sioms/ui/SupplierMenu.h"

namespace sioms {

SupplierMenu::SupplierMenu(ConsoleIO& io, SupplierService& service)
    : io_(io), service_(service) {}

void SupplierMenu::run() {
    while (true) {
        io_.printBanner("SUPPLIER MANAGEMENT");
        io_.printMenuOptions({
            "Add Supplier",
            "Search Supplier",
            "List All Suppliers",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 4);
        if (!choice.has_value() || *choice == 4) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleAdd(); break;
                case 2: handleSearch(); break;
                case 3: handleList(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void SupplierMenu::handleAdd() {
    auto id = io_.readLine("Supplier ID (e.g. S1001): ");
    auto company = io_.readLine("Company Name: ");
    auto contact = io_.readLine("Contact Person: ");
    auto phone = io_.readLine("Phone: ");
    auto email = io_.readLine("Email: ");
    auto address = io_.readLine("Address: ");
    if (!id || !company || !contact || !phone || !email || !address) {
        return;
    }
    service_.addSupplier(Supplier(*id, *company, *contact, *phone, *email, *address));
    io_.printSuccess("Supplier added: " + *id);
}

void SupplierMenu::handleSearch() {
    auto query = io_.readLine("Supplier ID or Name keyword: ");
    if (!query) return;
    if (auto exact = service_.findById(*query)) {
        io_.println(exact->id() + " | " + exact->company() + " | " + exact->contactPerson() +
                    " | " + exact->phone());
        return;
    }
    const auto matches = service_.searchByName(*query);
    if (matches.empty()) {
        io_.println("No suppliers found.");
        return;
    }
    for (const auto& s : matches) {
        io_.println(s.id() + " | " + s.company() + " | " + s.contactPerson() + " | " + s.phone());
    }
}

void SupplierMenu::handleList() {
    const auto all = service_.listAll();
    if (all.empty()) {
        io_.println("No suppliers registered.");
        return;
    }
    for (const auto& s : all) {
        io_.println(s.id() + " | " + s.company() + " | " + s.contactPerson() + " | " + s.phone());
    }
}

}  // namespace sioms
