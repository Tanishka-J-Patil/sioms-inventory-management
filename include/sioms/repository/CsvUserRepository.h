#ifndef SIOMS_REPOSITORY_CSV_USER_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_USER_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IUserRepository storing salted hashes (R13).
 */
class CsvUserRepository : public IUserRepository {
public:
    /** @brief Constructs repository backed by users.csv. */
    explicit CsvUserRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<User> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<User> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const User& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<User>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;

    /** @brief Reloads users from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<User> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_USER_REPOSITORY_H
