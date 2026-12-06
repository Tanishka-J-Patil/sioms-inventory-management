#ifndef SIOMS_SERVICE_INVENTORY_SERVICE_H
#define SIOMS_SERVICE_INVENTORY_SERVICE_H

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "sioms/domain/Batch.h"
#include "sioms/domain/Date.h"
#include "sioms/domain/Product.h"
#include "sioms/domain/StockMovement.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/AuditService.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Staging buffer for atomic multi-item inventory mutations (R11).
 */
struct InventoryTransaction {
    std::unordered_map<std::string, std::shared_ptr<Product>> products;
    std::unordered_map<std::string, std::vector<Batch>> batchesByProduct;
    std::vector<StockMovement> pendingMovements;
    std::function<void()> preCommitHook;
};

/**
 * @brief Result of deducting stock for a sale item, carrying exact COGS unit cost.
 */
struct SaleDeductionResult {
    std::int64_t weightedCogsUnitCostPaise = 0;
    std::int64_t totalCogsPaise = 0;
};

/**
 * @brief Manages stock receipts, FEFO batch deductions, adjustments, and movement ledger.
 */
class InventoryService {
public:
    /** @brief Constructs InventoryService with product, batch, and movement repositories. */
    InventoryService(std::shared_ptr<IProductRepository> productRepo,
                     std::shared_ptr<IBatchRepository> batchRepo,
                     std::shared_ptr<IStockMovementRepository> movementRepo);

    /** @brief Attaches optional permission checker and audit service. */
    void attachGovernance(std::shared_ptr<IPermissionChecker> checker, AuditService* audit);

    /**
     * @brief Adds stock from a purchase receipt, creating a Batch and StockMovement(Receipt).
     * @throws InvalidQuantityException if qty <= 0, unitCost < 0, or product not found.
     */
    Batch receiveStock(const std::string& productId,
                       int qty,
                       std::int64_t unitCostPaise,
                       const Date& receivedDate,
                       const std::optional<Date>& expiryDate,
                       const std::string& referenceId,
                       const std::string& notes = "");

    /** @brief Begins an isolated atomic transaction for multi-item order operations. */
    InventoryTransaction beginTransaction() const;

    /**
     * @brief Stages a sale deduction (FEFO for batches, R1/R4/R9) without persisting yet.
     * @return Exact weighted COGS for the deducted units (R12).
     */
    SaleDeductionResult stageSaleDeduction(InventoryTransaction& tx,
                                           const std::string& productId,
                                           int qty,
                                           const Date& today,
                                           const std::string& referenceId);

    /**
     * @brief Stages restoring stock on sales order cancellation (R6) without persisting yet.
     */
    void stageSaleRestore(InventoryTransaction& tx,
                          const std::string& productId,
                          int qty,
                          std::int64_t unitCostPaise,
                          const Date& today,
                          const std::string& referenceId);

    /**
     * @brief Atomically persists all staged products, batches, and movements (R11).
     * @throws StorageException or hook exception, rolling back any partial repository write.
     */
    void commitTransaction(InventoryTransaction& tx);

    /** @brief Convenience single-item sale deduction with immediate commit. */
    SaleDeductionResult deductForSale(const std::string& productId,
                                      int qty,
                                      const Date& today,
                                      const std::string& referenceId);

    /**
     * @brief Records damaged/scrapped stock; throws InsufficientStockException if qty > stock (R1).
     */
    void recordDamaged(const std::string& productId,
                       int qty,
                       const Date& date,
                       const std::string& notes = "");

    /** @brief Records customer/warehouse stock return, increasing available stock. */
    void recordReturn(const std::string& productId,
                      int qty,
                      const Date& date,
                      const std::string& referenceId,
                      const std::string& notes = "");

    /** @brief Returns ordered stock movement history for a product. */
    std::vector<StockMovement> getMovementHistory(const std::string& productId) const;

    /** @brief Returns all stock movements in chronological/insertion order. */
    std::vector<StockMovement> getAllMovements() const;

    /** @brief Returns all batches for a product sorted in FEFO order. */
    std::vector<Batch> getBatchesForProduct(const std::string& productId) const;

    /** @brief Returns all stored batches. */
    std::vector<Batch> getAllBatches() const;

    /** @brief Returns active products whose stock is <= minStockLevel (and > 0). */
    std::vector<std::shared_ptr<Product>> getLowStockProducts() const;

    /** @brief Returns active products with stock == 0. */
    std::vector<std::shared_ptr<Product>> getOutOfStockProducts() const;

    /** @brief Checks if a product has any batch or stock movement history (for R8). */
    bool hasTransactionHistory(const std::string& productId) const;

private:
    std::shared_ptr<IProductRepository> productRepo_;
    std::shared_ptr<IBatchRepository> batchRepo_;
    std::shared_ptr<IStockMovementRepository> movementRepo_;
    std::shared_ptr<IPermissionChecker> checker_;
    AuditService* audit_ = nullptr;
    mutable std::uint64_t nextSeq_ = 1;

    std::string generateId(const std::string& prefix) const;
    std::shared_ptr<Product> loadProductIntoTx(InventoryTransaction& tx,
                                                 const std::string& productId) const;
    std::vector<Batch>& loadBatchesIntoTx(InventoryTransaction& tx,
                                          const std::string& productId) const;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_INVENTORY_SERVICE_H
