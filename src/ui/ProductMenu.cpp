#include "sioms/ui/ProductMenu.h"

#include <sstream>

#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

ProductMenu::ProductMenu(ConsoleIO& io, ProductService& service) : io_(io), service_(service) {}

void ProductMenu::run() {
    while (true) {
        io_.printBanner("PRODUCT MANAGEMENT");
        io_.printMenuOptions({
            "Add Product",
            "Update Product",
            "Deactivate Product",
            "Search Product (ID / Name)",
            "List All Products",
            "Sort by Price",
            "Sort by Quantity",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 8);
        if (!choice.has_value() || *choice == 8) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleAdd(); break;
                case 2: handleUpdate(); break;
                case 3: handleDeactivate(); break;
                case 4: handleSearch(); break;
                case 5: handleList(0); break;
                case 6: handleList(1); break;
                case 7: handleList(2); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void ProductMenu::handleAdd() {
    auto id = io_.readLine("Product ID (e.g. P1001): ");
    auto name = io_.readLine("Name: ");
    auto cat = io_.readLine("Category: ");
    auto type = io_.readInt("Type (1=General, 2=Electronic, 3=Perishable): ", 1, 3);
    auto buy = io_.readPaise("Purchase Price (Rs.): ");
    auto sell = io_.readPaise("Selling Price (Rs.): ");
    auto qty = io_.readInt("Initial Quantity: ", 0, 1000000);
    auto minStock = io_.readInt("Min Stock Level: ", 0, 1000000);
    if (!id || !name || !cat || !type || !buy || !sell || !qty || !minStock) {
        return;
    }
    std::shared_ptr<Product> prod;
    if (*type == 2) {
        auto war = io_.readInt("Warranty (months): ", 0, 240);
        if (!war) return;
        prod = std::make_shared<ElectronicProduct>(*id, *name, *cat, *buy, *sell, *qty, *minStock, *war);
    } else if (*type == 3) {
        auto shelf = io_.readInt("Default Shelf Life (days): ", 1, 3650);
        if (!shelf) return;
        prod = std::make_shared<PerishableProduct>(*id, *name, *cat, *buy, *sell, *qty, *minStock, *shelf);
    } else {
        prod = std::make_shared<GeneralProduct>(*id, *name, *cat, *buy, *sell, *qty, *minStock);
    }
    service_.addProduct(prod);
    io_.printSuccess("Product registered: " + prod->id());
}

void ProductMenu::handleUpdate() {
    auto id = io_.readLine("Product ID to update: ");
    if (!id) return;
    auto opt = service_.findById(*id);
    if (!opt) {
        io_.printError("Product not found: " + *id);
        return;
    }
    auto p = *opt;
    auto name = io_.readLine("New Name [" + p->name() + "]: ");
    auto sell = io_.readPaise("New Selling Price (Rs.): ");
    auto minStock = io_.readInt("New Min Stock Level: ", 0, 1000000);
    if (!name || !sell || !minStock) return;
    p->setName(*name);
    p->setSellingPricePaise(*sell);
    p->setMinStockLevel(*minStock);
    service_.updateProduct(p);
    io_.printSuccess("Product updated: " + p->id());
}

void ProductMenu::handleDeactivate() {
    auto id = io_.readLine("Product ID to deactivate: ");
    if (!id) return;
    if (service_.deactivateProduct(*id)) {
        io_.printSuccess("Product deactivated: " + *id);
    } else {
        io_.printError("Product not found: " + *id);
    }
}

void ProductMenu::handleSearch() {
    auto query = io_.readLine("Enter Product ID or Name keyword: ");
    if (!query) return;
    if (auto exact = service_.find(ProductId(*query))) {
        std::ostringstream oss;
        oss << **exact << ((*exact)->isActive() ? " [Active]" : " [Inactive]");
        io_.println(oss.str());
        return;
    }
    const auto matches = service_.find(*query);
    if (matches.empty()) {
        io_.println("No matching products found.");
        return;
    }
    for (const auto& p : matches) {
        std::ostringstream oss;
        oss << *p << (p->isActive() ? " [Active]" : " [Inactive]");
        io_.println(oss.str());
    }
}

void ProductMenu::handleList(int mode) {
    std::vector<std::shared_ptr<Product>> list;
    if (mode == 1) {
        list = service_.listSortedByPrice(true);
    } else if (mode == 2) {
        list = service_.listSortedByQuantity(true);
    } else {
        list = service_.listAll(false);
    }
    if (list.empty()) {
        io_.println("No products registered.");
        return;
    }
    for (const auto& p : list) {
        std::ostringstream oss;
        oss << *p << (p->isActive() ? " [Active]" : " [Inactive]");
        io_.println(oss.str());
    }
}

}  // namespace sioms
