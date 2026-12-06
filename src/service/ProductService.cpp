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

void ProductService::addProduct(const std::shared_ptr<Product>& product) {
    if (!product) {
        throw InvalidQuantityException("Cannot add null product");
    }
    if (repo_->exists(product->id())) {
        throw DuplicateIdException("Duplicate product ID: " + product->id());
    }
    repo_->save(product);
}

void ProductService::addProductsBatch(const std::vector<std::shared_ptr<Product>>& products) {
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
    if (!product) {
        throw InvalidQuantityException("Cannot update null product");
    }
    if (!repo_->exists(product->id())) {
        throw InvalidQuantityException("Product ID not found: " + product->id());
    }
    repo_->save(product);
}

bool ProductService::deactivateProduct(const std::string& id) {
    auto opt = repo_->findById(id);
    if (!opt.has_value()) {
        return false;
    }
    (*opt)->deactivate();
    repo_->save(*opt);
    return true;
}

bool ProductService::removeOrDeactivate(const std::string& id, bool hasTransactionHistory) {
    if (!repo_->exists(id)) {
        return false;
    }
    if (hasTransactionHistory) {
        return deactivateProduct(id);
    }
    return repo_->remove(id);
}

std::optional<std::shared_ptr<Product>> ProductService::find(const ProductId& id) const {
    return repo_->findById(id.value);
}

std::vector<std::shared_ptr<Product>> ProductService::find(const std::string& nameQuery) const {
    return repo_->searchByName(nameQuery);
}

std::optional<std::shared_ptr<Product>> ProductService::findById(const std::string& id) const {
    return repo_->findById(id);
}

std::vector<std::shared_ptr<Product>> ProductService::search(const std::string& nameQuery) const {
    return repo_->searchByName(nameQuery);
}

std::vector<std::shared_ptr<Product>> ProductService::search(const std::string& category,
                                                             bool activeOnly) const {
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
    auto all = repo_->findAll();
    std::sort(all.begin(), all.end(),
              [ascending](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
                  return ascending ? (*a < *b) : (*b < *a);
              });
    return all;
}

std::vector<std::shared_ptr<Product>> ProductService::listSortedByQuantity(bool ascending) const {
    auto all = repo_->findAll();
    std::sort(all.begin(), all.end(),
              [ascending](const std::shared_ptr<Product>& a, const std::shared_ptr<Product>& b) {
                  return ascending ? (a->quantity() < b->quantity())
                                   : (a->quantity() > b->quantity());
              });
    return all;
}

std::vector<std::shared_ptr<Product>> ProductService::listAll(bool activeOnly) const {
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
