#include "sioms/service/CustomerService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

CustomerService::CustomerService(std::shared_ptr<ICustomerRepository> repo)
    : repo_(std::move(repo)) {}

void CustomerService::addCustomer(const Customer& customer) {
    if (repo_->exists(customer.id())) {
        throw DuplicateIdException("Duplicate customer ID: " + customer.id());
    }
    repo_->save(customer);
}

void CustomerService::updateCustomer(const Customer& customer) {
    if (!repo_->exists(customer.id())) {
        throw InvalidQuantityException("Customer ID not found: " + customer.id());
    }
    repo_->save(customer);
}

std::optional<Customer> CustomerService::findById(const std::string& id) const {
    return repo_->findById(id);
}

std::vector<Customer> CustomerService::searchByName(const std::string& query) const {
    return repo_->searchByName(query);
}

std::vector<Customer> CustomerService::listAll() const {
    return repo_->findAll();
}

}  // namespace sioms
