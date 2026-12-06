#ifndef SIOMS_REPOSITORY_CSV_PRODUCT_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_PRODUCT_REPOSITORY_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IProductRepository with O(1) ID lookup and atomic saves.
 */
class CsvProductRepository : public IProductRepository {
public:
    /**
     * @brief Constructs repository backed by the given CSV path and loads existing records.
     * @param filePath Path to products.csv.
     */
    explicit CsvProductRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<std::shared_ptr<Product>> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<std::shared_ptr<Product>> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const std::shared_ptr<Product>& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<std::shared_ptr<Product>>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IProductRepository::searchByName */
    std::vector<std::shared_ptr<Product>> searchByName(const std::string& query) const override;

    /** @brief Reloads records from disk, discarding in-memory cache. */
    void reload();

private:
    std::string filePath_;
    std::vector<std::shared_ptr<Product>> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_PRODUCT_REPOSITORY_H
