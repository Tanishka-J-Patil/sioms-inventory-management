#ifndef SIOMS_DOMAIN_APP_CONFIG_H
#define SIOMS_DOMAIN_APP_CONFIG_H

#include <string>

namespace sioms {

/**
 * @brief Runtime configuration persisted in data/config.csv.
 */
struct AppConfig {
    int defaultGstBps = 1800;
    int alertExpiryDays = 7;
    int highStockMultiplier = 3;
    int targetStockMultiplier = 2;
    int defaultDiscountBps = 0;
    std::string storageBackend = "csv";
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_APP_CONFIG_H
