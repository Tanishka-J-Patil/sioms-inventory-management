#ifndef SIOMS_SERVICE_PRODUCT_SERVICE_H
#define SIOMS_SERVICE_PRODUCT_SERVICE_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Product.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Business service managing product catalog CRUD, search, sorting, and R2/R3/R8 rules.
 */
class ProductService {
public:
    /** @brief Constructs ProductService with an injected product repository. */
    explicit ProductService(std::shared_ptr<IProductRepository> repo);

    /** @brief Attaches optional permission checker and audit service. */
    void attachGovernance(std::shared_ptr<IPermissionChecker> checker, AuditService* audit);

    /**
     * @brief Registers a new product, rejecting duplicate IDs (R2) or invalid bounds (R3).
     * @throws DuplicateIdException if product ID already exists.
     * @throws InvalidQuantityException if product pointer is null or fields invalid.
     */
    void addProduct(const std::shared_ptr<Product>& product);

    /**
     * @brief Registers a batch of products in one atomic CSV save (used for seeding/benchmarks).
     * @throws DuplicateIdException if any ID duplicates an existing or batch ID.
     */
    void addProductsBatch(const std::vector<std::shared_ptr<Product>>& products);

    /**
     * @brief Updates an existing product; throws InvalidQuantityException if ID not found.
     */
    void updateProduct(const std::shared_ptr<Product>& product);

    /**
     * @brief Soft-deactivates a product so it cannot be sold while preserving history (R8).
     * @return true if found and deactivated, false if ID not found.
     */
    bool deactivateProduct(const std::string& id);

    /**
     * @brief Deletes a product if unreferenced, or deactivates it if referenced by history (R8).
     * @param id Product ID.
     * @param hasTransactionHistory True if referenced by any order, batch, or movement.
     * @return true if deleted or deactivated, false if ID not found.
     */
    bool removeOrDeactivate(const std::string& id, bool hasTransactionHistory);

    /**
     * @brief Finds a single product by strong ProductId (overload 1).
     */
    std::optional<std::shared_ptr<Product>> find(const ProductId& id) const;

    /**
     * @brief Finds products matching a name query (overload 2).
     */
    std::vector<std::shared_ptr<Product>> find(const std::string& nameQuery) const;

    /** @brief Convenience lookup by raw ID string. */
    std::optional<std::shared_ptr<Product>> findById(const std::string& id) const;

    /** @brief Searches products by name substring (overload 1). */
    std::vector<std::shared_ptr<Product>> search(const std::string& nameQuery) const;

    /** @brief Searches products by category and active status (overload 2). */
    std::vector<std::shared_ptr<Product>> search(const std::string& category, bool activeOnly) const;

    /** @brief Searches products within an inclusive selling-price range in paise (overload 3). */
    std::vector<std::shared_ptr<Product>> search(std::int64_t minPricePaise,
                                                 std::int64_t maxPricePaise) const;

    /** @brief Returns all products sorted by selling price. */
    std::vector<std::shared_ptr<Product>> listSortedByPrice(bool ascending = true) const;

    /** @brief Returns all products sorted by stock quantity. */
    std::vector<std::shared_ptr<Product>> listSortedByQuantity(bool ascending = true) const;

    /** @brief Returns all products in repository order. */
    std::vector<std::shared_ptr<Product>> listAll(bool activeOnly = false) const;

private:
    std::shared_ptr<IProductRepository> repo_;
    std::shared_ptr<IPermissionChecker> checker_;
    AuditService* audit_ = nullptr;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_PRODUCT_SERVICE_H
