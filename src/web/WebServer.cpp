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
