#ifndef SIOMS_DOMAIN_USER_H
#define SIOMS_DOMAIN_USER_H

#include <string>

namespace sioms {

/** @brief System access role controlling RBAC permissions. */
enum class UserRole {
    Administrator,
    SalesOperator
};

/**
 * @brief Authenticated system user storing salted SHA-256 credentials (never plaintext, R13).
 */
class User {
public:
    /** @brief Default constructor for repository containers. */
    User() = default;

    /**
     * @brief Constructs a validated User record.
     * @throws InvalidQuantityException if username, salt, or hash is empty.
     */
    User(std::string username,
         UserRole role,
         std::string salt,
         std::string passwordHash,
         bool mustChangePassword = false,
         bool active = true);

    /** @brief Returns unique username. */
    const std::string& username() const { return username_; }
    /** @brief Returns assigned role. */
    UserRole role() const { return role_; }
    /** @brief Returns hex salt. */
    const std::string& salt() const { return salt_; }
    /** @brief Returns salted SHA-256 password hash. */
    const std::string& passwordHash() const { return passwordHash_; }
    /** @brief Returns true if user must change password on next login. */
    bool mustChangePassword() const { return mustChangePassword_; }
    /** @brief Returns true if account is active. */
    bool isActive() const { return active_; }

    /** @brief Updates credentials after password change. */
    void updatePasswordHash(std::string newSalt, std::string newHash, bool clearForceFlag = true);
    /** @brief Sets account active/inactive flag. */
    void setActive(bool active) { active_ = active; }
    /** @brief Sets role. */
    void setRole(UserRole role) { role_ = role; }

    /** @brief Converts UserRole enum to canonical string. */
    static std::string roleToString(UserRole role);
    /** @brief Parses canonical string to UserRole. */
    static UserRole roleFromString(const std::string& s);

private:
    std::string username_;
    UserRole role_ = UserRole::SalesOperator;
    std::string salt_;
    std::string passwordHash_;
    bool mustChangePassword_ = false;
    bool active_ = true;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_USER_H
