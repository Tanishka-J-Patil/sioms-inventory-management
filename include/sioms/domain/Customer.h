#ifndef SIOMS_DOMAIN_CUSTOMER_H
#define SIOMS_DOMAIN_CUSTOMER_H

#include <string>

namespace sioms {

/**
 * @brief Represents a retail or wholesale customer placing sales orders.
 */
class Customer {
public:
    /** @brief Default constructor for repository containers. */
    Customer() = default;

    /**
     * @brief Constructs a validated Customer entity.
     * @throws InvalidQuantityException if id or name is empty.
     */
    Customer(std::string id,
             std::string name,
             std::string phone,
             std::string email,
             std::string address);

    /** @brief Returns unique customer ID. */
    const std::string& id() const { return id_; }
    /** @brief Returns customer full or business name. */
    const std::string& name() const { return name_; }
    /** @brief Returns contact phone number. */
    const std::string& phone() const { return phone_; }
    /** @brief Returns contact email address. */
    const std::string& email() const { return email_; }
    /** @brief Returns customer address. */
    const std::string& address() const { return address_; }

    /** @brief Updates customer name (must be non-empty). */
    void setName(const std::string& name);
    /** @brief Updates phone number. */
    void setPhone(const std::string& phone) { phone_ = phone; }
    /** @brief Updates email address. */
    void setEmail(const std::string& email) { email_ = email; }
    /** @brief Updates address. */
    void setAddress(const std::string& address) { address_ = address; }

private:
    std::string id_;
    std::string name_;
    std::string phone_;
    std::string email_;
    std::string address_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_CUSTOMER_H
