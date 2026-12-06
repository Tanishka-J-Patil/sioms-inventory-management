#include "sioms/service/CustomerService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

CustomerService::CustomerService(std::shared_ptr<ICustomerRepository> repo)
    : repo_(std::move(repo)) {}

void CustomerService::attachGovernance(std::shared_ptr<IPermissionChecker> checker,
                                       AuditService* audit) {
    checker_ = std::move(checker);
    audit_ = audit;
}

void CustomerService::addCustomer(const Customer& customer) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageCustomers);
    if (repo_->exists(customer.id())) {
        throw DuplicateIdException("Duplicate customer ID: " + customer.id());
    }
    repo_->save(customer);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "ADD_CUSTOMER",
                       customer.id(), customer.name());
    }
}

void CustomerService::updateCustomer(const Customer& customer) {
    if (checker_) checker_->requirePermission(ServiceAction::ManageCustomers);
    if (!repo_->exists(customer.id())) {
        throw InvalidQuantityException("Customer ID not found: " + customer.id());
    }
    repo_->save(customer);
    if (audit_) {
        audit_->record(checker_ ? checker_->activeUsername() : "system", "UPDATE_CUSTOMER",
                       customer.id(), customer.name());
    }
}

std::optional<Customer> CustomerService::findById(const std::string& id) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewCustomers);
    return repo_->findById(id);
}

std::vector<Customer> CustomerService::searchByName(const std::string& query) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewCustomers);
    return repo_->searchByName(query);
}

std::vector<Customer> CustomerService::listAll() const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewCustomers);
    return repo_->findAll();
}

}  // namespace sioms
