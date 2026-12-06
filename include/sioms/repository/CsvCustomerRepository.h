#ifndef SIOMS_REPOSITORY_CSV_CUSTOMER_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_CUSTOMER_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of ICustomerRepository.
 */
class CsvCustomerRepository : public ICustomerRepository {
public:
    /** @brief Constructs repository backed by customers.csv. */
    explicit CsvCustomerRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<Customer> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<Customer> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const Customer& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<Customer>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc ICustomerRepository::searchByName */
    std::vector<Customer> searchByName(const std::string& query) const override;

    /** @brief Reloads customers from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<Customer> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_CUSTOMER_REPOSITORY_H
