#ifndef SIOMS_REPOSITORY_CSV_INVOICE_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_INVOICE_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IInvoiceRepository.
 */
class CsvInvoiceRepository : public IInvoiceRepository {
public:
    /** @brief Constructs repository backed by invoices.csv. */
    explicit CsvInvoiceRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<Invoice> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<Invoice> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const Invoice& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<Invoice>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IInvoiceRepository::findBySalesOrderId */
    std::optional<Invoice> findBySalesOrderId(const std::string& salesOrderId) const override;

    /** @brief Reloads invoices from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<Invoice> items_;
    std::unordered_map<std::string, std::size_t> indexById_;
    std::unordered_map<std::string, std::size_t> indexByOrder_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndices();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_INVOICE_REPOSITORY_H
