#include "sioms/domain/AuditEntry.h"

#include <utility>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

AuditEntry::AuditEntry(std::string entryId,
                       Date date,
                       std::string username,
                       std::string action,
                       std::string targetId,
                       std::string details)
    : entryId_(std::move(entryId)),
      date_(date),
      username_(std::move(username)),
      action_(std::move(action)),
      targetId_(std::move(targetId)),
      details_(std::move(details)) {
    if (entryId_.empty() || action_.empty()) {
        throw InvalidQuantityException("Audit entry ID and action cannot be empty");
    }
}

}  // namespace sioms
