#include "sioms/service/SalesOrderService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

SalesOrderService::SalesOrderService(std::shared_ptr<ISalesOrderRepository> soRepo,
                                     std::shared_ptr<ICustomerRepository> customerRepo,
                                     std::shared_ptr<IProductRepository> productRepo,
                                     InventoryService& inventoryService)
    : soRepo_(std::move(soRepo)),
      customerRepo_(std::move(customerRepo)),
      productRepo_(std::move(productRepo)),
      inventoryService_(inventoryService) {}

SalesOrder SalesOrderService::createOrder(const std::string& orderId,
                                          const std::string& customerId,
                                          const std::string& createdByUser,
                                          const std::vector<OrderItem>& items,
                                          const Date& createdDate) {
    if (soRepo_->exists(orderId)) {
        throw DuplicateIdException("Duplicate sales order ID: " + orderId);
    }
    if (!customerRepo_->exists(customerId)) {
        throw InvalidQuantityException("Customer ID not found: " + customerId);
    }
    if (items.empty()) {
        throw InvalidQuantityException("Sales order must contain at least one item");
    }
    for (const auto& item : items) {
        if (!productRepo_->exists(item.productId())) {
            throw InvalidQuantityException("Product ID not found: " + item.productId());
        }
    }
    SalesOrder so(orderId, customerId, createdByUser, createdDate, SalesOrderStatus::Draft, items);
    soRepo_->save(so);
    return so;
}

SalesOrder SalesOrderService::confirmOrder(const std::string& orderId,
                                           const Date& today,
                                           std::function<void()> preCommitHook) {
    auto opt = soRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Sales order not found: " + orderId);
    }
    SalesOrder soCopy = *opt;
    soCopy.markConfirmed();

    auto tx = inventoryService_.beginTransaction();
    for (auto& item : soCopy.mutableItems()) {
        const auto ded = inventoryService_.stageSaleDeduction(
            tx, item.productId(), item.quantity(), today, soCopy.orderId());
        item.setCogsSnapshot(ded.weightedCogsUnitCostPaise, ded.totalCogsPaise);
    }
    tx.preCommitHook = std::move(preCommitHook);
    inventoryService_.commitTransaction(tx);

    soRepo_->save(soCopy);
    return soCopy;
}

SalesOrder SalesOrderService::cancelOrder(const std::string& orderId, const Date& today) {
    auto opt = soRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Sales order not found: " + orderId);
    }
    SalesOrder soCopy = *opt;
    const bool wasConfirmed = (soCopy.status() == SalesOrderStatus::Confirmed);
    soCopy.markCancelled();

    if (wasConfirmed) {
        auto tx = inventoryService_.beginTransaction();
        for (const auto& item : soCopy.items()) {
            inventoryService_.stageSaleRestore(tx, item.productId(), item.quantity(),
                                               item.cogsUnitCostPaise(), today, soCopy.orderId());
        }
        inventoryService_.commitTransaction(tx);
    }

    soRepo_->save(soCopy);
    return soCopy;
}

SalesOrder SalesOrderService::markCompleted(const std::string& orderId) {
    auto opt = soRepo_->findById(orderId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Sales order not found: " + orderId);
    }
    SalesOrder soCopy = *opt;
    soCopy.markCompleted();
    soRepo_->save(soCopy);
    return soCopy;
}

std::optional<SalesOrder> SalesOrderService::findById(const std::string& orderId) const {
    return soRepo_->findById(orderId);
}

std::vector<SalesOrder> SalesOrderService::getOrdersByCustomer(
    const std::string& customerId) const {
    return soRepo_->findByCustomerId(customerId);
}

std::vector<SalesOrder> SalesOrderService::getOrdersByUser(const std::string& username) const {
    return soRepo_->findByCreator(username);
}

std::vector<SalesOrder> SalesOrderService::listAll() const {
    return soRepo_->findAll();
}

bool SalesOrderService::referencesProduct(const std::string& productId) const {
    for (const auto& so : soRepo_->findAll()) {
        for (const auto& item : so.items()) {
            if (item.productId() == productId) {
                return true;
            }
        }
    }
    return false;
}

}  // namespace sioms
