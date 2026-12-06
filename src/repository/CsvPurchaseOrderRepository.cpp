#include "sioms/repository/CsvPurchaseOrderRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& poHeaders() {
    static const std::vector<std::string> headers = {
        "order_id", "supplier_id", "created_date", "status", "notes"
    };
    return headers;
}

const std::vector<std::string>& poItemHeaders() {
    static const std::vector<std::string> headers = {
        "order_id", "product_id", "ordered_qty", "received_qty", "unit_cost_paise"
    };
    return headers;
}

}  // namespace

CsvPurchaseOrderRepository::CsvPurchaseOrderRepository(std::string ordersFilePath,
                                                       std::string itemsFilePath)
    : ordersFilePath_(std::move(ordersFilePath)), itemsFilePath_(std::move(itemsFilePath)) {
    loadFromDisk();
}

std::optional<PurchaseOrder> CsvPurchaseOrderRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<PurchaseOrder> CsvPurchaseOrderRepository::findAll() const {
    return items_;
}

void CsvPurchaseOrderRepository::save(const PurchaseOrder& entity) {
    const auto it = indexById_.find(entity.orderId());
    if (it == indexById_.end()) {
        indexById_[entity.orderId()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvPurchaseOrderRepository::saveAll(const std::vector<PurchaseOrder>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.orderId());
        if (it == indexById_.end()) {
            indexById_[entity.orderId()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvPurchaseOrderRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvPurchaseOrderRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvPurchaseOrderRepository::count() const {
    return items_.size();
}

std::vector<PurchaseOrder> CsvPurchaseOrderRepository::findBySupplierId(
    const std::string& supplierId) const {
    std::vector<PurchaseOrder> out;
    for (const auto& po : items_) {
        if (po.supplierId() == supplierId) {
            out.push_back(po);
        }
    }
    return out;
}

void CsvPurchaseOrderRepository::reload() {
    loadFromDisk();
}

void CsvPurchaseOrderRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto ordersTable = CsvUtils::readTable(ordersFilePath_, poHeaders().size());
    const auto itemsTable = CsvUtils::readTable(itemsFilePath_, poItemHeaders().size());

    std::unordered_map<std::string, std::vector<OrderItem>> itemsByOrder;
    std::unordered_map<std::string, std::map<std::string, int>> recvByOrder;
    for (const auto& r : itemsTable.rows) {
        try {
            itemsByOrder[r[0]].emplace_back(r[1], std::stoi(r[2]), std::stoll(r[4]));
            const int recQty = std::stoi(r[3]);
            if (recQty > 0) {
                recvByOrder[r[0]][r[1]] = recQty;
            }
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt PO item row in " + itemsFilePath_ + ": " + ex.what());
        }
    }

    for (const auto& r : ordersTable.rows) {
        try {
            PurchaseOrder po(r[0], r[1], Date::parse(r[2]), PurchaseOrder::statusFromString(r[3]),
                             itemsByOrder[r[0]], recvByOrder[r[0]], r[4]);
            items_.push_back(std::move(po));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt PO row in " + ordersFilePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvPurchaseOrderRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> orderRows;
    std::vector<std::vector<std::string>> itemRows;
    orderRows.reserve(items_.size());

    for (const auto& po : items_) {
        orderRows.push_back({
            po.orderId(), po.supplierId(), po.createdDate().toString(),
            PurchaseOrder::statusToString(po.status()), po.notes()
        });
        for (const auto& item : po.items()) {
            itemRows.push_back({
                po.orderId(), item.productId(), std::to_string(item.quantity()),
                std::to_string(po.receivedForProduct(item.productId())),
                std::to_string(item.unitPricePaise())
            });
        }
    }
    CsvUtils::writeTableAtomic(ordersFilePath_, poHeaders(), orderRows);
    CsvUtils::writeTableAtomic(itemsFilePath_, poItemHeaders(), itemRows);
}

void CsvPurchaseOrderRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].orderId()] = i;
    }
}

}  // namespace sioms
