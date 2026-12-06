#include "sioms/util/CsvUtils.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "sioms/domain/SiomsExceptions.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

int parseSchemaLine(const std::string& line) {
    const std::string prefix = "# schema_version=";
    if (line.rfind(prefix, 0) == 0) {
        try {
            return std::stoi(line.substr(prefix.size()));
        } catch (...) {
            Logger::warn("Invalid schema_version header: " + line);
        }
    }
    return 1;
}

}  // namespace

std::string CsvUtils::escapeField(const std::string& field) {
    bool needsQuotes = false;
    for (char c : field) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }
    std::string out;
    out.reserve(field.size() + 4);
    out.push_back('"');
    for (char c : field) {
        if (c == '"') {
            out.push_back('"');
        }
        out.push_back(c);
    }
    out.push_back('"');
    return out;
}

std::string CsvUtils::serializeRow(const std::vector<std::string>& fields) {
    std::string line;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            line.push_back(',');
        }
        line += escapeField(fields[i]);
    }
    return line;
}

std::vector<std::vector<std::string>> CsvUtils::parseRecords(const std::string& content) {
    std::vector<std::vector<std::string>> records;
    std::vector<std::string> currentRow;
    std::string currentField;
    bool inQuotes = false;
    bool fieldStarted = false;

    for (std::size_t i = 0; i < content.size(); ++i) {
        const char c = content[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < content.size() && content[i + 1] == '"') {
                    currentField.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                currentField.push_back(c);
            }
            continue;
        }
        if (c == '"' && !fieldStarted && currentField.empty()) {
            inQuotes = true;
            fieldStarted = true;
        } else if (c == ',') {
            currentRow.push_back(std::move(currentField));
            currentField.clear();
            fieldStarted = false;
        } else if (c == '\r') {
            continue;
        } else if (c == '\n') {
            currentRow.push_back(std::move(currentField));
            currentField.clear();
            fieldStarted = false;
            if (!(currentRow.size() == 1 && currentRow[0].empty())) {
                records.push_back(std::move(currentRow));
            }
            currentRow.clear();
        } else {
            currentField.push_back(c);
            fieldStarted = true;
        }
    }
    if (inQuotes) {
        Logger::warn("CSV terminated inside an unclosed quoted field");
    }
    if (!currentField.empty() || !currentRow.empty()) {
        currentRow.push_back(std::move(currentField));
        if (!(currentRow.size() == 1 && currentRow[0].empty())) {
            records.push_back(std::move(currentRow));
        }
    }
    return records;
}

CsvUtils::CsvTable CsvUtils::readTable(const std::string& filePath, std::size_t expectedColumnCount) {
    CsvTable table;
    const std::filesystem::path path(filePath);
    if (!std::filesystem::exists(path)) {
        return table;
    }
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        throw StorageException("Failed to open CSV file for reading: " + filePath);
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();
    if (content.empty()) {
        return table;
    }

    auto records = parseRecords(content);
    std::size_t idx = 0;
    if (idx < records.size() && !records[idx].empty() &&
        records[idx][0].rfind("# schema_version=", 0) == 0) {
        table.schemaVersion = parseSchemaLine(records[idx][0]);
        ++idx;
    }
    if (idx < records.size()) {
        table.headers = std::move(records[idx]);
        ++idx;
    }
    for (; idx < records.size(); ++idx) {
        if (expectedColumnCount > 0 && records[idx].size() != expectedColumnCount) {
            Logger::warn("Skipping malformed CSV row in " + filePath + " (expected " +
                         std::to_string(expectedColumnCount) + " cols, got " +
                         std::to_string(records[idx].size()) + ")");
            continue;
        }
        table.rows.push_back(std::move(records[idx]));
    }
    return table;
}

void CsvUtils::writeTableAtomic(const std::string& filePath,
                                const std::vector<std::string>& headers,
                                const std::vector<std::vector<std::string>>& rows,
                                int schemaVersion) {
    const std::filesystem::path target(filePath);
    if (target.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(target.parent_path(), ec);
        if (ec) {
            throw StorageException("Failed to create directory for: " + filePath);
        }
    }
    const std::filesystem::path tempPath = target.string() + ".tmp";
    {
        std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) {
            throw StorageException("Failed to open temp file for writing: " + tempPath.string());
        }
        out << "# schema_version=" << schemaVersion << '\n';
        out << serializeRow(headers) << '\n';
        for (const auto& row : rows) {
            out << serializeRow(row) << '\n';
        }
        out.flush();
        if (!out.good()) {
            throw StorageException("Failed while writing temp file: " + tempPath.string());
        }
    }
    std::error_code ec;
    std::filesystem::rename(tempPath, target, ec);
    if (ec) {
        std::filesystem::remove(tempPath, ec);
        throw StorageException("Atomic rename failed for: " + filePath + " (" + ec.message() + ")");
    }
}

}  // namespace sioms
