#include "sioms/service/AlertService.h"

#include <algorithm>
#include <utility>

namespace sioms {

AlertService::AlertService(std::shared_ptr<IProductRepository> productRepo,
                           std::shared_ptr<IBatchRepository> batchRepo)
    : productRepo_(std::move(productRepo)), batchRepo_(std::move(batchRepo)) {}

void AlertService::setPermissionChecker(std::shared_ptr<IPermissionChecker> checker) {
    checker_ = std::move(checker);
}

std::vector<StockAlert> AlertService::evaluateAlerts(const Date& today,
                                                     const AlertConfig& config) const {
    if (checker_) checker_->requirePermission(ServiceAction::ViewAlerts);
    std::vector<StockAlert> alerts;
    for (const auto& p : productRepo_->findAll()) {
        if (!p->isActive()) {
            continue;
        }
        const int targetStock = std::max(p->minStockLevel() * config.targetStockMultiplier,
                                         p->minStockLevel());
        const int replenish = suggestReplenishment(p->quantity(), targetStock);

        if (p->quantity() == 0) {
            alerts.push_back({AlertType::OutOfStock, p->id(), p->name(), 0, p->minStockLevel(),
                              replenish, "Out of stock"});
        } else if (p->minStockLevel() > 0 && p->quantity() <= p->minStockLevel()) {
            alerts.push_back({AlertType::LowStock, p->id(), p->name(), p->quantity(),
                              p->minStockLevel(), replenish,
                              "Qty " + std::to_string(p->quantity()) + " <= min " +
                                  std::to_string(p->minStockLevel())});
        } else if (p->minStockLevel() > 0 &&
                   p->quantity() > p->minStockLevel() * config.highStockMultiplier) {
            alerts.push_back({AlertType::UnusuallyHighStock, p->id(), p->name(), p->quantity(),
                              p->minStockLevel(), 0,
                              "Qty " + std::to_string(p->quantity()) + " > " +
                                  std::to_string(config.highStockMultiplier) + "x min"});
        }

        for (const auto& b : batchRepo_->findByProductId(p->id())) {
            if (b.remainingQty() <= 0 || !b.expiryDate().has_value()) {
                continue;
            }
            const int daysLeft = today.daysUntil(*b.expiryDate());
            if (daysLeft < 0) {
                alerts.push_back({AlertType::Expired, p->id(), p->name(), b.remainingQty(),
                                  p->minStockLevel(), 0,
                                  "Batch " + b.batchId() + " expired on " +
                                      b.expiryDate()->toString()});
            } else if (daysLeft <= config.expiryWarningDays) {
                alerts.push_back({AlertType::ExpiringSoon, p->id(), p->name(), b.remainingQty(),
                                  p->minStockLevel(), 0,
                                  "Batch " + b.batchId() + " expires in " +
                                      std::to_string(daysLeft) + " day(s)"});
            }
        }
    }
    return alerts;
}

int AlertService::suggestReplenishment(int currentQty, int targetStock) {
    return std::max(0, targetStock - currentQty);
}

std::string AlertService::alertTypeToString(AlertType type) {
    switch (type) {
        case AlertType::OutOfStock: return "OUT_OF_STOCK";
        case AlertType::LowStock: return "LOW_STOCK";
        case AlertType::Expired: return "EXPIRED";
        case AlertType::ExpiringSoon: return "EXPIRING_SOON";
        case AlertType::UnusuallyHighStock: return "HIGH_STOCK";
    }
    return "UNKNOWN";
}

}  // namespace sioms
