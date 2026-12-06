#ifndef SIOMS_REPOSITORY_CSV_SALES_ORDER_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_SALES_ORDER_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of ISalesOrderRepository (orders + items CSVs).
 */
class CsvSalesOrderRepository : public ISalesOrderRepository {
public:
    /** @brief Constructs repository backed by sales_orders.csv and sales_order_items.csv. */
    CsvSalesOrderRepository(std::string ordersFilePath, std::string itemsFilePath);

    /** @copydoc IRepository::findById */
    std::optional<SalesOrder> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<SalesOrder> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const SalesOrder& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<SalesOrder>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc ISalesOrderRepository::findByCustomerId */
    std::vector<SalesOrder> findByCustomerId(const std::string& customerId) const override;
    /** @copydoc ISalesOrderRepository::findByCreator */
    std::vector<SalesOrder> findByCreator(const std::string& username) const override;

    /** @brief Reloads orders and line items from disk. */
    void reload();

private:
    std::string ordersFilePath_;
    std::string itemsFilePath_;
    std::vector<SalesOrder> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_SALES_ORDER_REPOSITORY_H
