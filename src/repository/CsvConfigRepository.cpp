#include "sioms/repository/CsvConfigRepository.h"

#include <utility>
#include <vector>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

CsvConfigRepository::CsvConfigRepository(std::string filePath)
    : filePath_(std::move(filePath)) {}

AppConfig CsvConfigRepository::load() const {
    AppConfig cfg;
    const auto table = CsvUtils::readTable(filePath_, 2);
    for (const auto& r : table.rows) {
        try {
            if (r[0] == "default_gst_bps") cfg.defaultGstBps = std::stoi(r[1]);
            else if (r[0] == "alert_expiry_days") cfg.alertExpiryDays = std::stoi(r[1]);
            else if (r[0] == "high_stock_multiplier") cfg.highStockMultiplier = std::stoi(r[1]);
            else if (r[0] == "target_stock_multiplier") cfg.targetStockMultiplier = std::stoi(r[1]);
            else if (r[0] == "default_discount_bps") cfg.defaultDiscountBps = std::stoi(r[1]);
            else if (r[0] == "storage_backend") cfg.storageBackend = r[1];
        } catch (const std::exception& ex) {
            Logger::warn("Ignoring invalid config entry '" + r[0] + "': " + ex.what());
        }
    }
    return cfg;
}

void CsvConfigRepository::save(const AppConfig& config) const {
    const std::vector<std::string> headers = {"key", "value"};
    const std::vector<std::vector<std::string>> rows = {
        {"default_gst_bps", std::to_string(config.defaultGstBps)},
        {"alert_expiry_days", std::to_string(config.alertExpiryDays)},
        {"high_stock_multiplier", std::to_string(config.highStockMultiplier)},
        {"target_stock_multiplier", std::to_string(config.targetStockMultiplier)},
        {"default_discount_bps", std::to_string(config.defaultDiscountBps)},
        {"storage_backend", config.storageBackend}
    };
    CsvUtils::writeTableAtomic(filePath_, headers, rows);
}

}  // namespace sioms
