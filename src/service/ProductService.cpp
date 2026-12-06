#include "sioms/service/ProductService.h"

#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

namespace {

std::string toLowerCopy(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

}  // namespace

ProductService::ProductService(std::shared_ptr<IProductRepository> repo) : repo_(std::move(repo)) {}

void ProductService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                      AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

void ProductService::addProduct(const std::shared_ptr<Product>& product) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageProducts);
    if (!product) {
        throw InvalidQuantityException("Cannot add null product");
    }
    if (repo_->exists(product->id())) {
        throw DuplicateIdException("Duplicate product ID: " + product->id());
    }
    repo_->save(product);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "ADD_PRODUCT",
                       product->id(), product->name());
    }
}

void ProductService::addProductsBatch(const std::vector<std::shared_ptr<Product>>& products) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageProducts);
    std::unordered_set<std::string> batchIds;
    for (const auto& p : products) {
        if (!p) {
            throw InvalidQuantityException("Cannot add null product in batch");
        }
        if (repo_->exists(p->id()) || !batchIds.insert(p->id()).second) {
            throw DuplicateIdException("Duplicate product ID in batch: " + p->id());
        }
    }
    repo_->saveAll(products);
}

void ProductService::updateProduct(const std::shared_ptr<Product>& product) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageProducts);
    if (!product) {
        throw InvalidQuantityException("Cannot update null product");
    }
    if (!repo_->exists(product->id())) {
        throw InvalidQuantityException("Product ID not found: " + product->id());
    }
    repo_->save(product);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "UPDATE_PRODUCT",
                       product->id(), product->name());
    }
}

bool ProductService::deactivateProduct(const std::string& id) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageProducts);
    auto opt = repo_->findById(id);
    if (!opt.has_value()) {
        return false;
    }
    (*opt)->deactivate();
    repo_->save(*opt);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "DEACTIVATE_PRODUCT", id,
                       (*opt)->name());
    }
    return true;
}

bool ProductService::removeOrDeactivate(const std::string& id, bool hasTransactionHistory) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageProducts);
    if (!repo_->exists(id)) {
        return false;
    }
    if (hasTransactionHistory) {
        return deactivateProduct(id);
    }
    const bool removed = repo_->remove(id);
    if (removed && audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "DELETE_PRODUCT", id, "");
    }
    return removed;
}

std::optional<std::shared_ptr<Product>> ProductService::find(const ProductId& id) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    return repo_->findById(id.value);
}

std::vector<std::shared_ptr<Product>> ProductService::find(const std::string& nameQuery) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    return repo_->searchByName(nameQuery);
}

std::optional<std::shared_ptr<Product>> ProductService::findById(const std::string& id) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    return repo_->findById(id);
}

std::vector<std::shared_ptr<Product>> ProductService::search(const std::string& nameQuery) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    return repo_->searchByName(nameQuery);
}

std::vector<std::shared_ptr<Product>> ProductService::search(const std::string& category,
                                                             bool activeOnly) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    const std::string target = toLowerCopy(category);
    std::vector<std::shared_ptr<Product>> results;
    for (const auto& p : repo_->findAll()) {
        if (activeOnly && !p->isActive()) {
            continue;
        }
        if (toLowerCopy(p->category()) == target) {
            results.push_back(p);
        }
    }
    return results;
}

std::vector<std::shared_ptr<Product>> ProductService::search(std::int64_t minPricePaise,
                                                             std::int64_t maxPricePaise) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    if (minPricePaise < 0 || maxPricePaise < minPricePaise) {
        throw InvalidQuantityException("Invalid price range for product search");
    }
    std::vector<std::shared_ptr<Product>> results;
    for (const auto& p : repo_->findAll()) {
        if (p->sellingPricePaise() >= minPricePaise && p->sellingPricePaise() <= maxPricePaise) {
            results.push_back(p);
        }
    }
    return results;
}

std::vector<std::shared_ptr<Product>> ProductService::listSortedByPrice(bool ascending) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    auto all = repo_->findAll();
    std::sort(all.begin(), all.end(),
              [ascending](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
                  return ascending ? (*a < *b) : (*b < *a);
              });
    return all;
}

std::vector<std::shared_ptr<Product>> ProductService::listSortedByQuantity(bool ascending) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    auto all = repo_->findAll();
    std::sort(all.begin(), all.end(),
              [ascending](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
                  return ascending ? (a->quantity() < b->quantity())
                                   : (a->quantity() > b->quantity());
              });
    return all;
}

std::vector<std::shared_ptr<Product>> ProductService::listAll(bool activeOnly) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewProducts);
    auto all = repo_->findAll();
    if (!activeOnly) {
        return all;
    }
    all.erase(std::remove_if(all.begin(), all.end(),
                             [](const std::shared_ptr<Product>& p) { return !p->isActive(); }),
              all.end());
    return all;
}

}  // namespace sioms
