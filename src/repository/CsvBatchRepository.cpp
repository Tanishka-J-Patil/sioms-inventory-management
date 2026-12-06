#include "sioms/repository/CsvBatchRepository.h"

#include <algorithm>
#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& batchHeaders() {
    static const std::vector<std::string> headers = {
        "batch_id", "product_id", "received_date", "expiry_date",
        "initial_qty", "remaining_qty", "unit_cost_paise"
    };
    return headers;
}

}  // namespace

CsvBatchRepository::CsvBatchRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<Batch> CsvBatchRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<Batch> CsvBatchRepository::findAll() const {
    return items_;
}

void CsvBatchRepository::save(const Batch& entity) {
    const auto it = indexById_.find(entity.batchId());
    if (it == indexById_.end()) {
        indexById_[entity.batchId()] = items_.size();
        indexByProduct_[entity.productId()].push_back(items_.size());
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvBatchRepository::saveAll(const std::vector<Batch>& entities) {
    bool needsRebuild = false;
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.batchId());
        if (it == indexById_.end()) {
            indexById_[entity.batchId()] = items_.size();
            indexByProduct_[entity.productId()].push_back(items_.size());
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
            needsRebuild = true;
        }
    }
    if (needsRebuild) {
        rebuildIndices();
    }
    persistToDisk();
}

bool CsvBatchRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndices();
    persistToDisk();
    return true;
}

bool CsvBatchRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvBatchRepository::count() const {
    return items_.size();
}

std::vector<Batch> CsvBatchRepository::findByProductId(const std::string& productId) const {
    std::vector<Batch> result;
    const auto it = indexByProduct_.find(productId);
    if (it == indexByProduct_.end()) {
        return result;
    }
    result.reserve(it->second.size());
    for (std::size_t idx : it->second) {
        result.push_back(items_[idx]);
    }
    std::sort(result.begin(), result.end(), [](const Batch& a, const Batch& b) {
        if (a.expiryDate().has_value() != b.expiryDate().has_value()) {
            return a.expiryDate().has_value();
        }
        if (a.expiryDate().has_value() && *a.expiryDate() != *b.expiryDate()) {
            return *a.expiryDate() < *b.expiryDate();
        }
        if (a.receivedDate() != b.receivedDate()) {
            return a.receivedDate() < b.receivedDate();
        }
        return a.batchId() < b.batchId();
    });
    return result;
}

void CsvBatchRepository::reload() {
    loadFromDisk();
}

void CsvBatchRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    indexByProduct_.clear();
    const auto table = CsvUtils::readTable(filePath_, batchHeaders().size());
    for (const auto& row : table.rows) {
        try {
            const std::optional<Date> exp =
                row[3].empty() ? std::nullopt : std::optional<Date>(Date::parse(row[3]));
            Batch b(row[0], row[1], Date::parse(row[2]), exp, std::stoi(row[4]),
                    std::stoi(row[5]), std::stoll(row[6]));
            items_.push_back(std::move(b));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt batch row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndices();
}

void CsvBatchRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& b : items_) {
        rows.push_back({
            b.batchId(), b.productId(), b.receivedDate().toString(),
            b.expiryDate().has_value() ? b.expiryDate()->toString() : "",
            std::to_string(b.initialQty()), std::to_string(b.remainingQty()),
            std::to_string(b.unitCostPaise())
        });
    }
    CsvUtils::writeTableAtomic(filePath_, batchHeaders(), rows);
}

void CsvBatchRepository::rebuildIndices() {
    indexById_.clear();
    indexByProduct_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].batchId()] = i;
        indexByProduct_[items_[i].productId()].push_back(i);
    }
}

}  // namespace sioms
