#include "sioms/repository/CsvStockMovementRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& movementHeaders() {
    static const std::vector<std::string> headers = {
        "movement_id", "product_id", "batch_id", "delta", "reason",
        "reference_id", "date", "notes"
    };
    return headers;
}

}  // namespace

CsvStockMovementRepository::CsvStockMovementRepository(std::string filePath)
    : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<StockMovement> CsvStockMovementRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<StockMovement> CsvStockMovementRepository::findAll() const {
    return items_;
}

void CsvStockMovementRepository::save(const StockMovement& entity) {
    const auto it = indexById_.find(entity.movementId());
    if (it == indexById_.end()) {
        indexById_[entity.movementId()] = items_.size();
        indexByProduct_[entity.productId()].push_back(items_.size());
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvStockMovementRepository::saveAll(const std::vector<StockMovement>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.movementId());
        if (it == indexById_.end()) {
            indexById_[entity.movementId()] = items_.size();
            indexByProduct_[entity.productId()].push_back(items_.size());
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvStockMovementRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndices();
    persistToDisk();
    return true;
}

bool CsvStockMovementRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvStockMovementRepository::count() const {
    return items_.size();
}

std::vector<StockMovement> CsvStockMovementRepository::findByProductId(
    const std::string& productId) const {
    std::vector<StockMovement> result;
    const auto it = indexByProduct_.find(productId);
    if (it == indexByProduct_.end()) {
        return result;
    }
    result.reserve(it->second.size());
    for (std::size_t idx : it->second) {
        result.push_back(items_[idx]);
    }
    return result;
}

void CsvStockMovementRepository::reload() {
    loadFromDisk();
}

void CsvStockMovementRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    indexByProduct_.clear();
    const auto table = CsvUtils::readTable(filePath_, movementHeaders().size());
    for (const auto& row : table.rows) {
        try {
            StockMovement m(row[0], row[1], row[2], std::stoi(row[3]),
                            StockMovement::reasonFromString(row[4]), row[5],
                            Date::parse(row[6]), row[7]);
            items_.push_back(std::move(m));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt stock movement row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndices();
}

void CsvStockMovementRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& m : items_) {
        rows.push_back({
            m.movementId(), m.productId(), m.batchId(), std::to_string(m.delta()),
            StockMovement::reasonToString(m.reason()), m.referenceId(),
            m.date().toString(), m.notes()
        });
    }
    CsvUtils::writeTableAtomic(filePath_, movementHeaders(), rows);
}

void CsvStockMovementRepository::rebuildIndices() {
    indexById_.clear();
    indexByProduct_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].movementId()] = i;
        indexByProduct_[items_[i].productId()].push_back(i);
    }
}

}  // namespace sioms
