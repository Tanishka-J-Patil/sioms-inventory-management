#include "sioms/service/InventoryService.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

namespace {

void sortBatchesFefo(std::vector<Batch>& batches) {
    std::sort(batches.begin(), batches.end(), [](const Batch& a, const Batch& b) {
        if (a.expiryDate().has_value() != b.expiryDate().has_value()) {
            return a.expiryDate().has_value();
        }
        if (a.expiryDate().has_value() && *a.expiryDate() != *b.expiryDate()) {
            return *a.expiryDate() < *b.expiryDate();
        }
        if (a.receivedDate() != b.receivedDate()) {
            return a.receivedDate() < b.receivedDate();
        }
        return a.batchId() < b.batchId();
    });
}

}  // namespace

InventoryService::InventoryService(std::shared_ptr<IProductRepository> productRepo,
                                   std::shared_ptr<IBatchRepository> batchRepo,
                                   std::shared_ptr<IStockMovementRepository> movementRepo)
    : productRepo_(std::move(productRepo)),
      batchRepo_(std::move(batchRepo)),
      movementRepo_(std::move(movementRepo)) {
    nextSeq_ = static_cast<std::uint64_t>(batchRepo_->count() + movementRepo_->count()) + 1ULL;
}

void InventoryService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                        AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

std::string InventoryService::generateId(const std::string& prefix) const {
    std::ostringstream oss;
    oss << prefix << '-' << std::setw(6) << std::setfill('0') << nextSeq_++;
    return oss.str();
}

std::shared_ptr<Product> InventoryService::loadProductIntoTx(InventoryTransaction& tx,
                                                             const std::string& productId) const {
    auto it = tx.products.find(productId);
    if (it != tx.products.end()) {
        return it->second;
    }
    auto opt = productRepo_->findById(productId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Product ID not found: " + productId);
    }
    tx.products[productId] = *opt;
    return *opt;
}

std::vector<Batch>& InventoryService::loadBatchesIntoTx(InventoryTransaction& tx,
                                                        const std::string& productId) const {
    auto it = tx.batchesByProduct.find(productId);
    if (it != tx.batchesByProduct.end()) {
        return it->second;
    }
    auto batches = batchRepo_->findByProductId(productId);
    sortBatchesFefo(batches);
    auto inserted = tx.batchesByProduct.emplace(productId, std::move(batches));
    return inserted.first->second;
}

Batch InventoryService::receiveStock(const std::string& productId,
                                     int qty,
                                     std::int64_t unitCostPaise,
                                     const Date& receivedDate,
                                     const std::optional<Date>& expiryDate,
                                     const std::string& referenceId,
                                     const std::string& notes) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageInventory);
    if (qty <= 0 || unitCostPaise < 0) {
        throw InvalidQuantityException("Receipt quantity must be > 0 and cost >= 0");
    }
    auto prodOpt = productRepo_->findById(productId);
    if (!prodOpt.has_value()) {
        throw InvalidQuantityException("Product ID not found: " + productId);
    }
    auto product = *prodOpt;
    if (product->getType() == "Perishable" && !expiryDate.has_value()) {
        const auto* pp = dynamic_cast<const PerishableProduct*>(product.get());
        const int shelfDays = pp ? pp->defaultShelfLifeDays() : 7;
        Batch batch(generateId("BAT"), productId, receivedDate, receivedDate.addDays(shelfDays),
                    qty, qty, unitCostPaise);
        product->addStock(qty);
        StockMovement mov(generateId("MOV"), productId, batch.batchId(), qty,
                          MovementReason::Receipt, referenceId, receivedDate, notes);
        productRepo_->save(product);
        batchRepo_->save(batch);
        movementRepo_->save(mov);
        return batch;
    }

    Batch batch(generateId("BAT"), productId, receivedDate, expiryDate, qty, qty, unitCostPaise);
    product->addStock(qty);
    StockMovement mov(generateId("MOV"), productId, batch.batchId(), qty,
                      MovementReason::Receipt, referenceId, receivedDate, notes);
    productRepo_->save(product);
    batchRepo_->save(batch);
    movementRepo_->save(mov);
    return batch;
}

InventoryTransaction InventoryService::beginTransaction() const {
    return InventoryTransaction{};
}

SaleDeductionResult InventoryService::stageSaleDeduction(InventoryTransaction& tx,
                                                           const std::string& productId,
                                                           int qty,
                                                           const Date& today,
                                                           const std::string& referenceId) {
    if (qty <= 0) {
        throw InvalidQuantityException("Sale quantity must be positive");
    }
    auto product = loadProductIntoTx(tx, productId);
    if (!product->isActive()) {
        throw InvalidOrderStateException("Cannot sell inactive product: " + productId);
    }
    if (qty > product->quantity()) {
        throw InsufficientStockException("Insufficient stock for " + productId + ": requested " +
                                         std::to_string(qty) + ", available " +
                                         std::to_string(product->quantity()));
    }

    auto& batches = loadBatchesIntoTx(tx, productId);
    int remainingToDeduct = qty;
    std::int64_t totalCogs = 0;

    for (auto& batch : batches) {
        if (remainingToDeduct == 0) {
            break;
        }
        if (batch.remainingQty() == 0) {
            continue;
        }
        if (batch.isExpired(today)) {
            continue;
        }
        const int take = std::min(remainingToDeduct, batch.remainingQty());
        batch.deduct(take);
        totalCogs += static_cast<std::int64_t>(take) * batch.unitCostPaise();
        remainingToDeduct -= take;
        tx.pendingMovements.emplace_back(generateId("MOV"), productId, batch.batchId(), -take,
                                         MovementReason::Sale, referenceId, today, "FEFO/FIFO");
    }

    if (remainingToDeduct > 0) {
        if (product->getType() == "Perishable" || !batches.empty()) {
            throw ExpiredProductException("Insufficient non-expired stock for " + productId);
        }
        // Unbatched initial stock fallback for non-perishable items.
        totalCogs += static_cast<std::int64_t>(remainingToDeduct) * product->purchasePricePaise();
        tx.pendingMovements.emplace_back(generateId("MOV"), productId, "", -remainingToDeduct,
                                         MovementReason::Sale, referenceId, today, "Unbatched");
    }

    product->deductStock(qty);
    SaleDeductionResult result;
    result.totalCogsPaise = totalCogs;
    result.weightedCogsUnitCostPaise = totalCogs / static_cast<std::int64_t>(qty);
    return result;
}

void InventoryService::stageSaleRestore(InventoryTransaction& tx,
                                        const std::string& productId,
                                        int qty,
                                        std::int64_t unitCostPaise,
                                        const Date& today,
                                        const std::string& referenceId) {
    if (qty <= 0) {
        throw InvalidQuantityException("Restore quantity must be positive");
    }
    auto product = loadProductIntoTx(tx, productId);
    auto& batches = loadBatchesIntoTx(tx, productId);
    product->addStock(qty);

    std::optional<Date> exp;
    if (const auto* pp = dynamic_cast<const PerishableProduct*>(product.get())) {
        exp = today.addDays(pp->defaultShelfLifeDays());
    }
    Batch restoreBatch(generateId("BAT"), productId, today, exp, qty, qty,
                       unitCostPaise >= 0 ? unitCostPaise : product->purchasePricePaise());
    batches.push_back(restoreBatch);
    tx.pendingMovements.emplace_back(generateId("MOV"), productId, restoreBatch.batchId(), qty,
                                     MovementReason::SaleCancelRestore, referenceId, today,
                                     "Order cancel restore");
}

void InventoryService::commitTransaction(InventoryTransaction& tx) {
    if (tx.preCommitHook) {
        tx.preCommitHook();
    }

    std::vector<std::shared_ptr<Product>> backupProducts;
    std::vector<Batch> backupBatches;
    backupProducts.reserve(tx.products.size());
    for (const auto& kv : tx.products) {
        if (auto orig = productRepo_->findById(kv.first)) {
            backupProducts.push_back(*orig);
        }
    }
    for (const auto& kv : tx.batchesByProduct) {
        for (const auto& b : batchRepo_->findByProductId(kv.first)) {
            backupBatches.push_back(b);
        }
    }

    std::vector<std::shared_ptr<Product>> toSaveProducts;
    for (const auto& kv : tx.products) {
        toSaveProducts.push_back(kv.second);
    }
    std::vector<Batch> toSaveBatches;
    for (const auto& kv : tx.batchesByProduct) {
        for (const auto& b : kv.second) {
            toSaveBatches.push_back(b);
        }
    }

    try {
        if (!toSaveProducts.empty()) {
            productRepo_->saveAll(toSaveProducts);
        }
        if (!toSaveBatches.empty()) {
            batchRepo_->saveAll(toSaveBatches);
        }
        if (!tx.pendingMovements.empty()) {
            movementRepo_->saveAll(tx.pendingMovements);
        }
    } catch (...) {
        if (!backupProducts.empty()) {
            productRepo_->saveAll(backupProducts);
        }
        if (!backupBatches.empty()) {
            batchRepo_->saveAll(backupBatches);
        }
        throw;
    }
}

SaleDeductionResult InventoryService::deductForSale(const std::string& productId,
                                                    int qty,
                                                    const Date& today,
                                                    const std::string& referenceId) {
    if (checker_) checker_->requirePermission(ServiceAction::CreateSalesOrder);
    auto tx = beginTransaction();
    auto res = stageSaleDeduction(tx, productId, qty, today, referenceId);
    commitTransaction(tx);
    return res;
}

void InventoryService::recordDamaged(const std::string& productId,
                                     int qty,
                                     const Date& date,
                                     const std::string& notes) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageInventory);
    if (qty <= 0) {
        throw InvalidQuantityException("Damaged quantity must be positive");
    }
    auto tx = beginTransaction();
    auto product = loadProductIntoTx(tx, productId);
    if (qty > product->quantity()) {
        throw InsufficientStockException("Cannot record damaged stock exceeding on-hand quantity");
    }
    auto& batches = loadBatchesIntoTx(tx, productId);
    int rem = qty;
    for (auto& batch : batches) {
        if (rem == 0) break;
        if (batch.remainingQty() == 0) continue;
        const int take = std::min(rem, batch.remainingQty());
        batch.deduct(take);
        rem -= take;
        tx.pendingMovements.emplace_back(generateId("MOV"), productId, batch.batchId(), -take,
                                         MovementReason::Damaged, "", date, notes);
    }
    if (rem > 0) {
        tx.pendingMovements.emplace_back(generateId("MOV"), productId, "", -rem,
                                         MovementReason::Damaged, "", date, notes);
    }
    product->deductStock(qty);
    commitTransaction(tx);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "DAMAGED_STOCK",
                       productId, "Qty: -" + std::to_string(qty));
    }
}

void InventoryService::recordReturn(const std::string& productId,
                                    int qty,
                                    const Date& date,
                                    const std::string& referenceId,
                                    const std::string& notes) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageInventory);
    if (qty <= 0) {
        throw InvalidQuantityException("Return quantity must be positive");
    }
    auto tx = beginTransaction();
    auto product = loadProductIntoTx(tx, productId);
    product->addStock(qty);
    auto& batches = loadBatchesIntoTx(tx, productId);
    std::optional<Date> exp;
    if (const auto* pp = dynamic_cast<const PerishableProduct*>(product.get())) {
        exp = date.addDays(pp->defaultShelfLifeDays());
    }
    Batch retBatch(generateId("BAT"), productId, date, exp, qty, qty,
                   product->purchasePricePaise());
    batches.push_back(retBatch);
    tx.pendingMovements.emplace_back(generateId("MOV"), productId, retBatch.batchId(), qty,
                                     MovementReason::Returned, referenceId, date, notes);
    commitTransaction(tx);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "RETURN_STOCK",
                       productId, "Qty: +" + std::to_string(qty));
    }
}

std::vector<StockMovement> InventoryService::getMovementHistory(const std::string& productId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    return movementRepo_->findByProductId(productId);
}

std::vector<StockMovement> InventoryService::getAllMovements() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    return movementRepo_->findAll();
}

std::vector<Batch> InventoryService::getBatchesForProduct(const std::string& productId) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    return batchRepo_->findByProductId(productId);
}

std::vector<Batch> InventoryService::getAllBatches() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    return batchRepo_->findAll();
}

std::vector<std::shared_ptr<Product>> InventoryService::getLowStockProducts() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    std::vector<std::shared_ptr<Product>> out;
    for (const auto& p : productRepo_->findAll()) {
        if (p->isActive() && p->quantity() > 0 && p->quantity() <= p->minStockLevel()) {
            out.push_back(p);
        }
    }
    return out;
}

std::vector<std::shared_ptr<Product>> InventoryService::getOutOfStockProducts() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewInventory);
    std::vector<std::shared_ptr<Product>> out;
    for (const auto& p : productRepo_->findAll()) {
        if (p->isActive() && p->quantity() == 0) {
            out.push_back(p);
        }
    }
    return out;
}

bool InventoryService::hasTransactionHistory(const std::string& productId) const {
    return !batchRepo_->findByProductId(productId).empty() ||
           !movementRepo_->findByProductId(productId).empty();
}

}  // namespace sioms
