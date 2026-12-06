#include "sioms/domain/User.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

User::User(std::string username,
           UserRole role,
           std::string salt,
           std::string passwordHash,
           bool mustChangePassword,
           bool active)
    : username_(std::move(username)),
      role_(role),
      salt_(std::move(salt)),
      passwordHash_(std::move(passwordHash)),
      mustChangePassword_(mustChangePassword),
      active_(active) {
    if (username_.empty() || salt_.empty() || passwordHash_.empty()) {
        throw InvalidQuantityException("Username, salt, and password hash must be non-empty");
    }
}

void User::updatePasswordHash(std::string newSalt, std::string newHash, bool clearForceFlag) {
    if (newSalt.empty() || newHash.empty()) {
        throw InvalidQuantityException("New salt and password hash cannot be empty");
    }
    salt_ = std::move(newSalt);
    passwordHash_ = std::move(newHash);
    if (clearForceFlag) {
        mustChangePassword_ = false;
    }
}

std::string User::roleToString(UserRole role) {
    return (role == UserRole::Administrator) ? "Administrator" : "SalesOperator";
}

UserRole User::roleFromString(const std::string& s) {
    if (s == "Administrator") return UserRole::Administrator;
    if (s == "SalesOperator") return UserRole::SalesOperator;
    throw InvalidQuantityException("Unknown UserRole: " + s);
}

}  // namespace sioms
