#include "sioms/ui/InventoryMenu.h"

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"

namespace sioms {

InventoryMenu::InventoryMenu(ConsoleIO& io,
                             InventoryService& invService,
                             ProductService& prodService)
    : io_(io), invService_(invService), prodService_(prodService) {}

void InventoryMenu::run() {
    while (true) {
        io_.printBanner("INVENTORY MANAGEMENT");
        io_.printMenuOptions({
            "View Stock Levels & Batches",
            "Record Damaged Stock",
            "Record Returned Stock",
            "View Stock Movement History",
            "Low-Stock & Out-of-Stock Lists",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 6);
        if (!choice.has_value() || *choice == 6) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleViewStock(); break;
                case 2: handleDamaged(); break;
                case 3: handleReturn(); break;
                case 4: handleMovements(); break;
                case 5: handleLowAndOut(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void InventoryMenu::handleViewStock() {
    const auto all = prodService_.listAll(false);
    if (all.empty()) {
        io_.println("No products in inventory.");
        return;
    }
    for (const auto& p : all) {
        io_.println(p->id() + " | " + p->name() + " | Qty: " + std::to_string(p->quantity()) +
                    " | Min: " + std::to_string(p->minStockLevel()));
        for (const auto& b : invService_.getBatchesForProduct(p->id())) {
            if (b.remainingQty() > 0) {
                const std::string exp = b.expiryDate() ? b.expiryDate()->toString() : "N/A";
                io_.println("   Batch " + b.batchId() + " | Rem: " +
                            std::to_string(b.remainingQty()) + " | Exp: " + exp + " | Cost: " +
                            Money::format(b.unitCostPaise()));
            }
        }
    }
}

void InventoryMenu::handleDamaged() {
    auto pid = io_.readLine("Product ID: ");
    auto qty = io_.readInt("Damaged Quantity: ", 1, 1000000);
    auto notes = io_.readLine("Notes: ", true);
    if (!pid || !qty || !notes) return;
    invService_.recordDamaged(*pid, *qty, Date::today(), *notes);
    io_.printSuccess("Damaged stock recorded for " + *pid);
}

void InventoryMenu::handleReturn() {
    auto pid = io_.readLine("Product ID: ");
    auto qty = io_.readInt("Returned Quantity: ", 1, 1000000);
    auto ref = io_.readLine("Reference ID (e.g. SO ID): ", true);
    auto notes = io_.readLine("Notes: ", true);
    if (!pid || !qty || !ref || !notes) return;
    invService_.recordReturn(*pid, *qty, Date::today(), *ref, *notes);
    io_.printSuccess("Returned stock recorded for " + *pid);
}

void InventoryMenu::handleMovements() {
    auto pid = io_.readLine("Product ID (leave blank for all): ", true);
    if (!pid) return;
    const auto movs = pid->empty() ? invService_.getAllMovements()
                                   : invService_.getMovementHistory(*pid);
    if (movs.empty()) {
        io_.println("No stock movements found.");
        return;
    }
    for (const auto& m : movs) {
        io_.println(m.movementId() + " | " + m.date().toString() + " | " + m.productId() +
                    " | " + (m.delta() > 0 ? "+" : "") + std::to_string(m.delta()) + " | " +
                    StockMovement::reasonToString(m.reason()) + " | Ref: " + m.referenceId());
    }
}

void InventoryMenu::handleLowAndOut() {
    io_.println("--- Out of Stock ---");
    for (const auto& p : invService_.getOutOfStockProducts()) {
        io_.println(p->id() + " | " + p->name() + " | Qty: 0");
    }
    io_.println("--- Low Stock ---");
    for (const auto& p : invService_.getLowStockProducts()) {
        io_.println(p->id() + " | " + p->name() + " | Qty: " + std::to_string(p->quantity()) +
                    " (Min: " + std::to_string(p->minStockLevel()) + ")");
    }
}

}  // namespace sioms
