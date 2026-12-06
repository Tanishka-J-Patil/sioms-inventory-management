#include "sioms/service/AuditService.h"

#include <iomanip>
#include <sstream>
#include <utility>

namespace sioms {

AuditService::AuditService(std::shared_ptr<IAuditRepository> repo) : repo_(std::move(repo)) {}

void AuditService::setPermissionChecker(std::shared_ptr<IPermissionChecker> checker) {
    checker_ = std::move(checker);
}

void AuditService::record(const std::string& username,
                          const std::string& action,
                          const std::string& targetId,
                          const std::string& details,
                          const Date& date) {
    std::ostringstream oss;
    oss << "AUD-" << std::setw(6) << std::setfill('0') << (repo_->count() + 1);
    const std::string actor = username.empty() ? "system" : username;
    repo_->save(AuditEntry(oss.str(), date, actor, action, targetId, details));
}

std::vector<AuditEntry> AuditService::listAll() const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewAuditLog);
    }
    return repo_->findAll();
}

std::vector<AuditEntry> AuditService::findByUsername(const std::string& username) const {
    if (checker_) {
        checker_->requirePermission(ServiceAction::ViewAuditLog);
    }
    return repo_->findByUsername(username);
}

}  // namespace sioms
