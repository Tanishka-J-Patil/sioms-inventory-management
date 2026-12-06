#include "sioms/repository/CsvUserRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& userHeaders() {
    static const std::vector<std::string> headers = {
        "username", "role", "salt", "password_hash", "must_change_password", "active"
    };
    return headers;
}

}  // namespace

CsvUserRepository::CsvUserRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<User> CsvUserRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<User> CsvUserRepository::findAll() const {
    return items_;
}

void CsvUserRepository::save(const User& entity) {
    const auto it = indexById_.find(entity.username());
    if (it == indexById_.end()) {
        indexById_[entity.username()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvUserRepository::saveAll(const std::vector<User>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.username());
        if (it == indexById_.end()) {
            indexById_[entity.username()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvUserRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvUserRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvUserRepository::count() const {
    return items_.size();
}

void CsvUserRepository::reload() {
    loadFromDisk();
}

void CsvUserRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, userHeaders().size());
    for (const auto& r : table.rows) {
        try {
            const bool mustChange = (r[4] == "1" || r[4] == "true");
            const bool active = (r[5] == "1" || r[5] == "true");
            items_.emplace_back(r[0], User::roleFromString(r[1]), r[2], r[3], mustChange, active);
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt user row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvUserRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& u : items_) {
        rows.push_back({
            u.username(), User::roleToString(u.role()), u.salt(), u.passwordHash(),
            u.mustChangePassword() ? "1" : "0", u.isActive() ? "1" : "0"
        });
    }
    CsvUtils::writeTableAtomic(filePath_, userHeaders(), rows);
}

void CsvUserRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].username()] = i;
    }
}

}  // namespace sioms
