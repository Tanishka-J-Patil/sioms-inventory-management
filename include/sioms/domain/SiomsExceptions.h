#ifndef SIOMS_DOMAIN_EXCEPTIONS_H
#define SIOMS_DOMAIN_EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace sioms {

/**
 * @brief Thrown when a quantity or monetary amount violates domain bounds (e.g. <= 0 or overpayment).
 */
class InvalidQuantityException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit InvalidQuantityException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when stock is insufficient to fulfill a deduction or sale.
 */
class InsufficientStockException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit InsufficientStockException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when attempting to register an entity with an already-existing ID.
 */
class DuplicateIdException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit DuplicateIdException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown on illegal order lifecycle transitions or double receipts/cancellations.
 */
class InvalidOrderStateException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit InvalidOrderStateException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when attempting to sell expired perishable stock.
 */
class ExpiredProductException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit ExpiredProductException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when login credentials are invalid or an account is inactive.
 */
class AuthenticationException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit AuthenticationException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when the current user lacks permission for a service action.
 */
class PermissionDeniedException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit PermissionDeniedException(const std::string& message) : std::runtime_error(message) {}
};

/**
 * @brief Thrown when CSV or storage persistence fails unexpectedly.
 */
class StorageException : public std::runtime_error {
public:
    /** @brief Constructs exception with descriptive message. */
    explicit StorageException(const std::string& message) : std::runtime_error(message) {}
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_EXCEPTIONS_H
