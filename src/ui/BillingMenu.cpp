#include "sioms/ui/BillingMenu.h"

#include <memory>

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"
#include "sioms/domain/PaymentMethod.h"

namespace sioms {

BillingMenu::BillingMenu(ConsoleIO& io, BillingService& billingService)
    : io_(io), billingService_(billingService) {}

void BillingMenu::run() {
    while (true) {
        io_.printBanner("BILLING & INVOICES");
        io_.printMenuOptions({
            "Generate Invoice for Sales Order",
            "Print Formatted Invoice",
            "Record Payment (Cash / UPI / Card)",
            "List All Invoices",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 5);
        if (!choice.has_value() || *choice == 5) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleGenerateInvoice(); break;
                case 2: handleViewInvoice(); break;
                case 3: handleRecordPayment(); break;
                case 4: handleListInvoices(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void BillingMenu::handleGenerateInvoice() {
    auto soId = io_.readLine("Sales Order ID: ");
    if (!soId) return;
    const auto inv = billingService_.generateInvoice(*soId, Date::today());
    io_.printSuccess("Invoice ready: " + inv.invoiceId());
    io_.println(billingService_.formatConsoleInvoice(inv.invoiceId()));
}

void BillingMenu::handleViewInvoice() {
    auto invId = io_.readLine("Invoice ID: ");
    if (!invId) return;
    io_.println(billingService_.formatConsoleInvoice(*invId));
}

void BillingMenu::handleRecordPayment() {
    auto invId = io_.readLine("Invoice ID: ");
    auto amount = io_.readPaise("Payment Amount (Rs.): ", false);
    auto methodChoice = io_.readInt("Method (1=Cash, 2=UPI, 3=Card): ", 1, 3);
    if (!invId || !amount || !methodChoice) return;

    std::unique_ptr<IPaymentMethod> method;
    if (*methodChoice == 1) {
        method = std::make_unique<CashPayment>();
    } else if (*methodChoice == 2) {
        auto upi = io_.readLine("UPI ID (e.g. shop@upi): ");
        auto ref = io_.readLine("Transaction Ref: ", true);
        if (!upi || !ref) return;
        method = std::make_unique<UpiPayment>(*upi, *ref);
    } else {
        auto last4 = io_.readLine("Card Last 4 Digits: ");
        auto auth = io_.readLine("Auth Code: ");
        if (!last4 || !auth) return;
        method = std::make_unique<CardPayment>(*last4, *auth);
    }

    const auto updated = billingService_.recordPayment(*invId, *amount, *method, Date::today());
    io_.printSuccess("Payment recorded. Status: " + Invoice::statusToString(updated.status()) +
                     " | Balance: " + Money::format(updated.balancePaise()));
}

void BillingMenu::handleListInvoices() {
    const auto all = billingService_.listAllInvoices();
    if (all.empty()) {
        io_.println("No invoices generated.");
        return;
    }
    for (const auto& inv : all) {
        io_.println(inv.invoiceId() + " | Order: " + inv.salesOrderId() + " | Total: " +
                    Money::format(inv.totalPaise()) + " | Paid: " + Money::format(inv.paidPaise()) +
                    " | " + Invoice::statusToString(inv.status()));
    }
}

}  // namespace sioms
