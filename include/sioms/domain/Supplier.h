#ifndef SIOMS_DOMAIN_SUPPLIER_H
#define SIOMS_DOMAIN_SUPPLIER_H

#include <string>
#include <vector>

namespace sioms {

/**
 * @brief Represents a vendor supplying one or more products by product ID (aggregation).
 */
class Supplier {
public:
    /** @brief Default constructor for container/repository use. */
    Supplier() = default;

    /**
     * @brief Constructs a validated Supplier entity.
     * @throws InvalidQuantityException if id or company is empty.
     */
    Supplier(std::string id,
             std::string company,
             std::string contactPerson,
             std::string phone,
             std::string email,
             std::string address,
             std::vector<std::string> suppliedProductIds = {});

    /** @brief Returns supplier ID. */
    const std::string& id() const { return id_; }
    /** @brief Returns supplier company name. */
    const std::string& company() const { return company_; }
    /** @brief Returns contact person name. */
    const std::string& contactPerson() const { return contactPerson_; }
    /** @brief Returns phone number. */
    const std::string& phone() const { return phone_; }
    /** @brief Returns email address. */
    const std::string& email() const { return email_; }
    /** @brief Returns physical address. */
    const std::string& address() const { return address_; }
    /** @brief Returns aggregated product IDs supplied by this vendor. */
    const std::vector<std::string>& suppliedProductIds() const { return suppliedProductIds_; }

    /** @brief Updates company name (must be non-empty). */
    void setCompany(const std::string& company);
    /** @brief Updates contact person name. */
    void setContactPerson(const std::string& person) { contactPerson_ = person; }
    /** @brief Updates phone number. */
    void setPhone(const std::string& phone) { phone_ = phone; }
    /** @brief Updates email address. */
    void setEmail(const std::string& email) { email_ = email; }
    /** @brief Updates address. */
    void setAddress(const std::string& address) { address_ = address; }

    /** @brief Links a product ID if not already linked. */
    void addSuppliedProduct(const std::string& productId);
    /** @brief Checks whether the supplier offers the given product ID. */
    bool suppliesProduct(const std::string& productId) const;

private:
    std::string id_;
    std::string company_;
    std::string contactPerson_;
    std::string phone_;
    std::string email_;
    std::string address_;
    std::vector<std::string> suppliedProductIds_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_SUPPLIER_H
