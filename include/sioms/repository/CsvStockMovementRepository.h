#ifndef SIOMS_REPOSITORY_CSV_STOCK_MOVEMENT_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_STOCK_MOVEMENT_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IStockMovementRepository preserving insertion order.
 */
class CsvStockMovementRepository : public IStockMovementRepository {
public:
    /** @brief Constructs repository backed by stock_movements.csv. */
    explicit CsvStockMovementRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<StockMovement> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<StockMovement> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const StockMovement& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<StockMovement>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IStockMovementRepository::findByProductId */
    std::vector<StockMovement> findByProductId(const std::string& productId) const override;

    /** @brief Reloads movements from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<StockMovement> items_;
    std::unordered_map<std::string, std::size_t> indexById_;
    std::unordered_map<std::string, std::vector<std::size_t>> indexByProduct_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndices();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_STOCK_MOVEMENT_REPOSITORY_H
