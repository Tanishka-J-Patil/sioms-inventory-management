#ifndef SIOMS_SERVICE_BILLING_SERVICE_H
#define SIOMS_SERVICE_BILLING_SERVICE_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/Invoice.h"
#include "sioms/domain/Payment.h"
#include "sioms/domain/PaymentMethod.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Handles idempotent invoice generation (R10), GST/discount calculation, and payments (R14).
 */
class BillingService {
public:
    /** @brief Constructs BillingService with invoice, payment, order, customer, and product repos. */
    BillingService(std::shared_ptr<IInvoiceRepository> invoiceRepo,
                   std::shared_ptr<IPaymentRepository> paymentRepo,
                   std::shared_ptr<ISalesOrderRepository> salesOrderRepo,
                   std::shared_ptr<ICustomerRepository> customerRepo,
                   std::shared_ptr<IProductRepository> productRepo);

    /** @brief Attaches optional permission checker and audit service. */
    void attachGovernance(std::shared_ptr<IPermissionChecker> checker, AuditService* audit);

    /**
     * @brief Generates an Invoice for a Confirmed/Completed SalesOrder, or returns existing one (R10).
     * @throws InvalidOrderStateException if SalesOrder is Draft or Cancelled.
     */
    Invoice generateInvoice(const std::string& salesOrderId, const Date& issueDate);

    /**
     * @brief Records a full or partial payment via IPaymentMethod, rejecting overpayment (R14).
     * @return Updated Invoice.
     */
    Invoice recordPayment(const std::string& invoiceId,
                          std::int64_t amountPaise,
                          const IPaymentMethod& method,
                          const Date& paymentDate);

    /** @brief Finds an Invoice by ID. */
    std::optional<Invoice> findById(const std::string& invoiceId) const;
    /** @brief Finds an Invoice by SalesOrder ID. */
    std::optional<Invoice> findBySalesOrderId(const std::string& salesOrderId) const;
    /** @brief Lists all invoices. */
    std::vector<Invoice> listAllInvoices() const;
    /** @brief Returns all payments recorded for an invoice. */
    std::vector<Payment> getPaymentsForInvoice(const std::string& invoiceId) const;

    /** @brief Renders a 48-column formatted console invoice string. */
    std::string formatConsoleInvoice(const std::string& invoiceId) const;

private:
    std::shared_ptr<IInvoiceRepository> invoiceRepo_;
    std::shared_ptr<IPaymentRepository> paymentRepo_;
    std::shared_ptr<ISalesOrderRepository> salesOrderRepo_;
    std::shared_ptr<ICustomerRepository> customerRepo_;
    std::shared_ptr<IProductRepository> productRepo_;
    std::shared_ptr<IPermissionChecker> checker_;
    AuditService* audit_ = nullptr;

    std::string nextInvoiceId(const Date& date) const;
    std::string nextPaymentId() const;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_BILLING_SERVICE_H
