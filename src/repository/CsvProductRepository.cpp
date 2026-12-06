#include "sioms/repository/CsvProductRepository.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

const std::vector<std::string>& productHeaders() {
    static const std::vector<std::string> headers = {
        "id", "type", "name", "category", "purchase_price_paise", "selling_price_paise",
        "quantity", "min_stock_level", "active", "warranty_months", "shelf_life_days"
    };
    return headers;
}

std::shared_ptr<Product> parseProductRow(const std::vector<std::string>& row) {
    const std::string& id = row[0];
    const std::string& type = row[1];
    const std::string& name = row[2];
    const std::string& category = row[3];
    const std::int64_t purchasePrice = std::stoll(row[4]);
    const std::int64_t sellingPrice = std::stoll(row[5]);
    const int qty = std::stoi(row[6]);
    const int minStock = std::stoi(row[7]);
    const bool active = (row[8] == "1" || row[8] == "true");
    const int warrantyMonths = std::stoi(row[9]);
    const int shelfLifeDays = std::stoi(row[10]);

    if (type == "Electronic") {
        return std::make_shared<ElectronicProduct>(
            id, name, category, purchasePrice, sellingPrice, qty, minStock, warrantyMonths, active);
    }
    if (type == "Perishable") {
        return std::make_shared<PerishableProduct>(
            id, name, category, purchasePrice, sellingPrice, qty, minStock, shelfLifeDays, active);
    }
    if (type == "General") {
        return std::make_shared<GeneralProduct>(
            id, name, category, purchasePrice, sellingPrice, qty, minStock, active);
    }
    throw InvalidQuantityException("Unknown product type: " + type);
}

std::vector<std::string> serializeProduct(const Product& p) {
    int warranty = 0;
    int shelfLife = 0;
    if (const auto* ep = dynamic_cast<const ElectronicProduct*>(&p)) {
        warranty = ep->warrantyMonths();
    } else if (const auto* pp = dynamic_cast<const PerishableProduct*>(&p)) {
        shelfLife = pp->defaultShelfLifeDays();
    }
    return {
        p.id(), p.getType(), p.name(), p.category(),
        std::to_string(p.purchasePricePaise()), std::to_string(p.sellingPricePaise()),
        std::to_string(p.quantity()), std::to_string(p.minStockLevel()),
        p.isActive() ? "1" : "0", std::to_string(warranty), std::to_string(shelfLife)
    };
}

}  // namespace

CsvProductRepository::CsvProductRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<std::shared_ptr<Product>> CsvProductRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return std::shared_ptr<Product>(items_[it->second]->clone());
}

std::vector<std::shared_ptr<Product>> CsvProductRepository::findAll() const {
    std::vector<std::shared_ptr<Product>> copy;
    copy.reserve(items_.size());
    for (const auto& item : items_) {
        copy.push_back(std::shared_ptr<Product>(item->clone()));
    }
    return copy;
}

void CsvProductRepository::save(const std::shared_ptr<Product>& entity) {
    if (!entity) {
        throw InvalidQuantityException("Cannot save null product");
    }
    std::shared_ptr<Product> cloned(entity->clone());
    const auto it = indexById_.find(cloned->id());
    if (it == indexById_.end()) {
        indexById_[cloned->id()] = items_.size();
        items_.push_back(std::move(cloned));
    } else {
        items_[it->second] = std::move(cloned);
    }
    persistToDisk();
}

void CsvProductRepository::saveAll(const std::vector<std::shared_ptr<Product>>& entities) {
    for (const auto& entity : entities) {
        if (!entity) {
            continue;
        }
        std::shared_ptr<Product> cloned(entity->clone());
        const auto it = indexById_.find(cloned->id());
        if (it == indexById_.end()) {
            indexById_[cloned->id()] = items_.size();
            items_.push_back(std::move(cloned));
        } else {
            items_[it->second] = std::move(cloned);
        }
    }
    persistToDisk();
}

bool CsvProductRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvProductRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvProductRepository::count() const {
    return items_.size();
}

std::vector<std::shared_ptr<Product>> CsvProductRepository::searchByName(const std::string& query) const {
    const std::string needle = toLowerCopy(query);
    std::vector<std::shared_ptr<Product>> results;
    for (const auto& item : items_) {
        if (toLowerCopy(item->name()).find(needle) != std::string::npos) {
            results.push_back(std::shared_ptr<Product>(item->clone()));
        }
    }
    return results;
}

void CsvProductRepository::reload() {
    loadFromDisk();
}

void CsvProductRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, productHeaders().size());
    for (const auto& row : table.rows) {
        try {
            auto product = parseProductRow(row);
            items_.push_back(std::move(product));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt product row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvProductRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& item : items_) {
        rows.push_back(serializeProduct(*item));
    }
    CsvUtils::writeTableAtomic(filePath_, productHeaders(), rows);
}

void CsvProductRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i]->id()] = i;
    }
}

}  // namespace sioms
