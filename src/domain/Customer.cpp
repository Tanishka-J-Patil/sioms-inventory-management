#include "sioms/domain/Customer.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Customer::Customer(std::string id,
                   std::string name,
                   std::string phone,
                   std::string email,
                   std::string address)
    : id_(std::move(id)),
      name_(std::move(name)),
      phone_(std::move(phone)),
      email_(std::move(email)),
      address_(std::move(address)) {
    if (id_.empty() || name_.empty()) {
        throw InvalidQuantityException("Customer ID and name must be non-empty");
    }
}

void Customer::setName(const std::string& name) {
    if (name.empty()) {
        throw InvalidQuantityException("Customer name cannot be empty");
    }
    name_ = name;
}

}  // namespace sioms
