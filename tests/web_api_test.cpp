#include <gtest/gtest.h>

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
#include <httplib.h>
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

#include <filesystem>
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>

#include "sioms/web/ApiController.h"
#include "sioms/web/WebServer.h"

namespace sioms {
namespace web {
namespace {

using json = nlohmann::json;

class WebServerHarness {
public:
    explicit WebServerHarness(const std::string& name)
        : dir_(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(dir_);
        std::filesystem::create_directories(dir_);

        controller_ = std::make_shared<ApiController>(dir_.string());
        const std::filesystem::path webRoot =
            std::filesystem::current_path() / "web";
        const std::string staticDir = std::filesystem::exists(webRoot) ? webRoot.string() : "";
        server_ = std::make_unique<WebServer>(controller_, staticDir);
        port_ = server_->bindToPort("127.0.0.1", 0);
        if (port_ > 0) {
            thread_ = std::thread([this]() { server_->listenAfterBind(); });
        }
    }

    ~WebServerHarness() {
        if (server_) server_->stop();
        if (thread_.joinable()) thread_.join();
        std::error_code ec;
        std::filesystem::remove_all(dir_, ec);
    }

    int port() const { return port_; }
    httplib::Client client() const { return httplib::Client("127.0.0.1", port_); }

private:
    std::filesystem::path dir_;
    std::shared_ptr<ApiController> controller_;
    std::unique_ptr<WebServer> server_;
    int port_ = -1;
    std::thread thread_;
};

httplib::Headers bearer(const std::string& token) {
    return {{"Authorization", "Bearer " + token}};
}

TEST(WebApiTest, AuthForceChangeRoleChecksAndStatusCodes) {
    WebServerHarness fx("sioms_web_api_auth");
    ASSERT_GT(fx.port(), 0);
    auto cli = fx.client();

    // Public health & unauthenticated check -> 401
    auto hRes = cli.Get("/api/health");
    ASSERT_TRUE(hRes);
    EXPECT_EQ(hRes->status, 200);
    EXPECT_EQ(cli.Get("/api/products")->status, 401);

    // Wrong password -> 401
    auto badLogin = cli.Post("/api/login", R"({"username":"admin","password":"wrong"})", "application/json");
    ASSERT_TRUE(badLogin);
    EXPECT_EQ(badLogin->status, 401);

    // First-login admin must change password -> 403 until changed
    auto loginRes = cli.Post("/api/login", R"({"username":"admin","password":"admin123"})", "application/json");
    ASSERT_TRUE(loginRes);
    EXPECT_EQ(loginRes->status, 200);
    const std::string adminToken = json::parse(loginRes->body).at("token");

    EXPECT_EQ(cli.Get("/api/products", bearer(adminToken))->status, 403);
    auto chgRes = cli.Post("/api/change-password", bearer(adminToken),
                           R"({"oldPassword":"admin123","newPassword":"AdminPass#1"})",
                           "application/json");
    ASSERT_TRUE(chgRes);
    EXPECT_EQ(chgRes->status, 200);
    EXPECT_EQ(cli.Get("/api/products", bearer(adminToken))->status, 200);

    // Validation & conflict mapping: 201, 409, 400, 404
    EXPECT_EQ(cli.Get("/api/products/P_MISSING", bearer(adminToken))->status, 404);
    EXPECT_EQ(cli.Post("/api/products", bearer(adminToken),
                       R"({"id":"P1","type":"General","name":"Bad","category":"Gen","purchasePricePaise":-5,"sellingPricePaise":100})",
                       "application/json")->status,
              400);
    EXPECT_EQ(cli.Post("/api/products", bearer(adminToken),
                       R"({"id":"P1","type":"General","name":"Pen","category":"Office","purchasePricePaise":500,"sellingPricePaise":1000,"quantity":10,"minStockLevel":2})",
                       "application/json")->status,
              201);
    EXPECT_EQ(cli.Post("/api/products", bearer(adminToken),
                       R"({"id":"P1","type":"General","name":"Dup","category":"Office","purchasePricePaise":500,"sellingPricePaise":1000,"quantity":1,"minStockLevel":1})",
                       "application/json")->status,
              409);

    // Create SalesOperator and verify role restrictions (403 on admin routes)
    EXPECT_EQ(cli.Post("/api/users", bearer(adminToken),
                       R"({"username":"op1","role":"SalesOperator","password":"OpPass#1"})",
                       "application/json")->status,
              201);
    auto opLogin = cli.Post("/api/login", R"({"username":"op1","password":"OpPass#1"})", "application/json");
    ASSERT_TRUE(opLogin);
    const std::string opToken = json::parse(opLogin->body).at("token");

    EXPECT_EQ(cli.Get("/api/products", bearer(opToken))->status, 200);
    EXPECT_EQ(cli.Get("/api/reports/dashboard", bearer(opToken))->status, 200);
    EXPECT_EQ(cli.Post("/api/products", bearer(opToken),
                       R"({"id":"P2","type":"General","name":"X","category":"Y","purchasePricePaise":10,"sellingPricePaise":20})",
                       "application/json")->status,
              403);
    EXPECT_EQ(cli.Get("/api/suppliers", bearer(opToken))->status, 403);
    EXPECT_EQ(cli.Get("/api/users", bearer(opToken))->status, 403);
    EXPECT_EQ(cli.Get("/api/audit", bearer(opToken))->status, 403);
    EXPECT_EQ(cli.Get("/api/reports/inventory-valuation", bearer(opToken))->status, 403);

    // Logout invalidates token
    EXPECT_EQ(cli.Post("/api/logout", bearer(opToken), "{}", "application/json")->status, 200);
    EXPECT_EQ(cli.Get("/api/products", bearer(opToken))->status, 401);
}

TEST(WebApiTest, EndToEndPurchaseReceiveConflictIdempotentInvoiceAndCancel) {
    WebServerHarness fx("sioms_web_api_flow");
    ASSERT_GT(fx.port(), 0);
    auto cli = fx.client();

    auto loginRes = cli.Post("/api/login", R"({"username":"admin","password":"admin123"})", "application/json");
    const std::string tok = json::parse(loginRes->body).at("token");
    cli.Post("/api/change-password", bearer(tok),
             R"({"oldPassword":"admin123","newPassword":"AdminPass#1"})", "application/json");

    // Seed supplier, customer, product
    ASSERT_EQ(cli.Post("/api/suppliers", bearer(tok),
                       R"({"id":"S1","company":"Acme","contactPerson":"Ali","phone":"999","email":"a@b.c","address":"Delhi"})",
                       "application/json")->status, 201);
    ASSERT_EQ(cli.Post("/api/customers", bearer(tok),
                       R"({"id":"C1","name":"Riya","phone":"888","email":"r@b.c","address":"Pune"})",
                       "application/json")->status, 201);
    ASSERT_EQ(cli.Post("/api/products", bearer(tok),
                       R"({"id":"P1","type":"General","name":"Cable","category":"Tech","purchasePricePaise":1000,"sellingPricePaise":2000,"quantity":0,"minStockLevel":5})",
                       "application/json")->status, 201);

    // Create & place PO for 50 units
    ASSERT_EQ(cli.Post("/api/purchase-orders", bearer(tok),
                       R"({"orderId":"PO-1","supplierId":"S1","items":[{"productId":"P1","quantity":50,"unitPricePaise":1000}],"placeImmediately":true})",
                       "application/json")->status, 201);

    // Partial receive 30 -> 200 PartiallyReceived
    auto r1 = cli.Post("/api/purchase-orders/PO-1/receive", bearer(tok),
                       R"({"items":[{"productId":"P1","quantity":30}]})", "application/json");
    ASSERT_TRUE(r1);
    EXPECT_EQ(r1->status, 200);
    EXPECT_EQ(json::parse(r1->body).at("status"), "PartiallyReceived");

    // Receive remaining 20 -> 200 Received
    auto r2 = cli.Post("/api/purchase-orders/PO-1/receive", bearer(tok),
                       R"({"items":[{"productId":"P1","quantity":20}]})", "application/json");
    ASSERT_TRUE(r2);
    EXPECT_EQ(r2->status, 200);
    EXPECT_EQ(json::parse(r2->body).at("status"), "Received");

    // Double receive on Received PO -> 409 Conflict
    auto r3 = cli.Post("/api/purchase-orders/PO-1/receive", bearer(tok),
                       R"({"items":[{"productId":"P1","quantity":1}]})", "application/json");
    ASSERT_TRUE(r3);
    EXPECT_EQ(r3->status, 409);

    // Sales Order -> Confirm -> Idempotent Invoice -> Payment & Overpayment (400)
    ASSERT_EQ(cli.Post("/api/sales-orders", bearer(tok),
                       R"({"orderId":"SO-1","customerId":"C1","items":[{"productId":"P1","quantity":5,"gstBps":1800}],"confirmImmediately":true})",
                       "application/json")->status, 201);

    auto inv1 = cli.Post("/api/invoices", bearer(tok), R"({"salesOrderId":"SO-1"})", "application/json");
    auto inv2 = cli.Post("/api/invoices", bearer(tok), R"({"salesOrderId":"SO-1"})", "application/json");
    ASSERT_TRUE(inv1 && inv2);
    EXPECT_EQ(inv1->status, 200);
    EXPECT_EQ(inv2->status, 200);
    const json ij1 = json::parse(inv1->body);
    const json ij2 = json::parse(inv2->body);
    EXPECT_EQ(ij1.at("invoiceId"), ij2.at("invoiceId"));
    const std::string invId = ij1.at("invoiceId");
    const std::int64_t totalPaise = ij1.at("totalPaise");

    // Overpayment -> 400
    auto overPay = cli.Post(("/api/invoices/" + invId + "/payments").c_str(), bearer(tok),
                            json({{"amountPaise", totalPaise + 1}, {"method", "Cash"}}).dump(),
                            "application/json");
    EXPECT_EQ(overPay->status, 400);

    // Exact payment -> 200 Paid
    auto okPay = cli.Post(("/api/invoices/" + invId + "/payments").c_str(), bearer(tok),
                          json({{"amountPaise", totalPaise}, {"method", "UPI"}, {"upiId", "shop@upi"}}).dump(),
                          "application/json");
    EXPECT_EQ(okPay->status, 200);
    EXPECT_EQ(json::parse(okPay->body).at("status"), "Paid");

    // Referenced product DELETE -> soft-deactivated (R8)
    auto delRes = cli.Delete("/api/products/P1", bearer(tok));
    ASSERT_TRUE(delRes);
    EXPECT_EQ(delRes->status, 200);
    EXPECT_TRUE(json::parse(delRes->body).at("deactivated").get<bool>());
}

}  // namespace
}  // namespace web
}  // namespace sioms
