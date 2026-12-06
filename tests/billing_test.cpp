#include <gtest/gtest.h>

#include <filesystem>
#include <memory>

#include "sioms/domain/PaymentMethod.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvInvoiceRepository.h"
#include "sioms/repository/CsvPaymentRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/service/BillingService.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/SalesOrderService.h"

namespace sioms {
namespace {

class BillingFixture {
public:
    explicit BillingFixture(const std::string& name)
        : dir(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir);
        prodRepo = std::make_shared<CsvProductRepository>(file("products.csv"));
        batchRepo = std::make_shared<CsvBatchRepository>(file("batches.csv"));
        movRepo = std::make_shared<CsvStockMovementRepository>(file("movements.csv"));
        custRepo = std::make_shared<CsvCustomerRepository>(file("customers.csv"));
        soRepo = std::make_shared<CsvSalesOrderRepository>(file("so.csv"), file("so_items.csv"));
        invRepo = std::make_shared<CsvInvoiceRepository>(file("invoices.csv"));
        payRepo = std::make_shared<CsvPaymentRepository>(file("payments.csv"));

        prodSvc = std::make_unique<ProductService>(prodRepo);
        custSvc = std::make_unique<CustomerService>(custRepo);
        invSvc = std::make_unique<InventoryService>(prodRepo, batchRepo, movRepo);
        soSvc = std::make_unique<SalesOrderService>(soRepo, custRepo, prodRepo, *invSvc);
        billSvc = std::make_unique<BillingService>(invRepo, payRepo, soRepo, custRepo, prodRepo);

        custSvc->addCustomer(Customer("C1", "Asha Traders", "9876543210", "a@t.com", "Pune"));
        prodSvc->addProduct(std::make_shared<GeneralProduct>("P1", "Paper Ream", "Office", 15000, 20050, 20, 5));
    }
    ~BillingFixture() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
    std::string file(const std::string& f) const { return (dir / f).string(); }

    std::filesystem::path dir;
    std::shared_ptr<CsvProductRepository> prodRepo;
    std::shared_ptr<CsvBatchRepository> batchRepo;
    std::shared_ptr<CsvStockMovementRepository> movRepo;
    std::shared_ptr<CsvCustomerRepository> custRepo;
    std::shared_ptr<CsvSalesOrderRepository> soRepo;
    std::shared_ptr<CsvInvoiceRepository> invRepo;
    std::shared_ptr<CsvPaymentRepository> payRepo;

    std::unique_ptr<ProductService> prodSvc;
    std::unique_ptr<CustomerService> custSvc;
    std::unique_ptr<InventoryService> invSvc;
    std::unique_ptr<SalesOrderService> soSvc;
    std::unique_ptr<BillingService> billSvc;
};

TEST(BillingTest, RuleR10GenerateInvoiceTwiceIsIdempotentAndRoundingAccurate) {
    BillingFixture fx("sioms_r10_test");
    const Date d(2026, 12, 6);
    // Qty 3 * 20050 = 60150; discount 1000 bps (10%) = 6015; net = 54135;
    // GST 1800 bps (18%): (54135 * 1800 + 5000) / 10000 = 97443000 / 10000 = 9744.3 -> 9744
    // Total = 54135 + 9744 = 63879
    fx.soSvc->createOrder("SO-1", "C1", "admin",
                          {OrderItem("P1", 3, 20050, 1000, 1800)}, d);
    EXPECT_THROW(fx.billSvc->generateInvoice("SO-1", d), InvalidOrderStateException);

    fx.soSvc->confirmOrder("SO-1", d);
    const Invoice inv1 = fx.billSvc->generateInvoice("SO-1", d);
    const Invoice inv2 = fx.billSvc->generateInvoice("SO-1", d.addDays(1));

    EXPECT_EQ(inv1.invoiceId(), "INV-20261206-0001");
    EXPECT_EQ(inv2.invoiceId(), inv1.invoiceId());
    EXPECT_EQ(fx.invRepo->count(), 1u);
    EXPECT_EQ(inv1.subtotalPaise(), 60150);
    EXPECT_EQ(inv1.discountPaise(), 6015);
    EXPECT_EQ(inv1.gstPaise(), 9744);
    EXPECT_EQ(inv1.totalPaise(), 63879);

    const std::string printed = fx.billSvc->formatConsoleInvoice(inv1.invoiceId());
    EXPECT_NE(printed.find("INV-20261206-0001"), std::string::npos);
    EXPECT_NE(printed.find("Rs. 638.79"), std::string::npos);
}

TEST(BillingTest, RuleR14PartialPaymentsAllowedAndOverpaymentRejected) {
    BillingFixture fx("sioms_r14_test");
    const Date d(2026, 12, 6);
    fx.soSvc->createOrder("SO-2", "C1", "admin",
                          {OrderItem("P1", 1, 10000, 0, 1800)}, d);  // Total = 11800
    fx.soSvc->confirmOrder("SO-2", d);
    const Invoice inv = fx.billSvc->generateInvoice("SO-2", d);
    EXPECT_EQ(inv.totalPaise(), 11800);

    // Partial payment via UPI
    const UpiPayment badUpi("invalid_no_at");
    EXPECT_THROW(fx.billSvc->recordPayment(inv.invoiceId(), 5000, badUpi, d),
                 InvalidQuantityException);

    const UpiPayment upi("customer@okaxis", "TXN123");
    auto afterPartial = fx.billSvc->recordPayment(inv.invoiceId(), 5000, upi, d);
    EXPECT_EQ(afterPartial.status(), PaymentStatus::Partial);
    EXPECT_EQ(afterPartial.balancePaise(), 6800);

    // Overpayment rejected (6801 > 6800)
    const CashPayment cash;
    EXPECT_THROW(fx.billSvc->recordPayment(inv.invoiceId(), 6801, cash, d),
                 InvalidQuantityException);
    EXPECT_EQ(fx.billSvc->findById(inv.invoiceId())->paidPaise(), 5000);

    // Final exact payment via Card completes invoice & sales order
    const CardPayment card("4242", "AUTH99");
    auto afterFull = fx.billSvc->recordPayment(inv.invoiceId(), 6800, card, d);
    EXPECT_EQ(afterFull.status(), PaymentStatus::Paid);
    EXPECT_EQ(afterFull.balancePaise(), 0);
    EXPECT_EQ(fx.soSvc->findById("SO-2")->status(), SalesOrderStatus::Completed);
    EXPECT_EQ(fx.billSvc->getPaymentsForInvoice(inv.invoiceId()).size(), 2u);
}

}  // namespace
}  // namespace sioms
