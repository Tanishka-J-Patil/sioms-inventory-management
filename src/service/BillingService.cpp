#include "sioms/service/BillingService.h"

#include <iomanip>
#include <sstream>
#include <utility>

#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

BillingService::BillingService(std::shared_ptr<IInvoiceRepository> invoiceRepo,
                               std::shared_ptr<IPaymentRepository> paymentRepo,
                               std::shared_ptr<ISalesOrderRepository> salesOrderRepo,
                               std::shared_ptr<ICustomerRepository> customerRepo,
                               std::shared_ptr<IProductRepository> productRepo)
    : invoiceRepo_(std::move(invoiceRepo)),
      paymentRepo_(std::move(paymentRepo)),
      salesOrderRepo_(std::move(salesOrderRepo)),
      customerRepo_(std::move(customerRepo)),
      productRepo_(std::move(productRepo)) {}

void BillingService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                      AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

std::string BillingService::nextInvoiceId(const Date& date) const {
    const std::string prefix = "INV-" + date.toCompactString() + "-";
    int maxSeq = 0;
    for (const auto& inv : invoiceRepo_->findAll()) {
        if (inv.invoiceId().rfind(prefix, 0) == 0 && inv.invoiceId().size() > prefix.size()) {
            try {
                const int seq = std::stoi(inv.invoiceId().substr(prefix.size()));
                if (seq > maxSeq) {
                    maxSeq = seq;
                }
            } catch (...) {
            }
        }
    }
    std::ostringstream oss;
    oss << prefix << std::setw(4) << std::setfill('0') << (maxSeq + 1);
    return oss.str();
}

std::string BillingService::nextPaymentId() const {
    std::ostringstream oss;
    oss << "PAY-" << std::setw(6) << std::setfill('0') << (paymentRepo_->count() + 1);
    return oss.str();
}

Invoice BillingService::generateInvoice(const std::string& salesOrderId, const Date& issueDate) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    // R10: Return existing invoice idempotently without duplicating.
    if (auto existing = invoiceRepo_->findBySalesOrderId(salesOrderId)) {
        return *existing;
    }
    auto soOpt = salesOrderRepo_->findById(salesOrderId);
    if (!soOpt.has_value()) {
        throw InvalidQuantityException("Sales order not found: " + salesOrderId);
    }
    const SalesOrder& so = *soOpt;
    if (so.status() != SalesOrderStatus::Confirmed &&
        so.status() != SalesOrderStatus::Completed) {
        throw InvalidOrderStateException(
            "Invoice requires Confirmed or Completed sales order; current status: " +
            SalesOrder::statusToString(so.status()));
    }

    std::int64_t subtotal = 0;
    std::int64_t discount = 0;
    std::int64_t gst = 0;
    std::int64_t total = 0;
    for (const auto& item : so.items()) {
        subtotal += item.grossAmountPaise();
        discount += item.discountAmountPaise();
        gst += item.gstAmountPaise();
        total += item.totalAmountPaise();
    }

    const PaymentStatus initStatus =
        (total == 0) ? PaymentStatus::Paid : PaymentStatus::Unpaid;
    Invoice inv(nextInvoiceId(issueDate), so.orderId(), so.customerId(), issueDate,
                subtotal, discount, gst, total, 0, initStatus);
    invoiceRepo_->save(inv);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "GENERATE_INVOICE",
                       inv.invoiceId(), salesOrderId);
    }
    return inv;
}

Invoice BillingService::recordPayment(const std::string& invoiceId,
                                      std::int64_t amountPaise,
                                      const IPaymentMethod& method,
                                      const Date& paymentDate) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    if (!method.validate(amountPaise)) {
        throw InvalidQuantityException("Invalid payment details or amount for " +
                                         method.methodName());
    }
    auto invOpt = invoiceRepo_->findById(invoiceId);
    if (!invOpt.has_value()) {
        throw InvalidQuantityException("Invoice not found: " + invoiceId);
    }
    Invoice inv = *invOpt;
    inv.applyPayment(amountPaise);

    Payment pay(nextPaymentId(), inv.invoiceId(), paymentDate, amountPaise,
                method.methodName(), method.referenceLabel());
    paymentRepo_->save(pay);
    invoiceRepo_->save(inv);

    if (inv.status() == PaymentStatus::Paid) {
        if (auto soOpt = salesOrderRepo_->findById(inv.salesOrderId())) {
            if (soOpt->status() == SalesOrderStatus::Confirmed) {
                SalesOrder completed = *soOpt;
                completed.markCompleted();
                salesOrderRepo_->save(completed);
            }
        }
    }
    return inv;
}

std::optional<Invoice> BillingService::findById(const std::string& invoiceId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    return invoiceRepo_->findById(invoiceId);
}

std::optional<Invoice> BillingService::findBySalesOrderId(const std::string& salesOrderId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    return invoiceRepo_->findBySalesOrderId(salesOrderId);
}

std::vector<Invoice> BillingService::listAllInvoices() const {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    return invoiceRepo_->findAll();
}

std::vector<Payment> BillingService::getPaymentsForInvoice(const std::string& invoiceId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    return paymentRepo_->findByInvoiceId(invoiceId);
}

std::string BillingService::formatConsoleInvoice(const std::string& invoiceId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ManageBilling);
    auto invOpt = invoiceRepo_->findById(invoiceId);
    if (!invOpt.has_value()) {
        throw InvalidQuantityException("Invoice not found: " + invoiceId);
    }
    const Invoice& inv = *invOpt;
    auto soOpt = salesOrderRepo_->findById(inv.salesOrderId());
    auto custOpt = customerRepo_->findById(inv.customerId());

    std::ostringstream oss;
    oss << "================================================\n";
    oss << " INVOICE: " << inv.invoiceId() << "\n";
    oss << " Date: " << inv.issueDate().toString()
        << "  Order: " << inv.salesOrderId() << "\n";
    oss << " Customer: " << (custOpt ? custOpt->name() : inv.customerId())
        << " (" << inv.customerId() << ")\n";
    oss << "------------------------------------------------\n";
    if (soOpt) {
        for (const auto& item : soOpt->items()) {
            auto prodOpt = productRepo_->findById(item.productId());
            const std::string pname = prodOpt ? (*prodOpt)->name() : item.productId();
            oss << " " << pname << " x" << item.quantity()
                << " @ " << Money::format(item.unitPricePaise()) << "\n";
            oss << "   Disc: -" << Money::format(item.discountAmountPaise())
                << " | GST(" << (item.gstBps() / 100) << "%): "
                << Money::format(item.gstAmountPaise()) << "\n";
            oss << "   Line Total: " << Money::format(item.totalAmountPaise()) << "\n";
        }
    }
    oss << "------------------------------------------------\n";
    oss << " Subtotal : " << Money::format(inv.subtotalPaise()) << "\n";
    oss << " Discount : -" << Money::format(inv.discountPaise()) << "\n";
    oss << " GST (Edu): " << Money::format(inv.gstPaise()) << "\n";
    oss << " Payable  : " << Money::format(inv.totalPaise()) << "\n";
    oss << " Paid     : " << Money::format(inv.paidPaise()) << "\n";
    oss << " Balance  : " << Money::format(inv.balancePaise())
        << " [" << Invoice::statusToString(inv.status()) << "]\n";
    oss << "================================================\n";
    oss << " * Educational GST calculation (non-statutory)\n";
    return oss.str();
}

}  // namespace sioms
