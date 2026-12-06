#include <algorithm>
#include <cassert>
#include <chrono>
#include <cctype>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/PaymentMethod.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/BillingService.h"
#include "sioms/service/CustomerService.h"
#include "sioms/service/InventoryService.h"
#include "sioms/service/ProductService.h"
#include "sioms/service/PurchaseOrderService.h"
#include "sioms/service/SalesOrderService.h"
#include "sioms/service/SupplierService.h"

namespace {

using namespace sioms;

class MemProductRepo : public IProductRepository {
public:
    std::optional<std::shared_ptr<Product>> findById(const std::string& id) const override {
        auto it = map_.find(id);
        if (it == map_.end()) return std::nullopt;
        return std::shared_ptr<Product>(it->second->clone());
    }
    std::vector<std::shared_ptr<Product>> findAll() const override {
        std::vector<std::shared_ptr<Product>> out;
        out.reserve(map_.size());
        for (const auto& kv : map_) out.push_back(std::shared_ptr<Product>(kv.second->clone()));
        return out;
    }
    void save(const std::shared_ptr<Product>& e) override {
        map_[e->id()] = std::shared_ptr<Product>(e->clone());
    }
    void saveAll(const std::vector<std::shared_ptr<Product>>& es) override {
        for (const auto& e : es) save(e);
    }
    bool remove(const std::string& id) override { return map_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return map_.count(id) > 0; }
    std::size_t count() const override { return map_.size(); }
    std::vector<std::shared_ptr<Product>> searchByName(const std::string&) const override { return {}; }

private:
    std::unordered_map<std::string, std::shared_ptr<Product>> map_;
};

class MemBatchRepo : public IBatchRepository {
public:
    std::optional<Batch> findById(const std::string& id) const override {
        auto it = byId_.find(id);
        if (it == byId_.end()) return std::nullopt;
        return it->second;
    }
    std::vector<Batch> findAll() const override {
        std::vector<Batch> out;
        out.reserve(byId_.size());
        for (const auto& kv : byId_) out.push_back(kv.second);
        return out;
    }
    void save(const Batch& e) override {
        if (byId_.count(e.batchId()) == 0) byProd_[e.productId()].push_back(e.batchId());
        byId_[e.batchId()] = e;
    }
    void saveAll(const std::vector<Batch>& es) override {
        for (const auto& e : es) save(e);
    }
    bool remove(const std::string& id) override { return byId_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return byId_.count(id) > 0; }
    std::size_t count() const override { return byId_.size(); }
    std::vector<Batch> findByProductId(const std::string& pid) const override {
        std::vector<Batch> out;
        auto it = byProd_.find(pid);
        if (it == byProd_.end()) return out;
        for (const auto& bid : it->second) {
            auto bit = byId_.find(bid);
            if (bit != byId_.end()) out.push_back(bit->second);
        }
        return out;
    }

private:
    std::unordered_map<std::string, Batch> byId_;
    std::unordered_map<std::string, std::vector<std::string>> byProd_;
};

class MemMovementRepo : public IStockMovementRepository {
public:
    std::optional<StockMovement> findById(const std::string& id) const override {
        auto it = byId_.find(id);
        if (it == byId_.end()) return std::nullopt;
        return list_[it->second];
    }
    std::vector<StockMovement> findAll() const override { return list_; }
    void save(const StockMovement& e) override {
        if (byId_.count(e.movementId()) == 0) {
            byId_[e.movementId()] = list_.size();
            byProd_[e.productId()].push_back(list_.size());
            list_.push_back(e);
        }
    }
    void saveAll(const std::vector<StockMovement>& es) override {
        for (const auto& e : es) save(e);
    }
    bool remove(const std::string&) override { return false; }
    bool exists(const std::string& id) const override { return byId_.count(id) > 0; }
    std::size_t count() const override { return list_.size(); }
    std::vector<StockMovement> findByProductId(const std::string& pid) const override {
        std::vector<StockMovement> out;
        auto it = byProd_.find(pid);
        if (it == byProd_.end()) return out;
        for (std::size_t idx : it->second) out.push_back(list_[idx]);
        return out;
    }

private:
    std::vector<StockMovement> list_;
    std::unordered_map<std::string, std::size_t> byId_;
    std::unordered_map<std::string, std::vector<std::size_t>> byProd_;
};

class MemSupplierRepo : public ISupplierRepository {
public:
    std::optional<Supplier> findById(const std::string& id) const override {
        auto it = map_.find(id);
        return (it == map_.end()) ? std::nullopt : std::optional<Supplier>(it->second);
    }
    std::vector<Supplier> findAll() const override {
        std::vector<Supplier> out;
        for (const auto& kv : map_) out.push_back(kv.second);
        return out;
    }
    void save(const Supplier& e) override { map_[e.id()] = e; }
    void saveAll(const std::vector<Supplier>& es) override { for (const auto& e : es) save(e); }
    bool remove(const std::string& id) override { return map_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return map_.count(id) > 0; }
    std::size_t count() const override { return map_.size(); }
    std::vector<Supplier> searchByName(const std::string&) const override { return {}; }

private:
    std::unordered_map<std::string, Supplier> map_;
};

class MemCustomerRepo : public ICustomerRepository {
public:
    std::optional<Customer> findById(const std::string& id) const override {
        auto it = map_.find(id);
        return (it == map_.end()) ? std::nullopt : std::optional<Customer>(it->second);
    }
    std::vector<Customer> findAll() const override {
        std::vector<Customer> out;
        for (const auto& kv : map_) out.push_back(kv.second);
        return out;
    }
    void save(const Customer& e) override { map_[e.id()] = e; }
    void saveAll(const std::vector<Customer>& es) override { for (const auto& e : es) save(e); }
    bool remove(const std::string& id) override { return map_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return map_.count(id) > 0; }
    std::size_t count() const override { return map_.size(); }
    std::vector<Customer> searchByName(const std::string&) const override { return {}; }

private:
    std::unordered_map<std::string, Customer> map_;
};

class MemPoRepo : public IPurchaseOrderRepository {
public:
    std::optional<PurchaseOrder> findById(const std::string& id) const override {
        auto it = map_.find(id);
        return (it == map_.end()) ? std::nullopt : std::optional<PurchaseOrder>(it->second);
    }
    std::vector<PurchaseOrder> findAll() const override {
        std::vector<PurchaseOrder> out;
        out.reserve(map_.size());
        for (const auto& kv : map_) out.push_back(kv.second);
        return out;
    }
    void save(const PurchaseOrder& e) override { map_[e.orderId()] = e; }
    void saveAll(const std::vector<PurchaseOrder>& es) override { for (const auto& e : es) save(e); }
    bool remove(const std::string& id) override { return map_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return map_.count(id) > 0; }
    std::size_t count() const override { return map_.size(); }
    std::vector<PurchaseOrder> findBySupplierId(const std::string&) const override { return {}; }

private:
    std::unordered_map<std::string, PurchaseOrder> map_;
};

class MemSoRepo : public ISalesOrderRepository {
public:
    std::optional<SalesOrder> findById(const std::string& id) const override {
        auto it = map_.find(id);
        return (it == map_.end()) ? std::nullopt : std::optional<SalesOrder>(it->second);
    }
    std::vector<SalesOrder> findAll() const override {
        std::vector<SalesOrder> out;
        out.reserve(map_.size());
        for (const auto& kv : map_) out.push_back(kv.second);
        return out;
    }
    void save(const SalesOrder& e) override { map_[e.orderId()] = e; }
    void saveAll(const std::vector<SalesOrder>& es) override { for (const auto& e : es) save(e); }
    bool remove(const std::string& id) override { return map_.erase(id) > 0; }
    bool exists(const std::string& id) const override { return map_.count(id) > 0; }
    std::size_t count() const override { return map_.size(); }
    std::vector<SalesOrder> findByCustomerId(const std::string&) const override { return {}; }
    std::vector<SalesOrder> findByCreator(const std::string&) const override { return {}; }

private:
    std::unordered_map<std::string, SalesOrder> map_;
};

}  // namespace

int main() {
    auto prodRepo = std::make_shared<MemProductRepo>();
    auto batchRepo = std::make_shared<MemBatchRepo>();
    auto movRepo = std::make_shared<MemMovementRepo>();
    auto supRepo = std::make_shared<MemSupplierRepo>();
    auto custRepo = std::make_shared<MemCustomerRepo>();
    auto poRepo = std::make_shared<MemPoRepo>();
    auto soRepo = std::make_shared<MemSoRepo>();

    ProductService prodSvc(prodRepo);
    SupplierService supSvc(supRepo);
    CustomerService custSvc(custRepo);
    InventoryService invSvc(prodRepo, batchRepo, movRepo);
    PurchaseOrderService poSvc(poRepo, supRepo, prodRepo, invSvc);
    SalesOrderService soSvc(soRepo, custRepo, prodRepo, invSvc);

    supSvc.addSupplier(Supplier("S1", "Stress Supplier", "Ali", "900", "s@x.com", "City"));
    custSvc.addCustomer(Customer("C1", "Stress Customer", "800", "c@x.com", "Town"));

    constexpr int kNumProducts = 50;
    for (int i = 0; i < kNumProducts; ++i) {
        const std::string pid = "P" + std::to_string(i);
        if (i % 2 == 0) {
            prodSvc.addProduct(std::make_shared<GeneralProduct>(pid, "Gen " + pid, "Gen", 1000, 2000, 0, 5));
        } else {
            prodSvc.addProduct(std::make_shared<PerishableProduct>(pid, "Per " + pid, "Food", 1000, 2000, 0, 5, 10));
        }
    }

    std::mt19937_64 rng(42ULL);
    const Date baseDate(2026, 12, 6);
    std::vector<std::string> openPos;
    std::vector<std::string> confirmedSos;
    std::unordered_map<std::string, int> expectedPoReceived;

    int poSeq = 1;
    int soSeq = 1;
    int negativeViolations = 0;
    int doubleReceiptViolations = 0;

    const auto start = std::chrono::steady_clock::now();
    constexpr int kTotalOps = 100000;

    for (int op = 0; op < kTotalOps; ++op) {
        const int kind = static_cast<int>(rng() % 5);
        const std::string pid = "P" + std::to_string(rng() % kNumProducts);

        if (kind == 0 || openPos.empty()) {
            // Create & place PO
            const std::string poId = "PO-" + std::to_string(poSeq++);
            const int qty = static_cast<int>((rng() % 30) + 1);
            poSvc.createOrder(poId, "S1", {OrderItem(pid, qty, 1000)}, baseDate);
            poSvc.placeOrder(poId);
            openPos.push_back(poId);
        } else if (kind == 1) {
            // Receive partial or full (and occasionally attempt double-receive!)
            const std::size_t idx = rng() % openPos.size();
            const std::string poId = openPos[idx];
            auto poOpt = poSvc.findById(poId);
            if (poOpt) {
                const std::string itemPid = poOpt->items()[0].productId();
                const int pending = poOpt->pendingForProduct(itemPid);
                const int req = std::max(1, pending / 2);
                try {
                    const auto updated = poSvc.receiveStock(
                        poId, {{itemPid, req}}, baseDate, {{itemPid, baseDate.addDays(15)}});
                    expectedPoReceived[poId] += req;
                    if (updated.receivedForProduct(itemPid) != expectedPoReceived[poId] ||
                        updated.receivedForProduct(itemPid) > updated.items()[0].quantity()) {
                        ++doubleReceiptViolations;
                    }
                    if (updated.status() == PurchaseOrderStatus::Received) {
                        // Attempt illegal second receive on completed PO to verify R5
                        bool threw = false;
                        try {
                            poSvc.receiveStock(poId, {{itemPid, 1}}, baseDate);
                        } catch (const InvalidOrderStateException&) {
                            threw = true;
                        }
                        if (!threw) ++doubleReceiptViolations;
                        openPos.erase(openPos.begin() + static_cast<std::ptrdiff_t>(idx));
                    }
                } catch (const std::exception&) {
                }
            }
        } else if (kind == 2) {
            // Create & confirm sales order
            const std::string soId = "SO-" + std::to_string(soSeq++);
            const int qty = static_cast<int>((rng() % 15) + 1);
            soSvc.createOrder(soId, "C1", "stress", {OrderItem(pid, qty, 2000)}, baseDate);
            try {
                soSvc.confirmOrder(soId, baseDate);
                confirmedSos.push_back(soId);
            } catch (const InsufficientStockException&) {
            } catch (const ExpiredProductException&) {
            }
        } else if (kind == 3 && !confirmedSos.empty()) {
            // Cancel confirmed SO once, then verify second cancel throws
            const std::size_t idx = rng() % confirmedSos.size();
            const std::string soId = confirmedSos[idx];
            confirmedSos.erase(confirmedSos.begin() + static_cast<std::ptrdiff_t>(idx));
            soSvc.cancelOrder(soId, baseDate);
            bool secondThrew = false;
            try {
                soSvc.cancelOrder(soId, baseDate);
            } catch (const InvalidOrderStateException&) {
                secondThrew = true;
            }
            if (!secondThrew) ++doubleReceiptViolations;
        } else {
            // Random damaged or return
            const int qty = static_cast<int>((rng() % 5) + 1);
            try {
                if (rng() % 2 == 0) {
                    invSvc.recordDamaged(pid, qty, baseDate, "stress");
                } else {
                    invSvc.recordReturn(pid, qty, baseDate, "RET", "stress");
                }
            } catch (const InsufficientStockException&) {
            }
        }

        // Sampled + periodic invariant check on touched product
        auto p = prodRepo->findById(pid);
        if (!p.has_value() || (*p)->quantity() < 0) {
            ++negativeViolations;
        }
    }

    // Final exhaustive check across all products & batches
    for (const auto& p : prodRepo->findAll()) {
        if (p->quantity() < 0) ++negativeViolations;
    }
    for (const auto& b : batchRepo->findAll()) {
        if (b.remainingQty() < 0) ++negativeViolations;
    }

    const auto end = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(end - start).count();

    std::cout << "=== SIOMS STRESS TEST (100,000 randomized operations) ===\n";
    std::cout << "Operations executed      : " << kTotalOps << "\n";
    std::cout << "Elapsed time (ms)        : " << ms << "\n";
    std::cout << "Negative stock states    : " << negativeViolations << "\n";
    std::cout << "Double-receipt violations: " << doubleReceiptViolations << "\n";

    return (negativeViolations == 0 && doubleReceiptViolations == 0) ? 0 : 1;
}
