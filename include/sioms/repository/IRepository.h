#ifndef SIOMS_REPOSITORY_IREPOSITORY_H
#define SIOMS_REPOSITORY_IREPOSITORY_H

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Product.h"
#include "sioms/domain/Supplier.h"

namespace sioms {

/**
 * @brief Generic persistence interface allowing CSV, SQLite, or in-memory backends.
 * @tparam T Stored entity type.
 */
template <typename T>
class IRepository {
public:
    /** @brief Virtual destructor. */
    virtual ~IRepository() = default;

    /** @brief Finds an entity by primary ID, or returns std::nullopt. */
    virtual std::optional<T> findById(const std::string& id) const = 0;

    /** @brief Returns all stored entities. */
    virtual std::vector<T> findAll() const = 0;

    /** @brief Inserts or updates an entity and persists storage. */
    virtual void save(const T& entity) = 0;

    /** @brief Atomically replaces or upserts a collection of entities and persists once. */
    virtual void saveAll(const std::vector<T>& entities) = 0;

    /** @brief Deletes an entity by ID; returns true if found and removed. */
    virtual bool remove(const std::string& id) = 0;

    /** @brief Checks whether an entity with the given ID exists. */
    virtual bool exists(const std::string& id) const = 0;

    /** @brief Returns total count of stored entities. */
    virtual std::size_t count() const = 0;
};

/**
 * @brief Product repository interface storing cloned polymorphic Product pointers.
 */
class IProductRepository : public IRepository<std::shared_ptr<Product>> {
public:
    /** @brief Finds active or inactive products matching a case-insensitive name substring. */
    virtual std::vector<std::shared_ptr<Product>> searchByName(const std::string& query) const = 0;
};

/**
 * @brief Supplier repository interface.
 */
class ISupplierRepository : public IRepository<Supplier> {
public:
    /** @brief Searches suppliers by case-insensitive company or contact name substring. */
    virtual std::vector<Supplier> searchByName(const std::string& query) const = 0;
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_IREPOSITORY_H
