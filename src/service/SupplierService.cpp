#include "sioms/service/SupplierService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

SupplierService::SupplierService(std::shared_ptr<ISupplierRepository> repo)
    : repo_(std::move(repo)) {}

void SupplierService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                       AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

void SupplierService::addSupplier(const Supplier& supplier) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageSuppliers);
    if (repo_->exists(supplier.id())) {
        throw DuplicateIdException("Duplicate supplier ID: " + supplier.id());
    }
    repo_->save(supplier);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "ADD_SUPPLIER",
                       supplier.id(), supplier.company());
    }
}

void SupplierService::updateSupplier(const Supplier& supplier) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageSuppliers);
    if (!repo_->exists(supplier.id())) {
        throw InvalidQuantityException("Supplier ID not found: " + supplier.id());
    }
    repo_->save(supplier);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "UPDATE_SUPPLIER",
                       supplier.id(), supplier.company());
    }
}

void SupplierService::linkSuppliedProduct(const std::string& supplierId,
                                          const std::string& productId) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageSuppliers);
    auto opt = repo_->findById(supplierId);
    if (!opt.has_value()) {
        throw InvalidQuantityException("Supplier ID not found: " + supplierId);
    }
    opt->addSuppliedProduct(productId);
    repo_->save(*opt);
}

std::optional<Supplier> SupplierService::findById(const std::string& id) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewSuppliers);
    return repo_->findById(id);
}

std::vector<Supplier> SupplierService::searchByName(const std::string& query) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewSuppliers);
    return repo_->searchByName(query);
}

std::vector<Supplier> SupplierService::listAll() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewSuppliers);
    return repo_->findAll();
}

}  // namespace sioms
