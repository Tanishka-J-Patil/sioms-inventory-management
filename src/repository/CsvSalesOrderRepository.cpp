#include "sioms/repository/CsvSalesOrderRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& soHeaders() {
    static const std::vector<std::string> headers = {
        "order_id", "customer_id", "created_by", "created_date", "status"
    };
    return headers;
}

const std::vector<std::string>& soItemHeaders() {
    static const std::vector<std::string> headers = {
        "order_id", "product_id", "quantity", "unit_price_paise",
        "discount_bps", "gst_bps", "cogs_unit_cost_paise"
    };
    return headers;
}

}  // namespace

CsvSalesOrderRepository::CsvSalesOrderRepository(std::string ordersFilePath,
                                                 std::string itemsFilePath)
    : ordersFilePath_(std::move(ordersFilePath)), itemsFilePath_(std::move(itemsFilePath)) {
    loadFromDisk();
}

std::optional<SalesOrder> CsvSalesOrderRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<SalesOrder> CsvSalesOrderRepository::findAll() const {
    return items_;
}

void CsvSalesOrderRepository::save(const SalesOrder& entity) {
    const auto it = indexById_.find(entity.orderId());
    if (it == indexById_.end()) {
        indexById_[entity.orderId()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvSalesOrderRepository::saveAll(const std::vector<SalesOrder>& entities) {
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

bool CsvSalesOrderRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvSalesOrderRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvSalesOrderRepository::count() const {
    return items_.size();
}

std::vector<SalesOrder> CsvSalesOrderRepository::findByCustomerId(
    const std::string& customerId) const {
    std::vector<SalesOrder> out;
    for (const auto& so : items_) {
        if (so.customerId() == customerId) {
            out.push_back(so);
        }
    }
    return out;
}

std::vector<SalesOrder> CsvSalesOrderRepository::findByCreator(const std::string& username) const {
    std::vector<SalesOrder> out;
    for (const auto& so : items_) {
        if (so.createdByUser() == username) {
            out.push_back(so);
        }
    }
    return out;
}

void CsvSalesOrderRepository::reload() {
    loadFromDisk();
}

void CsvSalesOrderRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto ordersTable = CsvUtils::readTable(ordersFilePath_, soHeaders().size());
    const auto itemsTable = CsvUtils::readTable(itemsFilePath_, soItemHeaders().size());

    std::unordered_map<std::string, std::vector<OrderItem>> itemsByOrder;
    for (const auto& r : itemsTable.rows) {
        try {
            itemsByOrder[r[0]].emplace_back(r[1], std::stoi(r[2]), std::stoll(r[3]),
                                            std::stoi(r[4]), std::stoi(r[5]), std::stoll(r[6]));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt SO item row in " + itemsFilePath_ + ": " + ex.what());
        }
    }

    for (const auto& r : ordersTable.rows) {
        try {
            SalesOrder so(r[0], r[1], r[2], Date::parse(r[3]), SalesOrder::statusFromString(r[4]),
                          itemsByOrder[r[0]]);
            items_.push_back(std::move(so));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt SO row in " + ordersFilePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvSalesOrderRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> orderRows;
    std::vector<std::vector<std::string>> itemRows;
    orderRows.reserve(items_.size());

    for (const auto& so : items_) {
        orderRows.push_back({
            so.orderId(), so.customerId(), so.createdByUser(), so.createdDate().toString(),
            SalesOrder::statusToString(so.status())
        });
        for (const auto& item : so.items()) {
            itemRows.push_back({
                so.orderId(), item.productId(), std::to_string(item.quantity()),
                std::to_string(item.unitPricePaise()), std::to_string(item.discountBps()),
                std::to_string(item.gstBps()), std::to_string(item.cogsUnitCostPaise())
            });
        }
    }
    CsvUtils::writeTableAtomic(ordersFilePath_, soHeaders(), orderRows);
    CsvUtils::writeTableAtomic(itemsFilePath_, soItemHeaders(), itemRows);
}

void CsvSalesOrderRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].orderId()] = i;
    }
}

}  // namespace sioms
