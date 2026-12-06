#ifndef SIOMS_REPOSITORY_IREPOSITORY_H
#define SIOMS_REPOSITORY_IREPOSITORY_H

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/AuditEntry.h"
#include "sioms/domain/Batch.h"
#include "sioms/domain/Customer.h"
#include "sioms/domain/Invoice.h"
#include "sioms/domain/Order.h"
#include "sioms/domain/Payment.h"
#include "sioms/domain/Product.h"
#include "sioms/domain/StockMovement.h"
#include "sioms/domain/Supplier.h"
#include "sioms/domain/User.h"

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

/**
 * @brief Batch repository interface supporting FEFO lookups by product ID.
 */
class IBatchRepository : public IRepository<Batch> {
public:
    /** @brief Returns all batches for a product sorted by earliest expiry date first (FEFO). */
    virtual std::vector<Batch> findByProductId(const std::string& productId) const = 0;
};

/**
 * @brief Stock movement ledger repository interface.
 */
class IStockMovementRepository : public IRepository<StockMovement> {
public:
    /** @brief Returns movement history for a product in chronological/insertion order. */
    virtual std::vector<StockMovement> findByProductId(const std::string& productId) const = 0;
};

/**
 * @brief Customer repository interface.
 */
class ICustomerRepository : public IRepository<Customer> {
public:
    /** @brief Searches customers by case-insensitive name or phone substring. */
    virtual std::vector<Customer> searchByName(const std::string& query) const = 0;
};

/**
 * @brief PurchaseOrder repository interface.
 */
class IPurchaseOrderRepository : public IRepository<PurchaseOrder> {
public:
    /** @brief Returns all purchase orders for a supplier. */
    virtual std::vector<PurchaseOrder> findBySupplierId(const std::string& supplierId) const = 0;
};

/**
 * @brief SalesOrder repository interface.
 */
class ISalesOrderRepository : public IRepository<SalesOrder> {
public:
    /** @brief Returns all sales orders for a customer. */
    virtual std::vector<SalesOrder> findByCustomerId(const std::string& customerId) const = 0;
    /** @brief Returns all sales orders created by a user. */
    virtual std::vector<SalesOrder> findByCreator(const std::string& username) const = 0;
};

/**
 * @brief Invoice repository interface supporting salesOrderId lookup for R10 idempotency.
 */
class IInvoiceRepository : public IRepository<Invoice> {
public:
    /** @brief Finds the invoice generated for a given salesOrderId, if any. */
    virtual std::optional<Invoice> findBySalesOrderId(const std::string& salesOrderId) const = 0;
};

/**
 * @brief Payment repository interface.
 */
class IPaymentRepository : public IRepository<Payment> {
public:
    /** @brief Returns all payments applied to an invoice. */
    virtual std::vector<Payment> findByInvoiceId(const std::string& invoiceId) const = 0;
};

/**
 * @brief User repository interface.
 */
class IUserRepository : public IRepository<User> {
public:
};

/**
 * @brief Audit log repository interface.
 */
class IAuditRepository : public IRepository<AuditEntry> {
public:
    /** @brief Returns all audit entries performed by a given username. */
    virtual std::vector<AuditEntry> findByUsername(const std::string& username) const = 0;
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_IREPOSITORY_H
