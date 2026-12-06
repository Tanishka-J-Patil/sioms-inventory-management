#ifndef SIOMS_REPOSITORY_CSV_PAYMENT_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_PAYMENT_REPOSITORY_H

#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief CSV-backed implementation of IPaymentRepository.
 */
class CsvPaymentRepository : public IPaymentRepository {
public:
    /** @brief Constructs repository backed by payments.csv. */
    explicit CsvPaymentRepository(std::string filePath);

    /** @copydoc IRepository::findById */
    std::optional<Payment> findById(const std::string& id) const override;
    /** @copydoc IRepository::findAll */
    std::vector<Payment> findAll() const override;
    /** @copydoc IRepository::save */
    void save(const Payment& entity) override;
    /** @copydoc IRepository::saveAll */
    void saveAll(const std::vector<Payment>& entities) override;
    /** @copydoc IRepository::remove */
    bool remove(const std::string& id) override;
    /** @copydoc IRepository::exists */
    bool exists(const std::string& id) const override;
    /** @copydoc IRepository::count */
    std::size_t count() const override;
    /** @copydoc IPaymentRepository::findByInvoiceId */
    std::vector<Payment> findByInvoiceId(const std::string& invoiceId) const override;

    /** @brief Reloads payments from disk. */
    void reload();

private:
    std::string filePath_;
    std::vector<Payment> items_;
    std::unordered_map<std::string, std::size_t> indexById_;

    void loadFromDisk();
    void persistToDisk() const;
    void rebuildIndex();
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_PAYMENT_REPOSITORY_H
