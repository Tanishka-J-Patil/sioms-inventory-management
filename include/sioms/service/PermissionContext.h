#ifndef SIOMS_SERVICE_PERMISSION_CONTEXT_H
#define SIOMS_SERVICE_PERMISSION_CONTEXT_H

#include <string>

namespace sioms {

/**
 * @brief Enumerates every protected business action across all SIOMS services.
 */
enum class ServiceAction {
    ViewProducts,
    ManageProducts,
    ViewSuppliers,
    ManageSuppliers,
    ViewCustomers,
    ManageCustomers,
    ViewInventory,
    ManageInventory,
    ManagePurchaseOrders,
    CreateSalesOrder,
    ViewAllSalesOrders,
    ViewOwnSalesOrders,
    ManageBilling,
    ViewAlerts,
    ViewFullReports,
    ViewOwnReports,
    ManageUsers,
    ViewAuditLog
};

/**
 * @brief Interface injected into services to enforce role-based access control at entry points.
 */
class IPermissionChecker {
public:
    /** @brief Virtual destructor. */
    virtual ~IPermissionChecker() = default;

    /**
     * @brief Verifies the currently authenticated user is authorized for the given action.
     * @throws AuthenticationException if no user is logged in.
     * @throws PermissionDeniedException if the user's role forbids the action.
     */
    virtual void requirePermission(ServiceAction action) const = 0;

    /** @brief Returns the active username (or "system" if none). */
    virtual std::string activeUsername() const = 0;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_PERMISSION_CONTEXT_H
