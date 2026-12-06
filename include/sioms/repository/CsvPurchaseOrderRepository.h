#ifndef SIOMS_REPOSITORY_CSV_PURCHASE_ORDER_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_PURCHASE_ORDER_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IPurchaseOrderRepository (orders + items CSVs).
 */
class CsvPurchaseOrderRepository : public IPurchaseOrderRepository {
public:
    /** @brief Constructs repository backed by purchase_orders.csv and purchase_order_items.csv. */
    CsvPurchaseOrderRepository(std::string ordersFilePath, std::string itemsFilePath);

    /** @copydoc IRepository::findById */
    std::optional<PurchaseOrder> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<PurchaseOrder> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const PurchaseOrder& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<PurchaseOrder>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IPurchaseOrderRepository::findBySupplierId */
    std::vector<PurchaseOrder> findBySupplierId(const std::string& supplierId) const override;

    /** @brief Reloads orders and line items from disk. */
    void reload();

private:
    std::string ordersFilePath_;
    std::string itemsFilePath_;
    std::vector<PurchaseOrder> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_PURCHASE_ORDER_REPOSITORY_H
