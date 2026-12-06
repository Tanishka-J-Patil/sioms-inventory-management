#ifndef SIOMS_REPOSITORY_CSV_BATCH_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_BATCH_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IBatchRepository with secondary product index.
 */
class CsvBatchRepository : public IBatchRepository {
public:
    /** @brief Constructs repository backed by product_batches.csv. */
    explicit CsvBatchRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<Batch> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<Batch> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const Batch& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<Batch>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IBatchRepository::findByProductId */
    std::vector<Batch> findByProductId(const std::string& productId) const override;

    /** @brief Reloads batches from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<Batch> items_;
    std::unordered_map<std::string, std::size_t> indexById_;
    std::unordered_map<std::string, std::vector<std::size_t>> indexByProduct_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndices();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_BATCH_REPOSITORY_H
