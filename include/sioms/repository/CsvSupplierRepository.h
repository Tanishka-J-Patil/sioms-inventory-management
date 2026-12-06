#ifndef SIOMS_REPOSITORY_CSV_SUPPLIER_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_SUPPLIER_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of ISupplierRepository.
 */
class CsvSupplierRepository : public ISupplierRepository {
public:
    /** @brief Constructs repository backed by suppliers.csv and loads existing data. */
    explicit CsvSupplierRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<Supplier> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<Supplier> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const Supplier& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<Supplier>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc ISupplierRepository::searchByName */
    std::vector<Supplier> searchByName(const std::string& query) const override;

    /** @brief Reloads suppliers from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<Supplier> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_SUPPLIER_REPOSITORY_H
