#ifndef SIOMS_REPOSITORY_CSV_CONFIG_REPOSITORY_H
#define SIOMS_REPOSITORY_CSV_CONFIG_REPOSITORY_H

#include <string>

#include "sioms/domain/AppConfig.h"

namespace sioms {

/**
 * @brief Loads and saves runtime configuration from data/config.csv.
 */
class CsvConfigRepository {
public:
    /** @brief Constructs config repository at filePath. */
    explicit CsvConfigRepository(std::string filePath);

    /** @brief Loads AppConfig (returns defaults if file missing; warns on invalid values). */
    AppConfig load() const;

    /** @brief Atomically saves AppConfig to config.csv. */
    void save(const AppConfig& config) const;

private:
    std::string filePath_;
};

}  // namespace sioms

#endif  // SIOMS_REPOSITORY_CSV_CONFIG_REPOSITORY_H
