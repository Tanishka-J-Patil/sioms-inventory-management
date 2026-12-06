#include "sioms/domain/Supplier.h"

#include <algorithm>
#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Supplier::Supplier(std::string id,
                   std::string company,
                   std::string contactPerson,
                   std::string phone,
                   std::string email,
                   std::string address,
                   std::vector<std::string> suppliedProductIds)
    : id_(std::move(id)),
      company_(std::move(company)),
      contactPerson_(std::move(contactPerson)),
      phone_(std::move(phone)),
      email_(std::move(email)),
      address_(std::move(address)),
      suppliedProductIds_(std::move(suppliedProductIds)) {
    if (id_.empty() || company_.empty()) {
        throw InvalidQuantityException("Supplier ID and company name must be non-empty");
    }
}

void Supplier::setCompany(const std::string& company) {
    if (company.empty()) {
        throw InvalidQuantityException("Supplier company name cannot be empty");
    }
    company_ = company;
}

void Supplier::addSuppliedProduct(const std::string& productId) {
    if (productId.empty()) {
        return;
    }
    if (!suppliesProduct(productId)) {
        suppliedProductIds_.push_back(productId);
    }
}

bool Supplier::suppliesProduct(const std::string& productId) const {
    return std::find(suppliedProductIds_.begin(), suppliedProductIds_.end(), productId) !=
           suppliedProductIds_.end();
}

}  // namespace sioms
