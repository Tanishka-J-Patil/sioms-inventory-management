#include "sioms/util/Logger.h"

#include <filesystem>
#include <fstream>
#include <mutex>

namespace sioms {

namespace {

std::mutex& logMutex() {
    static std::mutex mtx;
    return mtx;
}

std::string& logFilePath() {
    static std::string path;
    return path;
}

std::vector<std::string>& warningBuffer() {
    static std::vector<std::string> buffer;
    return buffer;
}

}  // namespace

void Logger::setLogFile(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(logMutex());
    logFilePath() = filePath;
}

void Logger::warn(const std::string& message) {
    record("WARN", message, true);
}

void Logger::info(const std::string& message) {
    record("INFO", message, false);
}

std::vector<std::string> Logger::warnings() {
    std::lock_guard<std::mutex> lock(logMutex());
    return warningBuffer();
}

void Logger::clear() {
    std::lock_guard<std::mutex> lock(logMutex());
    warningBuffer().clear();
}

void Logger::record(const std::string& level, const std::string& message, bool isWarning) {
    std::lock_guard<std::mutex> lock(logMutex());
    const std::string line = "[" + level + "] " + message;
    if (isWarning) {
        warningBuffer().push_back(line);
    }
    if (!logFilePath().empty()) {
        const std::filesystem::path p(logFilePath());
        if (p.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(p.parent_path(), ec);
        }
        std::ofstream out(p, std::ios::app);
        if (out.is_open()) {
            out << line << '\n';
        }
    }
}

}  // namespace sioms
