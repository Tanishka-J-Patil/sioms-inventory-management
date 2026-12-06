#ifndef SIOMS_SERVICE_SUPPLIER_SERVICE_H
#define SIOMS_SERVICE_SUPPLIER_SERVICE_H

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Supplier.h"
#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief Business service for supplier registration, updates, and search.
 */
class SupplierService {
public:
    /** @brief Constructs SupplierService with injected repository. */
    explicit SupplierService(std::shared_ptr<ISupplierRepository> repo);

    /**
     * @brief Registers a new supplier, rejecting duplicate IDs (R2).
     * @throws DuplicateIdException if supplier ID already exists.
     */
    void addSupplier(const Supplier& supplier);

    /**
     * @brief Updates an existing supplier; throws InvalidQuantityException if ID not found.
     */
    void updateSupplier(const Supplier& supplier);

    /** @brief Links a product ID to a supplier's catalog. */
    void linkSuppliedProduct(const std::string& supplierId, const std::string& productId);

    /** @brief Finds a supplier by ID. */
    std::optional<Supplier> findById(const std::string& id) const;

    /** @brief Searches suppliers by company or contact name substring. */
    std::vector<Supplier> searchByName(const std::string& query) const;

    /** @brief Returns all registered suppliers. */
    std::vector<Supplier> listAll() const;

private:
    std::shared_ptr<ISupplierRepository> repo_;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_SUPPLIER_SERVICE_H
