#ifndef SIOMS_SERVICE_CUSTOMER_SERVICE_H
#define SIOMS_SERVICE_CUSTOMER_SERVICE_H

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Customer.h"
#include "sioms/repository/IRepository.h"

namespace sioms {

/**
 * @brief Business service for customer registration, update, and search.
 */
class CustomerService {
public:
    /** @brief Constructs CustomerService with injected repository. */
    explicit CustomerService(std::shared_ptr<ICustomerRepository> repo);

    /**
     * @brief Registers a new customer, rejecting duplicate IDs (R2).
     * @throws DuplicateIdException if customer ID already exists.
     */
    void addCustomer(const Customer& customer);

    /** @brief Updates an existing customer. */
    void updateCustomer(const Customer& customer);

    /** @brief Finds a customer by ID. */
    std::optional<Customer> findById(const std::string& id) const;

    /** @brief Searches customers by name or phone substring. */
    std::vector<Customer> searchByName(const std::string& query) const;

    /** @brief Lists all customers. */
    std::vector<Customer> listAll() const;

private:
    std::shared_ptr<ICustomerRepository> repo_;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_CUSTOMER_SERVICE_H
