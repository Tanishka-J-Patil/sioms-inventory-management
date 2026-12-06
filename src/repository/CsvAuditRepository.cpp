#include "sioms/repository/CsvAuditRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& auditHeaders() {
    static const std::vector<std::string> headers = {
        "entry_id", "date", "username", "action", "target_id", "details"
    };
    return headers;
}

}  // namespace

CsvAuditRepository::CsvAuditRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<AuditEntry> CsvAuditRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<AuditEntry> CsvAuditRepository::findAll() const {
    return items_;
}

void CsvAuditRepository::save(const AuditEntry& entity) {
    const auto it = indexById_.find(entity.entryId());
    if (it == indexById_.end()) {
        indexById_[entity.entryId()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvAuditRepository::saveAll(const std::vector<AuditEntry>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.entryId());
        if (it == indexById_.end()) {
            indexById_[entity.entryId()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvAuditRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvAuditRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvAuditRepository::count() const {
    return items_.size();
}

std::vector<AuditEntry> CsvAuditRepository::findByUsername(const std::string& username) const {
    std::vector<AuditEntry> out;
    for (const auto& e : items_) {
        if (e.username() == username) {
            out.push_back(e);
        }
    }
    return out;
}

void CsvAuditRepository::reload() {
    loadFromDisk();
}

void CsvAuditRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, auditHeaders().size());
    for (const auto& r : table.rows) {
        try {
            items_.emplace_back(r[0], Date::parse(r[1]), r[2], r[3], r[4], r[5]);
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt audit row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvAuditRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& e : items_) {
        rows.push_back({e.entryId(), e.date().toString(), e.username(), e.action(),
                        e.targetId(), e.details()});
    }
    CsvUtils::writeTableAtomic(filePath_, auditHeaders(), rows);
}

void CsvAuditRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].entryId()] = i;
    }
}

}  // namespace sioms
