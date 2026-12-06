#ifndef SIOMS_REPOSITORY_CSV_AUDIT_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_AUDIT_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IAuditRepository.
 */
class CsvAuditRepository : public IAuditRepository {
public:
    /** @brief Constructs repository backed by audit_log.csv. */
    explicit CsvAuditRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<AuditEntry> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<AuditEntry> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const AuditEntry& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<AuditEntry>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IAuditRepository::findByUsername */
    std::vector<AuditEntry> findByUsername(const std::string& username) const override;

    /** @brief Reloads audit entries from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<AuditEntry> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_AUDIT_REPOSITORY_H
