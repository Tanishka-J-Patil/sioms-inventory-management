#include "sioms/ui/UserMenu.h"

namespace sioms {

UserMenu::UserMenu(ConsoleIO& io, AuthService& authService, AuditService& auditService)
    : io_(io), authService_(authService), auditService_(auditService) {}

void UserMenu::run() {
    while (true) {
        io_.printBanner("USER MANAGEMENT & AUDIT");
        io_.printMenuOptions({
            "Create User",
            "Reset User Password",
            "Activate / Deactivate User",
            "List All Users",
            "View Audit Log",
            "Back"
        });
        auto choice = io_.readInt("Select option: ", 1, 6);
        if (!choice.has_value() || *choice == 6) {
            return;
        }
        try {
            switch (*choice) {
                case 1: handleAddUser(); break;
                case 2: handleResetPassword(); break;
                case 3: handleToggleActive(); break;
                case 4: handleListUsers(); break;
                case 5: handleViewAudit(); break;
                default: break;
            }
        } catch (const std::exception& ex) {
            io_.printError(ex.what());
        }
    }
}

void UserMenu::handleAddUser() {
    auto username = io_.readLine("Username: ");
    auto roleChoice = io_.readInt("Role (1=Administrator, 2=SalesOperator): ", 1, 2);
    auto pass = io_.readLine("Initial Password: ");
    if (!username || !roleChoice || !pass) return;
    const UserRole role = (*roleChoice == 1) ? UserRole::Administrator : UserRole::SalesOperator;
    authService_.createUser(*username, role, *pass, false);
    auditService_.record(authService_.activeUsername(), "CREATE_USER", *username,
                         User::roleToString(role));
    io_.printSuccess("User created: " + *username);
}

void UserMenu::handleResetPassword() {
    auto username = io_.readLine("Target Username: ");
    auto newPass = io_.readLine("New Temporary Password: ");
    if (!username || !newPass) return;
    authService_.resetPassword(*username, *newPass, true);
    auditService_.record(authService_.activeUsername(), "RESET_PASSWORD", *username, "");
    io_.printSuccess("Password reset for " + *username);
}

void UserMenu::handleToggleActive() {
    auto username = io_.readLine("Target Username: ");
    auto act = io_.readInt("Status (1=Activate, 0=Deactivate): ", 0, 1);
    if (!username || !act) return;
    authService_.setUserActive(*username, *act == 1);
    auditService_.record(authService_.activeUsername(),
                         (*act == 1) ? "ACTIVATE_USER" : "DEACTIVATE_USER", *username, "");
    io_.printSuccess("Updated user status for " + *username);
}

void UserMenu::handleListUsers() {
    for (const auto& u : authService_.listAllUsers()) {
        io_.println(u.username() + " | " + User::roleToString(u.role()) + " | " +
                    (u.isActive() ? "Active" : "Inactive") +
                    (u.mustChangePassword() ? " [ForceChange]" : ""));
    }
}

void UserMenu::handleViewAudit() {
    const auto entries = auditService_.listAll();
    if (entries.empty()) {
        io_.println("Audit log is empty.");
        return;
    }
    for (const auto& e : entries) {
        io_.println(e.entryId() + " | " + e.date().toString() + " | " + e.username() + " | " +
                    e.action() + " | " + e.targetId() + " | " + e.details());
    }
}

}  // namespace sioms
