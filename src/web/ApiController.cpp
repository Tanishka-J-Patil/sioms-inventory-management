#include "sioms/web/ApiController.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <nlohmann/json.hpp>

#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/CsvAuditRepository.h"
#include "sioms/repository/CsvBatchRepository.h"
#include "sioms/repository/CsvConfigRepository.h"
#include "sioms/repository/CsvCustomerRepository.h"
#include "sioms/repository/CsvInvoiceRepository.h"
#include "sioms/repository/CsvPaymentRepository.h"
#include "sioms/repository/CsvProductRepository.h"
#include "sioms/repository/CsvPurchaseOrderRepository.h"
#include "sioms/repository/CsvSalesOrderRepository.h"
#include "sioms/repository/CsvStockMovementRepository.h"
#include "sioms/repository/CsvSupplierRepository.h"
#include "sioms/repository/CsvUserRepository.h"
#include "sioms/util/Logger.h"

namespace sioms {
namespace web {

namespace {

using json = nlohmann::json;

std::string joinPath(const std::string& dir, const std::string& file) {
    return (std::filesystem::path(dir) / file).string();
}

std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

json errorJson(const std::string& message, const std::string& code = "") {
    json j = {{"error", message}};
    if (!code.empty()) {
        j["code"] = code;
    }
    return j;
}

json productToJson(const Product& p) {
    int warrantyMonths = 0;
    int shelfLifeDays = 0;
    if (const auto* ep = dynamic_cast<const ElectronicProduct*>(&p)) {
        warrantyMonths = ep->warrantyMonths();
    } else if (const auto* pp = dynamic_cast<const PerishableProduct*>(&p)) {
        shelfLifeDays = pp->defaultShelfLifeDays();
    }
    return {
        {"id", p.id()},
        {"type", p.getType()},
        {"name", p.name()},
        {"category", p.category()},
        {"purchasePricePaise", p.purchasePricePaise()},
        {"purchasePriceFormatted", Money::format(p.purchasePricePaise())},
        {"sellingPricePaise", p.sellingPricePaise()},
        {"sellingPriceFormatted", Money::format(p.sellingPricePaise())},
        {"quantity", p.quantity()},
        {"minStockLevel", p.minStockLevel()},
        {"active", p.isActive()},
        {"warrantyMonths", warrantyMonths},
        {"shelfLifeDays", shelfLifeDays},
        {"description", p.describe()}
    };
}

json supplierToJson(const Supplier& s) {
    return {
        {"id", s.id()},
        {"company", s.company()},
        {"contactPerson", s.contactPerson()},
        {"phone", s.phone()},
        {"email", s.email()},
        {"address", s.address()},
        {"suppliedProductIds", s.suppliedProductIds()}
    };
}

json customerToJson(const Customer& c) {
    return {
        {"id", c.id()},
        {"name", c.name()},
        {"phone", c.phone()},
        {"email", c.email()},
        {"address", c.address()}
    };
}

json userToJson(const User& u) {
    return {
        {"username", u.username()},
        {"role", User::roleToString(u.role())},
        {"mustChangePassword", u.mustChangePassword()},
        {"active", u.isActive()}
    };
}

std::shared_ptr<Product> buildProductFromJson(const json& j, const std::string& forcedId) {
    const std::string id = forcedId.empty() ? j.at("id").get<std::string>() : forcedId;
    const std::string type = j.value("type", std::string("General"));
    const std::string name = j.at("name").get<std::string>();
    const std::string category = j.at("category").get<std::string>();
    const std::int64_t buy = j.at("purchasePricePaise").get<std::int64_t>();
    const std::int64_t sell = j.at("sellingPricePaise").get<std::int64_t>();
    const int qty = j.value("quantity", 0);
    const int minStock = j.value("minStockLevel", 0);
    const bool active = j.value("active", true);

    if (type == "Electronic") {
        return std::make_shared<ElectronicProduct>(
            id, name, category, buy, sell, qty, minStock, j.value("warrantyMonths", 12), active);
    }
    if (type == "Perishable") {
        return std::make_shared<PerishableProduct>(
            id, name, category, buy, sell, qty, minStock, j.value("shelfLifeDays", 7), active);
    }
    if (type == "General") {
        return std::make_shared<GeneralProduct>(id, name, category, buy, sell, qty, minStock, active);
    }
    throw InvalidQuantityException("Unknown product type: " + type);
}

}  // namespace

ApiController::ApiController(std::string dataDir) : dataDir_(std::move(dataDir)) {
    Logger::setLogFile(joinPath(dataDir_, "sioms.log"));
    CsvConfigRepository cfgRepo(joinPath(dataDir_, "config.csv"));
    config_ = cfgRepo.load();

    auto prodRepo = std::make_shared<CsvProductRepository>(joinPath(dataDir_, "products.csv"));
    auto batchRepo = std::make_shared<CsvBatchRepository>(joinPath(dataDir_, "product_batches.csv"));
    auto movRepo = std::make_shared<CsvStockMovementRepository>(joinPath(dataDir_, "stock_movements.csv"));
    auto supRepo = std::make_shared<CsvSupplierRepository>(joinPath(dataDir_, "suppliers.csv"));
    auto custRepo = std::make_shared<CsvCustomerRepository>(joinPath(dataDir_, "customers.csv"));
    auto poRepo = std::make_shared<CsvPurchaseOrderRepository>(
        joinPath(dataDir_, "purchase_orders.csv"), joinPath(dataDir_, "purchase_order_items.csv"));
    auto soRepo = std::make_shared<CsvSalesOrderRepository>(
        joinPath(dataDir_, "sales_orders.csv"), joinPath(dataDir_, "sales_order_items.csv"));
    auto invRepo = std::make_shared<CsvInvoiceRepository>(joinPath(dataDir_, "invoices.csv"));
    auto payRepo = std::make_shared<CsvPaymentRepository>(joinPath(dataDir_, "payments.csv"));
    userRepo_ = std::make_shared<CsvUserRepository>(joinPath(dataDir_, "users.csv"));
    auto auditRepo = std::make_shared<CsvAuditRepository>(joinPath(dataDir_, "audit_log.csv"));

    AuthService seeder(userRepo_);
    seeder.seedDefaultAdminIfEmpty();

    permContext_ = std::make_shared<WebPermissionContext>();
    sessionManager_ = std::make_unique<WebSessionManager>(userRepo_);
    auditService_ = std::make_unique<AuditService>(auditRepo);
    auditService_->setPermissionChecker(permContext_);

    productService_ = std::make_unique<ProductService>(prodRepo);
    supplierService_ = std::make_unique<SupplierService>(supRepo);
    customerService_ = std::make_unique<CustomerService>(custRepo);
    inventoryService_ = std::make_unique<InventoryService>(prodRepo, batchRepo, movRepo);
    poService_ = std::make_unique<PurchaseOrderService>(poRepo, supRepo, prodRepo, *inventoryService_);
    soService_ = std::make_unique<SalesOrderService>(soRepo, custRepo, prodRepo, *inventoryService_);
    billingService_ = std::make_unique<BillingService>(invRepo, payRepo, soRepo, custRepo, prodRepo);
    alertService_ = std::make_unique<AlertService>(prodRepo, batchRepo);
    reportService_ = std::make_unique<ReportService>(soRepo, poRepo, prodRepo, batchRepo);

    productService_->attachGovernance(permContext_, auditService_.get());
    supplierService_->attachGovernance(permContext_, auditService_.get());
    customerService_->attachGovernance(permContext_, auditService_.get());
    inventoryService_->attachGovernance(permContext_, auditService_.get());
    poService_->attachGovernance(permContext_, auditService_.get());
    soService_->attachGovernance(permContext_, auditService_.get());
    billingService_->attachGovernance(permContext_, auditService_.get());
    alertService_->setPermissionChecker(permContext_);
    reportService_->setPermissionChecker(permContext_);
}

ApiResponse ApiController::mapException(const std::exception& ex) {
    if (dynamic_cast<const InvalidQuantityException*>(&ex) != nullptr ||
        dynamic_cast<const nlohmann::json::exception*>(&ex) != nullptr) {
        return {400, errorJson(ex.what(), "VALIDATION_ERROR").dump()};
    }
    if (dynamic_cast<const AuthenticationException*>(&ex) != nullptr) {
        return {401, errorJson(ex.what(), "UNAUTHORIZED").dump()};
    }
    if (dynamic_cast<const PermissionDeniedException*>(&ex) != nullptr) {
        return {403, errorJson(ex.what(), "FORBIDDEN").dump()};
    }
    if (dynamic_cast<const DuplicateIdException*>(&ex) != nullptr ||
        dynamic_cast<const InvalidOrderStateException*>(&ex) != nullptr ||
        dynamic_cast<const InsufficientStockException*>(&ex) != nullptr ||
        dynamic_cast<const ExpiredProductException*>(&ex) != nullptr) {
        return {409, errorJson(ex.what(), "CONFLICT").dump()};
    }
    return {500, errorJson(ex.what(), "INTERNAL_ERROR").dump()};
}

ApiResponse ApiController::executeAuth(const std::string& authHeader,
                                       bool allowForceChange,
                                       const std::function<ApiResponse(AuthService&)>& fn) {
    std::lock_guard<std::mutex> lock(mutex_);
    try {
        auto sessionAuth = sessionManager_->resolveSession(authHeader);
        const auto cur = sessionAuth->currentUser();
        if (cur.has_value() && cur->mustChangePassword() && !allowForceChange) {
            return {403, errorJson("Password change required on first login",
                                   "PASSWORD_CHANGE_REQUIRED").dump()};
        }
        ScopedAuthBinding binding(*permContext_, sessionAuth);
        return fn(*sessionAuth);
    } catch (const std::exception& ex) {
        return mapException(ex);
    }
}

ApiResponse ApiController::health() {
    std::lock_guard<std::mutex> lock(mutex_);
    json j = {{"status", "ok"}, {"service", "sioms_web"}};
    return {200, j.dump()};
}

ApiResponse ApiController::login(const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    try {
        const json j = json::parse(body);
        const std::string username = j.at("username").get<std::string>();
        const std::string password = j.at("password").get<std::string>();
        auto [token, user] = sessionManager_->createSession(username, password);
        auditService_->record(user.username(), "WEB_LOGIN", user.username(), "Success");
        json res = {{"token", token}, {"user", userToJson(user)}};
        return {200, res.dump()};
    } catch (const std::exception& ex) {
        return mapException(ex);
    }
}

ApiResponse ApiController::logout(const std::string& authHeader) {
    std::lock_guard<std::mutex> lock(mutex_);
    const bool removed = sessionManager_->removeSession(authHeader);
    if (!removed) {
        return {401, errorJson("Invalid or missing session token", "UNAUTHORIZED").dump()};
    }
    return {200, json({{"status", "logged_out"}}).dump()};
}

ApiResponse ApiController::me(const std::string& authHeader) {
    return executeAuth(authHeader, true, [&](AuthService& auth) -> ApiResponse {
        const auto u = auth.currentUser();
        json res = {
            {"user", userToJson(*u)},
            {"config", {
                {"defaultGstBps", config_.defaultGstBps},
                {"alertExpiryDays", config_.alertExpiryDays},
                {"highStockMultiplier", config_.highStockMultiplier},
                {"targetStockMultiplier", config_.targetStockMultiplier},
                {"defaultDiscountBps", config_.defaultDiscountBps}
            }}
        };
        return {200, res.dump()};
    });
}

ApiResponse ApiController::changePassword(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, true, [&](AuthService& auth) -> ApiResponse {
        const json j = json::parse(body);
        const std::string oldPass = j.at("oldPassword").get<std::string>();
        const std::string newPass = j.at("newPassword").get<std::string>();
        const std::string uname = auth.activeUsername();
        auth.changePassword(uname, oldPass, newPass);
        auditService_->record(uname, "WEB_CHANGE_PASSWORD", uname, "");
        return {200, json({{"user", userToJson(*auth.currentUser())}}).dump()};
    });
}

ApiResponse ApiController::listProducts(const std::string& authHeader,
                                        const std::string& query,
                                        const std::string& category,
                                        const std::string& activeFilter,
                                        const std::string& sortBy,
                                        const std::string& sortDir) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const bool ascending = (toLowerCopy(sortDir) != "desc");
        std::vector<std::shared_ptr<Product>> list;
        if (sortBy == "price") {
            list = productService_->listSortedByPrice(ascending);
        } else if (sortBy == "quantity") {
            list = productService_->listSortedByQuantity(ascending);
        } else {
            list = productService_->listAll(false);
        }

        const std::string qLower = toLowerCopy(query);
        const std::string catLower = toLowerCopy(category);
        json arr = json::array();
        for (const auto& p : list) {
            if (!qLower.empty() && toLowerCopy(p->name()).find(qLower) == std::string::npos &&
                toLowerCopy(p->id()).find(qLower) == std::string::npos) {
                continue;
            }
            if (!catLower.empty() && toLowerCopy(p->category()) != catLower) {
                continue;
            }
            if (activeFilter == "active" && !p->isActive()) continue;
            if (activeFilter == "inactive" && p->isActive()) continue;
            arr.push_back(productToJson(*p));
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::getProduct(const std::string& authHeader, const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto opt = productService_->findById(id);
        if (!opt.has_value()) {
            return {404, errorJson("Product not found: " + id, "NOT_FOUND").dump()};
        }
        return {200, productToJson(**opt).dump()};
    });
}

ApiResponse ApiController::createProduct(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        auto prod = buildProductFromJson(j, "");
        productService_->addProduct(prod);
        return {201, productToJson(*prod).dump()};
    });
}

ApiResponse ApiController::updateProduct(const std::string& authHeader,
                                         const std::string& id,
                                         const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto existing = productService_->findById(id);
        if (!existing.has_value()) {
            return {404, errorJson("Product not found: " + id, "NOT_FOUND").dump()};
        }
        json merged = productToJson(**existing);
        const json patch = json::parse(body);
        for (auto it = patch.begin(); it != patch.end(); ++it) {
            merged[it.key()] = it.value();
        }
        auto updated = buildProductFromJson(merged, id);
        productService_->updateProduct(updated);
        return {200, productToJson(*updated).dump()};
    });
}

ApiResponse ApiController::deactivateProduct(const std::string& authHeader,
                                             const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!productService_->findById(id).has_value()) {
            return {404, errorJson("Product not found: " + id, "NOT_FOUND").dump()};
        }
        const bool hasHistory =
            inventoryService_->hasTransactionHistory(id) || soService_->referencesProduct(id);
        productService_->removeOrDeactivate(id, hasHistory);
        return {200, json({{"id", id}, {"deactivated", hasHistory}, {"deleted", !hasHistory}}).dump()};
    });
}

ApiResponse ApiController::listSuppliers(const std::string& authHeader, const std::string& query) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto list = query.empty() ? supplierService_->listAll()
                                        : supplierService_->searchByName(query);
        json arr = json::array();
        for (const auto& s : list) arr.push_back(supplierToJson(s));
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::createSupplier(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        Supplier s(j.at("id").get<std::string>(), j.at("company").get<std::string>(),
                   j.value("contactPerson", ""), j.value("phone", ""), j.value("email", ""),
                   j.value("address", ""), j.value("suppliedProductIds", std::vector<std::string>{}));
        supplierService_->addSupplier(s);
        return {201, supplierToJson(s).dump()};
    });
}

ApiResponse ApiController::updateSupplier(const std::string& authHeader,
                                          const std::string& id,
                                          const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto existing = supplierService_->findById(id);
        if (!existing.has_value()) {
            return {404, errorJson("Supplier not found: " + id, "NOT_FOUND").dump()};
        }
        const json j = json::parse(body);
        Supplier s(id, j.value("company", existing->company()),
                   j.value("contactPerson", existing->contactPerson()),
                   j.value("phone", existing->phone()), j.value("email", existing->email()),
                   j.value("address", existing->address()),
                   j.value("suppliedProductIds", existing->suppliedProductIds()));
        supplierService_->updateSupplier(s);
        return {200, supplierToJson(s).dump()};
    });
}

ApiResponse ApiController::listCustomers(const std::string& authHeader, const std::string& query) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto list = query.empty() ? customerService_->listAll()
                                        : customerService_->searchByName(query);
        json arr = json::array();
        for (const auto& c : list) arr.push_back(customerToJson(c));
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::createCustomer(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        Customer c(j.at("id").get<std::string>(), j.at("name").get<std::string>(),
                   j.value("phone", ""), j.value("email", ""), j.value("address", ""));
        customerService_->addCustomer(c);
        return {201, customerToJson(c).dump()};
    });
}

ApiResponse ApiController::updateCustomer(const std::string& authHeader,
                                          const std::string& id,
                                          const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto existing = customerService_->findById(id);
        if (!existing.has_value()) {
            return {404, errorJson("Customer not found: " + id, "NOT_FOUND").dump()};
        }
        const json j = json::parse(body);
        Customer c(id, j.value("name", existing->name()), j.value("phone", existing->phone()),
                   j.value("email", existing->email()), j.value("address", existing->address()));
        customerService_->updateCustomer(c);
        return {200, customerToJson(c).dump()};
    });
}

}  // namespace web
}  // namespace sioms
