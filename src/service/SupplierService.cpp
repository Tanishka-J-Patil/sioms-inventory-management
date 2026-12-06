#include "sioms/service/SupplierService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

SupplierService::SupplierService(std::shared_ptr<ISupplierRepository> repo)
    : repo_(std::move(repo)) {}

void SupplierService::addSupplier(const Supplier& supplier) {
    if (repo_->exists(supplier.id())) {
        throw DuplicateIdException("Duplicate supplier ID: " + supplier.id());
    }
    repo_->save(supplier);
}

void SupplierService::updateSupplier(const Supplier& supplier) {
    if (!repo_->exists(supplier.id())) {
        throw InvalidQuantityException("Supplier ID not found: " + supplier.id());
    }
    repo_->save(supplier);
}

void SupplierService::linkSuppliedProduct(const std::string& supplierId,
                                          const std::string& productId) {
    auto opt = repo_->findById(supplierId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Supplier ID not found: " + supplierId);
    }
    opt->addSuppliedProduct(productId);
    repo_->save(*opt);
}

std::optional<Supplier> SupplierService::findById(const std::string& id) const {
    return repo_->findById(id);
}

std::vector<Supplier> SupplierService::searchByName(const std::string& query) const {
    return repo_->searchByName(query);
}

std::vector<Supplier> SupplierService::listAll() const {
    return repo_->findAll();
}

}  // namespace sioms
