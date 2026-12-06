#include "sioms/repository/CsvCustomerRepository.h"

#include <algorithm>
#include <cctype>
#include <utility>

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

const std::vector<std::string>& customerHeaders() {
    static const std::vector<std::string> headers = {
        "id", "name", "phone", "email", "address"
    };
    return headers;
}

}  // namespace

CsvCustomerRepository::CsvCustomerRepository(std::string filePath)
    : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<Customer> CsvCustomerRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<Customer> CsvCustomerRepository::findAll() const {
    return items_;
}

void CsvCustomerRepository::save(const Customer& entity) {
    const auto it = indexById_.find(entity.id());
    if (it == indexById_.end()) {
        indexById_[entity.id()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvCustomerRepository::saveAll(const std::vector<Customer>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.id());
        if (it == indexById_.end()) {
            indexById_[entity.id()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvCustomerRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvCustomerRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvCustomerRepository::count() const {
    return items_.size();
}

std::vector<Customer> CsvCustomerRepository::searchByName(const std::string& query) const {
    const std::string needle = toLowerCopy(query);
    std::vector<Customer> results;
    for (const auto& c : items_) {
        if (toLowerCopy(c.name()).find(needle) != std::string::npos ||
            toLowerCopy(c.phone()).find(needle) != std::string::npos) {
            results.push_back(c);
        }
    }
    return results;
}

void CsvCustomerRepository::reload() {
    loadFromDisk();
}

void CsvCustomerRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, customerHeaders().size());
    for (const auto& row : table.rows) {
        try {
            items_.emplace_back(row[0], row[1], row[2], row[3], row[4]);
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt customer row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvCustomerRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& c : items_) {
        rows.push_back({c.id(), c.name(), c.phone(), c.email(), c.address()});
    }
    CsvUtils::writeTableAtomic(filePath_, customerHeaders(), rows);
}

void CsvCustomerRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].id()] = i;
    }
}

}  // namespace sioms
