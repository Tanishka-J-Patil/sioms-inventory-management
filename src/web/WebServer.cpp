#include "sioms/web/WebServer.h"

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

#include <utility>

namespace sioms {
namespace web {

namespace {

void writeResponse(httplib::Response& res, const ApiResponse& apiRes) {
    res.status = apiRes.status;
    res.set_content(apiRes.body, apiRes.contentType);
}

std::string authHeaderOf(const httplib::Request& req) {
    return req.get_header_value("Authorization");
}

}  // namespace

struct WebServer::Impl {
    httplib::Server server;
};

WebServer::WebServer(std::shared_ptr<ApiController> controller, std::string staticRoot)
    : controller_(std::move(controller)),
      staticRoot_(std::move(staticRoot)),
      impl_(std::make_unique<Impl>()) {
    registerRoutes();
}

WebServer::~WebServer() {
    stop();
}

void WebServer::registerRoutes() {
    auto& svr = impl_->server;

    svr.Get("/api/health", [this](const httplib::Request&, httplib::Response& res) {
        writeResponse(res, controller_->health());
    });
    svr.Post("/api/login", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->login(req.body));
    });
    svr.Post("/api/logout", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->logout(authHeaderOf(req)));
    });
    svr.Get("/api/me", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->me(authHeaderOf(req)));
    });
    svr.Post("/api/change-password", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->changePassword(authHeaderOf(req), req.body));
    });

    // Products
    svr.Get("/api/products", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listProducts(
            authHeaderOf(req), req.get_param_value("q"), req.get_param_value("category"),
            req.get_param_value("active"), req.get_param_value("sort"), req.get_param_value("dir")));
    });
    svr.Get(R"(/api/products/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->getProduct(authHeaderOf(req), req.matches[1]));
    });
    svr.Post("/api/products", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createProduct(authHeaderOf(req), req.body));
    });
    svr.Put(R"(/api/products/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->updateProduct(authHeaderOf(req), req.matches[1], req.body));
    });
    svr.Delete(R"(/api/products/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->deactivateProduct(authHeaderOf(req), req.matches[1]));
    });

    // Suppliers
    svr.Get("/api/suppliers", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listSuppliers(authHeaderOf(req), req.get_param_value("q")));
    });
    svr.Post("/api/suppliers", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createSupplier(authHeaderOf(req), req.body));
    });
    svr.Put(R"(/api/suppliers/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->updateSupplier(authHeaderOf(req), req.matches[1], req.body));
    });

    // Customers
    svr.Get("/api/customers", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listCustomers(authHeaderOf(req), req.get_param_value("q")));
    });
    svr.Post("/api/customers", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createCustomer(authHeaderOf(req), req.body));
    });
    svr.Put(R"(/api/customers/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->updateCustomer(authHeaderOf(req), req.matches[1], req.body));
    });

    // Inventory & Alerts
    svr.Get("/api/inventory", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->getInventory(authHeaderOf(req)));
    });
    svr.Get("/api/inventory/movements", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listMovements(authHeaderOf(req), req.get_param_value("productId")));
    });
    svr.Post("/api/inventory/damaged", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->recordDamaged(authHeaderOf(req), req.body));
    });
    svr.Post("/api/inventory/returned", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->recordReturned(authHeaderOf(req), req.body));
    });
    svr.Get("/api/alerts", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listAlerts(authHeaderOf(req), req.get_param_value("date")));
    });

    // Purchase Orders
    svr.Get("/api/purchase-orders", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listPurchaseOrders(authHeaderOf(req)));
    });
    svr.Get(R"(/api/purchase-orders/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->getPurchaseOrder(authHeaderOf(req), req.matches[1]));
    });
    svr.Post("/api/purchase-orders", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createPurchaseOrder(authHeaderOf(req), req.body));
    });
    svr.Post(R"(/api/purchase-orders/([^/]+)/place)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->placePurchaseOrder(authHeaderOf(req), req.matches[1]));
    });
    svr.Post(R"(/api/purchase-orders/([^/]+)/receive)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->receivePurchaseOrder(authHeaderOf(req), req.matches[1], req.body));
    });
    svr.Post(R"(/api/purchase-orders/([^/]+)/cancel)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->cancelPurchaseOrder(authHeaderOf(req), req.matches[1]));
    });

    // Sales Orders
    svr.Get("/api/sales-orders", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listSalesOrders(authHeaderOf(req)));
    });
    svr.Get(R"(/api/sales-orders/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->getSalesOrder(authHeaderOf(req), req.matches[1]));
    });
    svr.Post("/api/sales-orders", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createSalesOrder(authHeaderOf(req), req.body));
    });
    svr.Post(R"(/api/sales-orders/([^/]+)/confirm)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->confirmSalesOrder(authHeaderOf(req), req.matches[1], req.body));
    });
    svr.Post(R"(/api/sales-orders/([^/]+)/cancel)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->cancelSalesOrder(authHeaderOf(req), req.matches[1], req.body));
    });

    // Invoices & Payments
    svr.Get("/api/invoices", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listInvoices(authHeaderOf(req)));
    });
    svr.Get(R"(/api/invoices/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->getInvoice(authHeaderOf(req), req.matches[1]));
    });
    svr.Post("/api/invoices", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->generateInvoice(authHeaderOf(req), req.body));
    });
    svr.Post(R"(/api/invoices/([^/]+)/payments)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->recordPayment(authHeaderOf(req), req.matches[1], req.body));
    });

    // Reports
    svr.Get("/api/reports/dashboard", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->dashboardReport(authHeaderOf(req), req.get_param_value("date")));
    });
    svr.Get("/api/reports/daily", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->dailySalesReport(authHeaderOf(req), req.get_param_value("date")));
    });
    svr.Get("/api/reports/monthly", [this](const httplib::Request& req, httplib::Response& res) {
        int y = 0, m = 0;
        try {
            if (req.has_param("year") && !req.get_param_value("year").empty())
                y = std::stoi(req.get_param_value("year"));
            if (req.has_param("month") && !req.get_param_value("month").empty())
                m = std::stoi(req.get_param_value("month"));
        } catch (...) {
            writeResponse(res, {400, R"({"error":"Invalid year or month","code":"VALIDATION_ERROR"})"});
            return;
        }
        writeResponse(res, controller_->monthlySalesReport(authHeaderOf(req), y, m));
    });
    svr.Get("/api/reports/purchases", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->purchaseReport(
            authHeaderOf(req), req.get_param_value("from"), req.get_param_value("to")));
    });
    svr.Get("/api/reports/inventory-valuation", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->inventoryValuationReport(authHeaderOf(req)));
    });
    svr.Get("/api/reports/products", [this](const httplib::Request& req, httplib::Response& res) {
        std::size_t topN = 5;
        try {
            if (req.has_param("top") && !req.get_param_value("top").empty())
                topN = static_cast<std::size_t>(std::stoul(req.get_param_value("top")));
        } catch (...) {
            topN = 5;
        }
        writeResponse(res, controller_->productPerformanceReport(authHeaderOf(req), topN));
    });

    // Users & Audit
    svr.Get("/api/users", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listUsers(authHeaderOf(req)));
    });
    svr.Post("/api/users", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->createUser(authHeaderOf(req), req.body));
    });
    svr.Post(R"(/api/users/([^/]+)/reset-password)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->resetUserPassword(authHeaderOf(req), req.matches[1], req.body));
    });
    svr.Post(R"(/api/users/([^/]+)/status)", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->setUserActive(authHeaderOf(req), req.matches[1], req.body));
    });
    svr.Get("/api/audit", [this](const httplib::Request& req, httplib::Response& res) {
        writeResponse(res, controller_->listAuditLog(authHeaderOf(req)));
    });

    if (!staticRoot_.empty()) {
        svr.set_mount_point("/", staticRoot_);
    }
}

bool WebServer::listen(const std::string& host, int port) {
    return impl_->server.listen(host, port);
}

int WebServer::bindToPort(const std::string& host, int port) {
    if (port == 0) {
        return impl_->server.bind_to_any_port(host);
    }
    return impl_->server.bind_to_port(host, port) ? port : -1;
}

bool WebServer::listenAfterBind() {
    return impl_->server.listen_after_bind();
}

void WebServer::stop() {
    impl_->server.stop();
}

}  // namespace web
}  // namespace sioms
