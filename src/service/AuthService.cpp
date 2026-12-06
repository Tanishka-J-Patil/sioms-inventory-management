#include "sioms/service/AuthService.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/util/Sha256.h"

namespace sioms {

AuthService::AuthService(std::shared_ptr<IUserRepository> userRepo)
    : userRepo_(std::move(userRepo)) {}

void AuthService::seedDefaultAdminIfEmpty() {
    if (userRepo_->count() > 0) {
        return;
    }
    const std::string salt = Sha256::generateSalt();
    const std::string hash = Sha256::hashPassword(salt, "admin123");
    userRepo_->save(User("admin", UserRole::Administrator, salt, hash, true, true));
}

User AuthService::login(const std::string& username, const std::string& password) {
    auto opt = userRepo_->findById(username);
    if (!opt.has_value()) {
        throw AuthenticationException("Invalid username or password");
    }
    if (!opt->isActive()) {
        throw AuthenticationException("User account is deactivated: " + username);
    }
    const std::string candidateHash = Sha256::hashPassword(opt->salt(), password);
    if (candidateHash != opt->passwordHash()) {
        throw AuthenticationException("Invalid username or password");
    }
    currentUser_ = *opt;
    return *opt;
}

void AuthService::logout() {
    currentUser_.reset();
}

void AuthService::requirePermission(ServiceAction action) const {
    if (!currentUser_.has_value()) {
        throw AuthenticationException("Authentication required for this operation");
    }
    if (!hasPermission(currentUser_->role(), action)) {
        throw PermissionDeniedException("Role " + User::roleToString(currentUser_->role()) +
                                        " is not permitted to perform this action");
    }
}

std::string AuthService::activeUsername() const {
    return currentUser_.has_value() ? currentUser_->username() : "system";
}

bool AuthService::hasPermission(UserRole role, ServiceAction action) {
    if (role == UserRole::Administrator) {
        return true;
    }
    switch (action) {
        case ServiceAction::ViewProducts:
        case ServiceAction::ViewCustomers:
        case ServiceAction::ManageCustomers:
        case ServiceAction::ViewInventory:
        case ServiceAction::CreateSalesOrder:
        case ServiceAction::ViewOwnSalesOrders:
        case ServiceAction::ManageBilling:
        case ServiceAction::ViewAlerts:
        case ServiceAction::ViewOwnReports:
            return true;
        case ServiceAction::ManageProducts:
        case ServiceAction::ViewSuppliers:
        case ServiceAction::ManageSuppliers:
        case ServiceAction::ManageInventory:
        case ServiceAction::ManagePurchaseOrders:
        case ServiceAction::ViewAllSalesOrders:
        case ServiceAction::ViewFullReports:
        case ServiceAction::ManageUsers:
        case ServiceAction::ViewAuditLog:
            return false;
    }
    return false;
}

User AuthService::createUser(const std::string& username,
                             UserRole role,
                             const std::string& password,
                             bool mustChangePassword) {
    if (currentUser_.has_value()) {
        requirePermission(ServiceAction::ManageUsers);
    }
    if (username.empty() || password.empty()) {
        throw InvalidQuantityException("Username and password cannot be empty");
    }
    if (userRepo_->exists(username)) {
        throw DuplicateIdException("Duplicate username: " + username);
    }
    const std::string salt = Sha256::generateSalt();
    const std::string hash = Sha256::hashPassword(salt, password);
    User user(username, role, salt, hash, mustChangePassword, true);
    userRepo_->save(user);
    return user;
}

void AuthService::changePassword(const std::string& username,
                                 const std::string& oldPassword,
                                 const std::string& newPassword) {
    if (newPassword.empty()) {
        throw InvalidQuantityException("New password cannot be empty");
    }
    auto opt = userRepo_->findById(username);
    if (!opt.has_value()) {
        throw AuthenticationException("User not found: " + username);
    }
    if (Sha256::hashPassword(opt->salt(), oldPassword) != opt->passwordHash()) {
        throw AuthenticationException("Current password is incorrect");
    }
    User updated = *opt;
    const std::string newSalt = Sha256::generateSalt();
    updated.updatePasswordHash(newSalt, Sha256::hashPassword(newSalt, newPassword), true);
    userRepo_->save(updated);
    if (currentUser_.has_value() && currentUser_->username() == username) {
        currentUser_ = updated;
    }
}

void AuthService::resetPassword(const std::string& targetUsername,
                                const std::string& newPassword,
                                bool forceChangeNextLogin) {
    requirePermission(ServiceAction::ManageUsers);
    if (newPassword.empty()) {
        throw InvalidQuantityException("New password cannot be empty");
    }
    auto opt = userRepo_->findById(targetUsername);
    if (!opt.has_value()) {
        throw InvalidQuantityException("User not found: " + targetUsername);
    }
    User updated = *opt;
    const std::string newSalt = Sha256::generateSalt();
    updated.updatePasswordHash(newSalt, Sha256::hashPassword(newSalt, newPassword),
                               !forceChangeNextLogin);
    userRepo_->save(updated);
}

void AuthService::setUserActive(const std::string& username, bool active) {
    requirePermission(ServiceAction::ManageUsers);
    if (currentUser_.has_value() && currentUser_->username() == username && !active) {
        throw InvalidOrderStateException("Cannot deactivate the currently logged-in user");
    }
    auto opt = userRepo_->findById(username);
    if (!opt.has_value()) {
        throw InvalidQuantityException("User not found: " + username);
    }
    User updated = *opt;
    updated.setActive(active);
    userRepo_->save(updated);
}

std::vector<User> AuthService::listAllUsers() const {
    if (currentUser_.has_value()) {
        requirePermission(ServiceAction::ManageUsers);
    }
    return userRepo_->findAll();
}

}  // namespace sioms
