#ifndef SIOMS_SERVICE_AUDIT_SERVICE_H
#define SIOMS_SERVICE_AUDIT_SERVICE_H

#include <memory>
#include <string>
#include <vector>

#include "sioms/domain/AuditEntry.h"
#include "sioms/domain/Date.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Records and queries user activity audit trails across all services.
 */
class AuditService {
public:
    /** @brief Constructs AuditService with injected audit repository. */
    explicit AuditService(std::shared_ptr<IAuditRepository> repo);

    /** @brief Attaches optional permission checker for querying audit log. */
    void setPermissionChecker(std::shared_ptr<IPermissionChecker> checker);

    /** @brief Appends a new audit event. */
    void record(const std::string& username,
                const std::string& action,
                const std::string& targetId,
                const std::string& details,
                const Date& date = Date::today());

    /** @brief Returns all audit log entries (requires ViewAuditLog when checker attached). */
    std::vector<AuditEntry> listAll() const;

    /** @brief Returns audit entries for a specific username. */
    std::vector<AuditEntry> findByUsername(const std::string& username) const;

private:
    std::shared_ptr<IAuditRepository> repo_;
    std::shared_ptr<IPermissionChecker> checker_;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_AUDIT_SERVICE_H
