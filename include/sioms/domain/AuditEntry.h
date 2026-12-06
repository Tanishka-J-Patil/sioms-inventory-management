#ifndef SIOMS_DOMAIN_AUDIT_ENTRY_H
#define SIOMS_DOMAIN_AUDIT_ENTRY_H

#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Immutable audit trail entry recording who performed what action and when.
 */
class AuditEntry {
public:
    /** @brief Default constructor for repository containers. */
    AuditEntry() = default;

    /** @brief Constructs an AuditEntry. */
    AuditEntry(std::string entryId,
               Date date,
               std::string username,
               std::string action,
               std::string targetId,
               std::string details);

    /** @brief Returns unique entry ID. */
    const std::string& entryId() const { return entryId_; }
    /** @brief Returns entry date. */
    const Date& date() const { return date_; }
    /** @brief Returns acting username. */
    const std::string& username() const { return username_; }
    /** @brief Returns action name (e.g., ADD_PRODUCT, CONFIRM_SALE). */
    const std::string& action() const { return action_; }
    /** @brief Returns target entity ID. */
    const std::string& targetId() const { return targetId_; }
    /** @brief Returns descriptive details. */
    const std::string& details() const { return details_; }

private:
    std::string entryId_;
    Date date_;
    std::string username_;
    std::string action_;
    std::string targetId_;
    std::string details_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_AUDIT_ENTRY_H
