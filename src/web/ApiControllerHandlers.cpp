#include "sioms/web/ApiController.h"

#include <algorithm>
#include <map>
#include <nlohmann/json.hpp>

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"
#include "sioms/domain/PaymentMethod.h"
#include "sioms/domain/SiomsExceptions.h"

namespace sioms {
namespace web {

namespace {

using json = nlohmann::json;

json errJson(const std::string& msg, const std::string& code) {
    return {{"error", msg}, {"code", code}};
}

Date parseDateOrToday(const std::string& s) {
    return s.empty() ? Date::today() : Date::parse(s);
}

Date parseJsonDateOrToday(const json& j, const char* key) {
    if (j.contains(key) && j[key].is_string() && !j[key].get<std::string>().empty()) {
        return Date::parse(j[key].get<std::string>());
    }
    return Date::today();
}

json batchToJson(const Batch& b) {
    return {
        {"batchId", b.batchId()},
        {"productId", b.productId()},
        {"receivedDate", b.receivedDate().toString()},
        {"expiryDate", b.expiryDate().has_value() ? b.expiryDate()->toString() : ""},
        {"initialQty", b.initialQty()},
        {"remainingQty", b.remainingQty()},
        {"unitCostPaise", b.unitCostPaise()},
        {"unitCostFormatted", Money::format(b.unitCostPaise())}
    };
}

json movementToJson(const StockMovement& m) {
    return {
        {"movementId", m.movementId()},
        {"productId", m.productId()},
        {"batchId", m.batchId()},
        {"delta", m.delta()},
        {"reason", StockMovement::reasonToString(m.reason())},
        {"referenceId", m.referenceId()},
        {"date", m.date().toString()},
        {"notes", m.notes()}
    };
}

json orderItemToJson(const OrderItem& item, const ProductService* prodSvc = nullptr) {
    std::string prodName = item.productId();
    if (prodSvc != nullptr) {
        if (auto p = prodSvc->findById(item.productId())) {
            prodName = (*p)->name();
        }
    }
    return {
        {"productId", item.productId()},
        {"productName", prodName},
        {"quantity", item.quantity()},
        {"unitPricePaise", item.unitPricePaise()},
        {"unitPriceFormatted", Money::format(item.unitPricePaise())},
        {"discountBps", item.discountBps()},
        {"gstBps", item.gstBps()},
        {"discountPaise", item.discountAmountPaise()},
        {"gstPaise", item.gstAmountPaise()},
        {"netPaise", item.netAmountPaise()},
        {"totalPaise", item.totalAmountPaise()},
        {"totalFormatted", Money::format(item.totalAmountPaise())},
        {"cogsUnitCostPaise", item.cogsUnitCostPaise()},
        {"totalCogsPaise", item.totalCogsPaise()}
    };
}

json purchaseOrderToJson(const PurchaseOrder& po, const ProductService* prodSvc = nullptr) {
    json itemsArr = json::array();
    for (const auto& item : po.items()) {
        json ij = orderItemToJson(item, prodSvc);
        ij["receivedQty"] = po.receivedForProduct(item.productId());
        ij["pendingQty"] = po.pendingForProduct(item.productId());
        itemsArr.push_back(std::move(ij));
    }
    return {
        {"orderId", po.orderId()},
        {"supplierId", po.supplierId()},
        {"createdDate", po.createdDate().toString()},
        {"status", PurchaseOrder::statusToString(po.status())},
        {"notes", po.notes()},
        {"totalPaise", po.totalAmountPaise()},
        {"totalFormatted", Money::format(po.totalAmountPaise())},
        {"items", itemsArr}
    };
}

json salesOrderToJson(const SalesOrder& so, const ProductService* prodSvc = nullptr) {
    json itemsArr = json::array();
    for (const auto& item : so.items()) {
        itemsArr.push_back(orderItemToJson(item, prodSvc));
    }
    return {
        {"orderId", so.orderId()},
        {"customerId", so.customerId()},
        {"createdByUser", so.createdByUser()},
        {"createdDate", so.createdDate().toString()},
        {"status", SalesOrder::statusToString(so.status())},
        {"grossSubtotalPaise", so.grossSubtotalPaise()},
        {"totalPaise", so.totalAmountPaise()},
        {"totalFormatted", Money::format(so.totalAmountPaise())},
        {"items", itemsArr}
    };
}

json invoiceToJson(const Invoice& inv, const std::vector<Payment>& payments) {
    json payArr = json::array();
    for (const auto& p : payments) {
        payArr.push_back({
            {"paymentId", p.paymentId()},
            {"date", p.date().toString()},
            {"amountPaise", p.amountPaise()},
            {"amountFormatted", Money::format(p.amountPaise())},
            {"method", p.method()},
            {"reference", p.reference()}
        });
    }
    return {
        {"invoiceId", inv.invoiceId()},
        {"salesOrderId", inv.salesOrderId()},
        {"customerId", inv.customerId()},
        {"issueDate", inv.issueDate().toString()},
        {"subtotalPaise", inv.subtotalPaise()},
        {"subtotalFormatted", Money::format(inv.subtotalPaise())},
        {"discountPaise", inv.discountPaise()},
        {"discountFormatted", Money::format(inv.discountPaise())},
        {"gstPaise", inv.gstPaise()},
        {"gstFormatted", Money::format(inv.gstPaise())},
        {"totalPaise", inv.totalPaise()},
        {"totalFormatted", Money::format(inv.totalPaise())},
        {"paidPaise", inv.paidPaise()},
        {"paidFormatted", Money::format(inv.paidPaise())},
        {"balancePaise", inv.balancePaise()},
        {"balanceFormatted", Money::format(inv.balancePaise())},
        {"status", Invoice::statusToString(inv.status())},
        {"payments", payArr}
    };
}

json salesSummaryToJson(const SalesSummaryReport& r) {
    return {
        {"orderCount", r.orderCount},
        {"unitsSold", r.unitsSold},
        {"grossSalesPaise", r.grossSalesPaise},
        {"grossSalesFormatted", Money::format(r.grossSalesPaise)},
        {"totalDiscountPaise", r.totalDiscountPaise},
        {"netRevenuePaise", r.netRevenuePaise},
        {"netRevenueFormatted", Money::format(r.netRevenuePaise)},
        {"totalGstPaise", r.totalGstPaise},
        {"totalBilledPaise", r.totalBilledPaise},
        {"totalBilledFormatted", Money::format(r.totalBilledPaise)},
        {"cogsPaise", r.cogsPaise},
        {"cogsFormatted", Money::format(r.cogsPaise)},
        {"grossProfitPaise", r.grossProfitPaise},
        {"grossProfitFormatted", Money::format(r.grossProfitPaise)}
    };
}

}  // namespace

ApiResponse ApiController::getInventory(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto products = productService_->listAll(false);
        const auto batches = inventoryService_->getAllBatches();
        const auto lowStock = inventoryService_->getLowStockProducts();
        const auto outStock = inventoryService_->getOutOfStockProducts();

        json prodArr = json::array();
        for (const auto& p : products) {
            prodArr.push_back({
                {"id", p->id()},
                {"name", p->name()},
                {"type", p->getType()},
                {"category", p->category()},
                {"quantity", p->quantity()},
                {"minStockLevel", p->minStockLevel()},
                {"active", p->isActive()},
                {"purchasePricePaise", p->purchasePricePaise()},
                {"purchasePriceFormatted", Money::format(p->purchasePricePaise())}
            });
        }
        json batchArr = json::array();
        for (const auto& b : batches) {
            if (b.remainingQty() > 0) batchArr.push_back(batchToJson(b));
        }
        return {200, json({
            {"products", prodArr},
            {"batches", batchArr},
            {"lowStockCount", lowStock.size()},
            {"outOfStockCount", outStock.size()}
        }).dump()};
    });
}

ApiResponse ApiController::listMovements(const std::string& authHeader,
                                         const std::string& productId) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto movs = productId.empty() ? inventoryService_->getAllMovements()
                                            : inventoryService_->getMovementHistory(productId);
        json arr = json::array();
        for (auto it = movs.rbegin(); it != movs.rend(); ++it) {
            arr.push_back(movementToJson(*it));
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::recordDamaged(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        const std::string pid = j.at("productId").get<std::string>();
        const int qty = j.at("quantity").get<int>();
        const Date dt = parseJsonDateOrToday(j, "date");
        const std::string notes = j.value("notes", "");
        inventoryService_->recordDamaged(pid, qty, dt, notes);
        return {200, json({{"status", "recorded"}, {"productId", pid}, {"delta", -qty}}).dump()};
    });
}

ApiResponse ApiController::recordReturned(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        const std::string pid = j.at("productId").get<std::string>();
        const int qty = j.at("quantity").get<int>();
        const Date dt = parseJsonDateOrToday(j, "date");
        const std::string refId = j.value("referenceId", "");
        const std::string notes = j.value("notes", "");
        inventoryService_->recordReturn(pid, qty, dt, refId, notes);
        return {200, json({{"status", "recorded"}, {"productId", pid}, {"delta", qty}}).dump()};
    });
}

ApiResponse ApiController::listAlerts(const std::string& authHeader, const std::string& dateStr) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const AlertConfig cfg{config_.alertExpiryDays, config_.highStockMultiplier,
                              config_.targetStockMultiplier};
        const auto alerts = alertService_->evaluateAlerts(parseDateOrToday(dateStr), cfg);
        json arr = json::array();
        for (const auto& a : alerts) {
            arr.push_back({
                {"type", AlertService::alertTypeToString(a.type)},
                {"productId", a.productId},
                {"productName", a.productName},
                {"currentQty", a.currentQty},
                {"minStockLevel", a.minStockLevel},
                {"suggestedReplenishment", a.suggestedReplenishment},
                {"details", a.details}
            });
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::listPurchaseOrders(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto pos = poService_->listAll();
        json arr = json::array();
        for (auto it = pos.rbegin(); it != pos.rend(); ++it) {
            arr.push_back(purchaseOrderToJson(*it, productService_.get()));
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::getPurchaseOrder(const std::string& authHeader, const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto opt = poService_->findById(id);
        if (!opt.has_value()) {
            return {404, errJson("Purchase order not found: " + id, "NOT_FOUND").dump()};
        }
        return {200, purchaseOrderToJson(*opt, productService_.get()).dump()};
    });
}

ApiResponse ApiController::createPurchaseOrder(const std::string& authHeader,
                                               const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        const std::string orderId = j.at("orderId").get<std::string>();
        const std::string supplierId = j.at("supplierId").get<std::string>();
        const Date dt = parseJsonDateOrToday(j, "createdDate");
        const std::string notes = j.value("notes", "");
        std::vector<OrderItem> items;
        for (const auto& it : j.at("items")) {
            items.emplace_back(it.at("productId").get<std::string>(),
                               it.at("quantity").get<int>(),
                               it.at("unitPricePaise").get<std::int64_t>());
        }
        PurchaseOrder po = poService_->createOrder(orderId, supplierId, items, dt, notes);
        if (j.value("placeImmediately", false)) {
            po = poService_->placeOrder(orderId);
        }
        return {201, purchaseOrderToJson(po, productService_.get()).dump()};
    });
}

ApiResponse ApiController::placePurchaseOrder(const std::string& authHeader,
                                              const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!poService_->findById(id).has_value()) {
            return {404, errJson("Purchase order not found: " + id, "NOT_FOUND").dump()};
        }
        const PurchaseOrder po = poService_->placeOrder(id);
        return {200, purchaseOrderToJson(po, productService_.get()).dump()};
    });
}

ApiResponse ApiController::receivePurchaseOrder(const std::string& authHeader,
                                                const std::string& id,
                                                const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!poService_->findById(id).has_value()) {
            return {404, errJson("Purchase order not found: " + id, "NOT_FOUND").dump()};
        }
        const json j = json::parse(body);
        const Date dt = parseJsonDateOrToday(j, "receivedDate");
        std::map<std::string, int> recv;
        std::map<std::string, Date> expiries;
        for (const auto& it : j.at("items")) {
            const std::string pid = it.at("productId").get<std::string>();
            const int qty = it.at("quantity").get<int>();
            if (qty > 0) {
                recv[pid] = qty;
                if (it.contains("expiryDate") && it["expiryDate"].is_string() &&
                    !it["expiryDate"].get<std::string>().empty()) {
                    expiries.emplace(pid, Date::parse(it["expiryDate"].get<std::string>()));
                }
            }
        }
        const PurchaseOrder po = poService_->receiveStock(id, recv, dt, expiries);
        return {200, purchaseOrderToJson(po, productService_.get()).dump()};
    });
}

ApiResponse ApiController::cancelPurchaseOrder(const std::string& authHeader,
                                               const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!poService_->findById(id).has_value()) {
            return {404, errJson("Purchase order not found: " + id, "NOT_FOUND").dump()};
        }
        const PurchaseOrder po = poService_->cancelOrder(id);
        return {200, purchaseOrderToJson(po, productService_.get()).dump()};
    });
}

ApiResponse ApiController::listSalesOrders(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const auto cur = auth.currentUser();
        const bool isAdmin = cur && cur->role() == UserRole::Administrator;
        const auto list = isAdmin ? soService_->listAll()
                                  : soService_->getOrdersByUser(auth.activeUsername());
        json arr = json::array();
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            arr.push_back(salesOrderToJson(*it, productService_.get()));
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::getSalesOrder(const std::string& authHeader, const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto opt = soService_->findById(id);
        if (!opt.has_value()) {
            return {404, errJson("Sales order not found: " + id, "NOT_FOUND").dump()};
        }
        return {200, salesOrderToJson(*opt, productService_.get()).dump()};
    });
}

ApiResponse ApiController::createSalesOrder(const std::string& authHeader,
                                            const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const json j = json::parse(body);
        const std::string orderId = j.at("orderId").get<std::string>();
        const std::string customerId = j.at("customerId").get<std::string>();
        const Date dt = parseJsonDateOrToday(j, "createdDate");
        std::vector<OrderItem> items;
        for (const auto& it : j.at("items")) {
            const std::string pid = it.at("productId").get<std::string>();
            const int qty = it.at("quantity").get<int>();
            auto prodOpt = productService_->findById(pid);
            if (!prodOpt.has_value()) {
                throw InvalidQuantityException("Product ID not found: " + pid);
            }
            const std::int64_t unitPrice =
                it.contains("unitPricePaise") ? it["unitPricePaise"].get<std::int64_t>()
                                              : (*prodOpt)->sellingPricePaise();
            const int discBps = it.value("discountBps", config_.defaultDiscountBps);
            const int gstBps = it.value("gstBps", config_.defaultGstBps);
            items.emplace_back(pid, qty, unitPrice, discBps, gstBps);
        }
        SalesOrder so =
            soService_->createOrder(orderId, customerId, auth.activeUsername(), items, dt);
        if (j.value("confirmImmediately", false)) {
            so = soService_->confirmOrder(orderId, dt);
        }
        return {201, salesOrderToJson(so, productService_.get()).dump()};
    });
}

ApiResponse ApiController::confirmSalesOrder(const std::string& authHeader,
                                             const std::string& id,
                                             const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!soService_->findById(id).has_value()) {
            return {404, errJson("Sales order not found: " + id, "NOT_FOUND").dump()};
        }
        Date dt = Date::today();
        if (!body.empty()) {
            const json j = json::parse(body);
            dt = parseJsonDateOrToday(j, "date");
        }
        const SalesOrder so = soService_->confirmOrder(id, dt);
        return {200, salesOrderToJson(so, productService_.get()).dump()};
    });
}

ApiResponse ApiController::cancelSalesOrder(const std::string& authHeader,
                                            const std::string& id,
                                            const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!soService_->findById(id).has_value()) {
            return {404, errJson("Sales order not found: " + id, "NOT_FOUND").dump()};
        }
        Date dt = Date::today();
        if (!body.empty()) {
            const json j = json::parse(body);
            dt = parseJsonDateOrToday(j, "date");
        }
        const SalesOrder so = soService_->cancelOrder(id, dt);
        return {200, salesOrderToJson(so, productService_.get()).dump()};
    });
}

ApiResponse ApiController::listInvoices(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto list = billingService_->listAllInvoices();
        json arr = json::array();
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            arr.push_back(invoiceToJson(*it, billingService_->getPaymentsForInvoice(it->invoiceId())));
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::getInvoice(const std::string& authHeader, const std::string& id) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        auto invOpt = billingService_->findById(id);
        if (!invOpt.has_value()) {
            return {404, errJson("Invoice not found: " + id, "NOT_FOUND").dump()};
        }
        json j = invoiceToJson(*invOpt, billingService_->getPaymentsForInvoice(id));
        if (auto custOpt = customerService_->findById(invOpt->customerId())) {
            j["customer"] = {
                {"id", custOpt->id()},
                {"name", custOpt->name()},
                {"phone", custOpt->phone()},
                {"email", custOpt->email()},
                {"address", custOpt->address()}
            };
        }
        if (auto soOpt = soService_->findById(invOpt->salesOrderId())) {
            json itemsArr = json::array();
            for (const auto& item : soOpt->items()) {
                itemsArr.push_back(orderItemToJson(item, productService_.get()));
            }
            j["items"] = itemsArr;
        }
        j["consoleText"] = billingService_->formatConsoleInvoice(id);
        return {200, j.dump()};
    });
}

ApiResponse ApiController::generateInvoice(const std::string& authHeader,
                                           const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const json j = json::parse(body);
        const std::string soId = j.at("salesOrderId").get<std::string>();
        const Date dt = parseJsonDateOrToday(j, "issueDate");
        const Invoice inv = billingService_->generateInvoice(soId, dt);
        return {200,
                invoiceToJson(inv, billingService_->getPaymentsForInvoice(inv.invoiceId())).dump()};
    });
}

ApiResponse ApiController::recordPayment(const std::string& authHeader,
                                         const std::string& id,
                                         const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        if (!billingService_->findById(id).has_value()) {
            return {404, errJson("Invoice not found: " + id, "NOT_FOUND").dump()};
        }
        const json j = json::parse(body);
        const std::int64_t amount = j.at("amountPaise").get<std::int64_t>();
        const std::string methodName = j.at("method").get<std::string>();
        const Date dt = parseJsonDateOrToday(j, "paymentDate");

        std::unique_ptr<IPaymentMethod> method;
        if (methodName == "Cash") {
            method = std::make_unique<CashPayment>(j.value("reference", "CASH"));
        } else if (methodName == "UPI") {
            method = std::make_unique<UpiPayment>(j.value("upiId", ""), j.value("txnRef", ""));
        } else if (methodName == "Card") {
            method = std::make_unique<CardPayment>(j.value("last4Digits", ""),
                                                   j.value("authCode", ""));
        } else {
            throw InvalidQuantityException("Unknown payment method: " + methodName);
        }
        const Invoice updated = billingService_->recordPayment(id, amount, *method, dt);
        return {200,
                invoiceToJson(updated, billingService_->getPaymentsForInvoice(id)).dump()};
    });
}

ApiResponse ApiController::dashboardReport(const std::string& authHeader,
                                           const std::string& dateStr) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const Date today = parseDateOrToday(dateStr);
        const auto cur = auth.currentUser();
        const bool isAdmin = cur && cur->role() == UserRole::Administrator;
        const std::string scopeUser = isAdmin ? "" : auth.activeUsername();

        const auto todaySales = reportService_->dailySalesReport(today, scopeUser);
        const AlertConfig cfg{config_.alertExpiryDays, config_.highStockMultiplier,
                              config_.targetStockMultiplier};
        const auto alerts = alertService_->evaluateAlerts(today, cfg);
        int lowStockCount = 0;
        for (const auto& a : alerts) {
            if (a.type == AlertType::LowStock || a.type == AlertType::OutOfStock) {
                ++lowStockCount;
            }
        }

        int pendingPoCount = 0;
        std::int64_t inventoryValPaise = 0;
        std::string inventoryValFormatted = "Restricted";
        if (isAdmin) {
            for (const auto& po : poService_->listAll()) {
                if (po.status() == PurchaseOrderStatus::Draft ||
                    po.status() == PurchaseOrderStatus::Placed ||
                    po.status() == PurchaseOrderStatus::PartiallyReceived) {
                    ++pendingPoCount;
                }
            }
            const auto val = reportService_->inventoryValuationReport();
            inventoryValPaise = val.totalCostValuePaise;
            inventoryValFormatted = Money::format(inventoryValPaise);
        }

        json trend = json::array();
        for (int dOffset = -6; dOffset <= 0; ++dOffset) {
            const Date d = today.addDays(dOffset);
            const auto rep = reportService_->dailySalesReport(d, scopeUser);
            trend.push_back({
                {"date", d.toString()},
                {"netRevenuePaise", rep.netRevenuePaise},
                {"grossProfitPaise", rep.grossProfitPaise},
                {"orderCount", rep.orderCount}
            });
        }

        return {200, json({
            {"date", today.toString()},
            {"todaySalesPaise", todaySales.netRevenuePaise},
            {"todaySalesFormatted", todaySales.netRevenuePaise == 0 ? "Rs. 0.00"
                                    : Money::format(todaySales.netRevenuePaise)},
            {"todayOrderCount", todaySales.orderCount},
            {"lowStockCount", lowStockCount},
            {"alertCount", alerts.size()},
            {"pendingPurchaseOrders", pendingPoCount},
            {"inventoryValuePaise", inventoryValPaise},
            {"inventoryValueFormatted", inventoryValFormatted},
            {"salesTrend7d", trend}
        }).dump()};
    });
}

ApiResponse ApiController::dailySalesReport(const std::string& authHeader,
                                            const std::string& dateStr) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const Date dt = parseDateOrToday(dateStr);
        const auto cur = auth.currentUser();
        const bool isAdmin = cur && cur->role() == UserRole::Administrator;
        const auto r = reportService_->dailySalesReport(dt, isAdmin ? "" : auth.activeUsername());
        json res = salesSummaryToJson(r);
        res["date"] = dt.toString();
        return {200, res.dump()};
    });
}

ApiResponse ApiController::monthlySalesReport(const std::string& authHeader, int year, int month) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const Date today = Date::today();
        const int y = (year > 0) ? year : today.year();
        const int m = (month > 0) ? month : today.month();
        const auto cur = auth.currentUser();
        const bool isAdmin = cur && cur->role() == UserRole::Administrator;
        const auto r =
            reportService_->monthlySalesReport(y, m, isAdmin ? "" : auth.activeUsername());
        json res = salesSummaryToJson(r);
        res["year"] = y;
        res["month"] = m;
        return {200, res.dump()};
    });
}

ApiResponse ApiController::purchaseReport(const std::string& authHeader,
                                          const std::string& fromStr,
                                          const std::string& toStr) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const Date to = parseDateOrToday(toStr);
        const Date from = fromStr.empty() ? to.addDays(-30) : Date::parse(fromStr);
        const auto r = reportService_->purchaseReport(from, to);
        return {200, json({
            {"from", from.toString()},
            {"to", to.toString()},
            {"orderCount", r.orderCount},
            {"unitsOrdered", r.unitsOrdered},
            {"unitsReceived", r.unitsReceived},
            {"receivedCostPaise", r.receivedCostPaise},
            {"receivedCostFormatted", Money::format(r.receivedCostPaise)}
        }).dump()};
    });
}

ApiResponse ApiController::inventoryValuationReport(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto r = reportService_->inventoryValuationReport();
        return {200, json({
            {"totalSkus", r.totalSkus},
            {"totalUnits", r.totalUnits},
            {"totalCostValuePaise", r.totalCostValuePaise},
            {"totalCostValueFormatted", Money::format(r.totalCostValuePaise)}
        }).dump()};
    });
}

ApiResponse ApiController::productPerformanceReport(const std::string& authHeader,
                                                    std::size_t topN) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const std::size_t n = (topN > 0) ? topN : 5;
        auto toArr = [](const std::vector<ProductSalesStat>& list) {
            json arr = json::array();
            for (const auto& s : list) {
                arr.push_back({
                    {"productId", s.productId},
                    {"productName", s.productName},
                    {"unitsSold", s.unitsSold},
                    {"netRevenuePaise", s.netRevenuePaise},
                    {"netRevenueFormatted", Money::format(s.netRevenuePaise)}
                });
            }
            return arr;
        };
        json lowArr = json::array();
        for (const auto& p : reportService_->lowStockReport()) {
            lowArr.push_back({
                {"id", p->id()},
                {"name", p->name()},
                {"quantity", p->quantity()},
                {"minStockLevel", p->minStockLevel()}
            });
        }
        return {200, json({
            {"bestSelling", toArr(reportService_->bestSellingProducts(n))},
            {"slowMoving", toArr(reportService_->slowMovingProducts(n))},
            {"lowStock", lowArr}
        }).dump()};
    });
}

ApiResponse ApiController::listUsers(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        auth.requirePermission(ServiceAction::ManageUsers);
        json arr = json::array();
        for (const auto& u : auth.listAllUsers()) {
            arr.push_back({
                {"username", u.username()},
                {"role", User::roleToString(u.role())},
                {"mustChangePassword", u.mustChangePassword()},
                {"active", u.isActive()}
            });
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

ApiResponse ApiController::createUser(const std::string& authHeader, const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const json j = json::parse(body);
        const std::string username = j.at("username").get<std::string>();
        const UserRole role = User::roleFromString(j.at("role").get<std::string>());
        const std::string password = j.at("password").get<std::string>();
        const bool mustChange = j.value("mustChangePassword", false);
        const User created = auth.createUser(username, role, password, mustChange);
        auditService_->record(auth.activeUsername(), "WEB_CREATE_USER", username,
                              User::roleToString(role));
        return {201, json({
            {"username", created.username()},
            {"role", User::roleToString(created.role())},
            {"mustChangePassword", created.mustChangePassword()},
            {"active", created.isActive()}
        }).dump()};
    });
}

ApiResponse ApiController::resetUserPassword(const std::string& authHeader,
                                             const std::string& username,
                                             const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const json j = json::parse(body);
        const std::string newPass = j.at("newPassword").get<std::string>();
        const bool forceChange = j.value("forceChangeNextLogin", true);
        auth.resetPassword(username, newPass, forceChange);
        auditService_->record(auth.activeUsername(), "WEB_RESET_PASSWORD", username, "");
        return {200, json({{"username", username}, {"reset", true}}).dump()};
    });
}

ApiResponse ApiController::setUserActive(const std::string& authHeader,
                                         const std::string& username,
                                         const std::string& body) {
    return executeAuth(authHeader, false, [&](AuthService& auth) -> ApiResponse {
        const json j = json::parse(body);
        const bool active = j.at("active").get<bool>();
        auth.setUserActive(username, active);
        auditService_->record(auth.activeUsername(),
                              active ? "WEB_ACTIVATE_USER" : "WEB_DEACTIVATE_USER", username, "");
        return {200, json({{"username", username}, {"active", active}}).dump()};
    });
}

ApiResponse ApiController::listAuditLog(const std::string& authHeader) {
    return executeAuth(authHeader, false, [&](AuthService&) -> ApiResponse {
        const auto list = auditService_->listAll();
        json arr = json::array();
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            arr.push_back({
                {"entryId", it->entryId()},
                {"date", it->date().toString()},
                {"username", it->username()},
                {"action", it->action()},
                {"targetId", it->targetId()},
                {"details", it->details()}
            });
        }
        return {200, json({{"items", arr}}).dump()};
    });
}

}  // namespace web
}  // namespace sioms
