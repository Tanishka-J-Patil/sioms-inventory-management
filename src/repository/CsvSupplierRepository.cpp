#include "sioms/repository/CsvSupplierRepository.h"

#include <algorithm>
#include <cctype>
#include <sstream>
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

const std::vector<std::string>& supplierHeaders() {
    static const std::vector<std::string> headers = {
        "id", "company", "contact_person", "phone", "email", "address", "supplied_product_ids"
    };
    return headers;
}

std::vector<std::string> splitSemicolon(const std::string& s) {
    std::vector<std::string> result;
    std::stringstream ss(s);
    std::string token;
    while (std::getline(ss, token, ';')) {
        if (!token.empty()) {
            result.push_back(token);
        }
    }
    return result;
}

std::string joinSemicolon(const std::vector<std::string>& ids) {
    std::string out;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (i > 0) {
            out.push_back(';');
        }
        out += ids[i];
    }
    return out;
}

}  // namespace

CsvSupplierRepository::CsvSupplierRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<Supplier> CsvSupplierRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<Supplier> CsvSupplierRepository::findAll() const {
    return items_;
}

void CsvSupplierRepository::save(const Supplier& entity) {
    const auto it = indexById_.find(entity.id());
    if (it == indexById_.end()) {
        indexById_[entity.id()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvSupplierRepository::saveAll(const std::vector<Supplier>& entities) {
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

bool CsvSupplierRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvSupplierRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvSupplierRepository::count() const {
    return items_.size();
}

std::vector<Supplier> CsvSupplierRepository::searchByName(const std::string& query) const {
    const std::string needle = toLowerCopy(query);
    std::vector<Supplier> results;
    for (const auto& s : items_) {
        if (toLowerCopy(s.company()).find(needle) != std::string::npos ||
            toLowerCopy(s.contactPerson()).find(needle) != std::string::npos) {
            results.push_back(s);
        }
    }
    return results;
}

void CsvSupplierRepository::reload() {
    loadFromDisk();
}

void CsvSupplierRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, supplierHeaders().size());
    for (const auto& row : table.rows) {
        try {
            Supplier s(row[0], row[1], row[2], row[3], row[4], row[5], splitSemicolon(row[6]));
            items_.push_back(std::move(s));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt supplier row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvSupplierRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& s : items_) {
        rows.push_back({
            s.id(), s.company(), s.contactPerson(), s.phone(), s.email(),
            s.address(), joinSemicolon(s.suppliedProductIds())
        });
    }
    CsvUtils::writeTableAtomic(filePath_, supplierHeaders(), rows);
}

void CsvSupplierRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].id()] = i;
    }
}

}  // namespace sioms
