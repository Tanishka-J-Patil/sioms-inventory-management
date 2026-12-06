#include "sioms/web/WebAuth.h"

#include <iomanip>
#include <random>
#include <sstream>
#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {
namespace web {

void WebPermissionContext::setActiveAuth(std::shared_ptr<AuthService> auth) {
    activeAuth_ = std::move(auth);
}

void WebPermissionContext::clear() {
    activeAuth_.reset();
}

void WebPermissionContext::requirePermission(ServiceAction action) const {
    if (!activeAuth_) {
        throw AuthenticationException("Authentication required");
    }
    activeAuth_->requirePermission(action);
}

std::string WebPermissionContext::activeUsername() const {
    return activeAuth_ ? activeAuth_->activeUsername() : "system";
}

ScopedAuthBinding::ScopedAuthBinding(WebPermissionContext& ctx,
                                     std::shared_ptr<AuthService> sessionAuth)
    : ctx_(ctx) {
    ctx_.setActiveAuth(std::move(sessionAuth));
}

ScopedAuthBinding::~ScopedAuthBinding() {
    ctx_.clear();
}

WebSessionManager::WebSessionManager(std::shared_ptr<IUserRepository> userRepo)
    : userRepo_(std::move(userRepo)) {}

std::pair<std::string, User> WebSessionManager::createSession(const std::string& username,
                                                              const std::string& password) {
    auto sessionAuth = std::make_shared<AuthService>(userRepo_);
    User user = sessionAuth->login(username, password);
    const std::string token = generateToken();
    sessions_[token] = std::move(sessionAuth);
    return {token, user};
}

std::shared_ptr<AuthService> WebSessionManager::resolveSession(const std::string& authHeader) {
    const std::string token = extractToken(authHeader);
    if (token.empty()) {
        throw AuthenticationException("Missing Authorization Bearer token");
    }
    const auto it = sessions_.find(token);
    if (it == sessions_.end()) {
        throw AuthenticationException("Invalid or expired session token");
    }
    const auto cur = it->second->currentUser();
    if (!cur.has_value()) {
        sessions_.erase(it);
        throw AuthenticationException("Session is no longer active");
    }
    const auto persisted = userRepo_->findById(cur->username());
    if (!persisted.has_value() || !persisted->isActive()) {
        sessions_.erase(it);
        throw AuthenticationException("User account is deactivated");
    }
    return it->second;
}

bool WebSessionManager::removeSession(const std::string& authHeader) {
    const std::string token = extractToken(authHeader);
    if (token.empty()) {
        return false;
    }
    const auto it = sessions_.find(token);
    if (it == sessions_.end()) {
        return false;
    }
    it->second->logout();
    sessions_.erase(it);
    return true;
}

std::string WebSessionManager::extractToken(const std::string& authHeader) {
    const std::string prefix = "Bearer ";
    if (authHeader.rfind(prefix, 0) == 0) {
        return authHeader.substr(prefix.size());
    }
    return authHeader;
}

std::string WebSessionManager::generateToken() {
    std::random_device rd;
    std::mt19937_64 rng(rd());
    std::uniform_int_distribution<unsigned int> dist(0, 255);
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 32; ++i) {
        oss << std::setw(2) << dist(rng);
    }
    return oss.str();
}

}  // namespace web
}  // namespace sioms
