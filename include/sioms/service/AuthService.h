#ifndef SIOMS_SERVICE_AUTH_SERVICE_H
#define SIOMS_SERVICE_AUTH_SERVICE_H

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/User.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Handles salted SHA-256 authentication, RBAC permission matrix, and user management.
 */
class AuthService : public IPermissionChecker {
public:
    /** @brief Constructs AuthService with injected user repository. */
    explicit AuthService(std::shared_ptr<IUserRepository> userRepo);

    /**
     * @brief Seeds default admin (admin / admin123, mustChangePassword=true) if users.csv is empty.
     */
    void seedDefaultAdminIfEmpty();

    /**
     * @brief Authenticates a user by username and password (R13).
     * @throws AuthenticationException if credentials are invalid or user inactive.
     */
    User login(const std::string& username, const std::string& password);

    /** @brief Ends the current session. */
    void logout();

    /** @brief Returns currently authenticated user, if any. */
    std::optional<User> currentUser() const { return currentUser_; }

    /** @copydoc IPermissionChecker::requirePermission */
    void requirePermission(ServiceAction action) const override;

    /** @copydoc IPermissionChecker::activeUsername */
    std::string activeUsername() const override;

    /** @brief Pure role-to-action authorization check. */
    static bool hasPermission(UserRole role, ServiceAction action);

    /** @brief Creates a new user with salted SHA-256 hash; rejects duplicate usernames (R2, R13). */
    User createUser(const std::string& username,
                    UserRole role,
                    const std::string& password,
                    bool mustChangePassword = false);

    /** @brief Changes password for the given user after verifying oldPassword. */
    void changePassword(const std::string& username,
                        const std::string& oldPassword,
                        const std::string& newPassword);

    /** @brief Admin-only password reset for another user. */
    void resetPassword(const std::string& targetUsername,
                       const std::string& newPassword,
                       bool forceChangeNextLogin = true);

    /** @brief Admin-only user deactivation. */
    void setUserActive(const std::string& username, bool active);

    /** @brief Lists all users (Admin only when logged in or enforced). */
    std::vector<User> listAllUsers() const;

private:
    std::shared_ptr<IUserRepository> userRepo_;
    std::optional<User> currentUser_;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_AUTH_SERVICE_H
