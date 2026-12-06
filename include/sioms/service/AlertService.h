#ifndef SIOMS_SERVICE_ALERT_SERVICE_H
#define SIOMS_SERVICE_ALERT_SERVICE_H

#include <memory>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/repository/IRepository.h"
#include "sioms/service/PermissionContext.h"

namespace sioms {

/**
 * @brief Configurable threshold parameters for rule-based stock alerts.
 */
struct AlertConfig {
    int expiryWarningDays = 7;
    int highStockMultiplier = 3;
    int targetStockMultiplier = 2;
};

/**
 * @brief Category of rule-based inventory alert.
 */
enum class AlertType {
    OutOfStock,
    LowStock,
    Expired,
    ExpiringSoon,
    UnusuallyHighStock
};

/**
 * @brief Actionable alert record with replenishment suggestion.
 */
struct StockAlert {
    AlertType type;
    std::string productId;
    std::string productName;
    int currentQty = 0;
    int minStockLevel = 0;
    int suggestedReplenishment = 0;
    std::string details;
};

/**
 * @brief Rule-based alert engine detecting stockouts, low stock, expiry, and overstock.
 */
class AlertService {
public:
    /** @brief Constructs AlertService with product and batch repositories. */
    AlertService(std::shared_ptr<IProductRepository> productRepo,
                 std::shared_ptr<IBatchRepository> batchRepo);

    /** @brief Attaches optional permission checker. */
    void setPermissionChecker(std::shared_ptr<IPermissionChecker> checker);

    /**
     * @brief Evaluates all active products and batches against alert thresholds on today.
     * @param today Reference date for expiry evaluation.
     * @param config Alert thresholds.
     * @return List of triggered StockAlert items.
     */
    std::vector<StockAlert> evaluateAlerts(const Date& today,
                                           const AlertConfig& config = AlertConfig{}) const;

    /**
     * @brief Computes replenishment suggestion = max(0, targetStock - currentStock).
     */
    static int suggestReplenishment(int currentQty, int targetStock);

    /** @brief Converts AlertType enum to display label. */
    static std::string alertTypeToString(AlertType type);

private:
    std::shared_ptr<IProductRepository> productRepo_;
    std::shared_ptr<IBatchRepository> batchRepo_;
    std::shared_ptr<IPermissionChecker> checker_;
};

}  // namespace sioms

#endif  // SIOMS_SERVICE_ALERT_SERVICE_H
