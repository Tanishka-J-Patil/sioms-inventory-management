#ifndef SIOMS_WEB_AUTH_H
#define SIOMS_WEB_AUTH_H

#include <memory>
#include <string>
#include <unordered_map>

#include "sioms/repository/IRepository.h"
#include "sioms/service/AuthService.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {
namespace web {

/**
 * @brief Request-scoped IPermissionChecker adapter forwarding checks to the active session's AuthService.
 */
class WebPermissionContext : public IPermissionChecker {
public:
    /** @brief Binds an authenticated AuthService for the current locked request scope. */
    void setActiveAuth(std::shared_ptr<AuthService> auth);

    /** @brief Clears the active session reference after request completion. */
    void clear();

    /** @copydoc IPermissionChecker::requirePermission */
    void requirePermission(ServiceAction action) const override;

    /** @copydoc IPermissionChecker::activeUsername */
    std::string activeUsername() const override;

private:
    std::shared_ptr<AuthService> activeAuth_;
};

/**
 * @brief RAII guard binding and clearing WebPermissionContext safely even if exceptions occur.
 */
class ScopedAuthBinding {
public:
    /** @brief Binds sessionAuth to ctx for the lifetime of this guard. */
    ScopedAuthBinding(WebPermissionContext& ctx, std::shared_ptr<AuthService> sessionAuth);
    /** @brief Clears binding on scope exit. */
    ~ScopedAuthBinding();

    ScopedAuthBinding(const ScopedAuthBinding&) = delete;
    ScopedAuthBinding& operator=(const ScopedAuthBinding&) = delete;

private:
    WebPermissionContext& ctx_;
};

/**
 * @brief Manages Bearer session tokens backed by per-session AuthService instances.
 */
class WebSessionManager {
public:
    /** @brief Constructs manager using the shared user repository. */
    explicit WebSessionManager(std::shared_ptr<IUserRepository> userRepo);

    /**
     * @brief Authenticates credentials via AuthService and issues a random Bearer token.
     * @throws AuthenticationException on invalid credentials or inactive user.
     */
    std::pair<std::string, User> createSession(const std::string& username,
                                               const std::string& password);

    /**
     * @brief Resolves a Bearer token (from "Bearer <tok>" or raw token) and verifies user is still active.
     * @throws AuthenticationException if missing, invalid, or deactivated.
     */
    std::shared_ptr<AuthService> resolveSession(const std::string& authHeader);

    /** @brief Invalidates a token on logout. Returns true if token existed. */
    bool removeSession(const std::string& authHeader);

    /** @brief Extracts raw token from an Authorization header value. */
    static std::string extractToken(const std::string& authHeader);

private:
    std::shared_ptr<IUserRepository> userRepo_;
    std::unordered_map<std::string, std::shared_ptr<AuthService>> sessions_;

    static std::string generateToken();
};

}  // namespace web
}  // namespace sioms

#endif  // SIOMS_WEB_AUTH_H
