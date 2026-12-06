#ifndef SIOMS_UI_USER_MENU_H
#define SIOMS_UI_USER_MENU_H

#include "sioms/service/AuditService.h"
#include "sioms/service/AuthService.h"
#include "sioms/ui/ConsoleIO.h"

namespace sioms {

/**
 * @brief Console submenu for Administrator User Management and Audit Log viewing.
 */
class UserMenu {
public:
    /** @brief Constructs UserMenu. */
    UserMenu(ConsoleIO& io, AuthService& authService, AuditService& auditService);

    /** @brief Runs user management menu loop. */
    void run();

private:
    ConsoleIO& io_;
    AuthService& authService_;
    AuditService& auditService_;

    void handleAddUser();
    void handleResetPassword();
    void handleToggleActive();
    void handleListUsers();
    void handleViewAudit();
};

}  // namespace sioms

#endif  // SIOMS_UI_USER_MENU_H
