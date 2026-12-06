#ifndef SIOMS_UTIL_LOGGER_H
#define SIOMS_UTIL_LOGGER_H

#include <string>
#include <vector>

namespace sioms {

/**
 * @brief Lightweight process-wide logger storing warnings/errors without corrupting console UI.
 */
class Logger {
public:
    /**
     * @brief Sets an optional log file path where messages are appended.
     * @param filePath Path to log file (empty disables file logging).
     */
    static void setLogFile(const std::string& filePath);

    /**
     * @brief Logs a warning message.
     * @param message Warning description.
     */
    static void warn(const std::string& message);

    /**
     * @brief Logs an informational message.
     * @param message Info description.
     */
    static void info(const std::string& message);

    /**
     * @brief Returns all captured warning messages in this session.
     * @return Vector of warning strings.
     */
    static std::vector<std::string> warnings();

    /**
     * @brief Clears captured in-memory warning messages (used in tests).
     */
    static void clear();

private:
    static void record(const std::string& level, const std::string& message, bool isWarning);
};

}  // namespace sioms

#endif  // SIOMS_UTIL_LOGGER_H
