#ifndef SIOMS_UTIL_CSV_UTILS_H
#define SIOMS_UTIL_CSV_UTILS_H

#include <string>
#include <vector>

namespace sioms {

/**
 * @brief RFC-4180 CSV serialization, parsing, schema versioning, and atomic file persistence.
 */
class CsvUtils {
public:
    /** @brief Parsed CSV document holding schema version, header columns, and data rows. */
    struct CsvTable {
        int schemaVersion = 1;
        std::vector<std::string> headers;
        std::vector<std::vector<std::string>> rows;
    };

    /**
     * @brief Escapes a single CSV field according to RFC-4180 (quotes commas, quotes, newlines).
     * @param field Raw field string.
     * @return Escaped CSV token.
     */
    static std::string escapeField(const std::string& field);

    /**
     * @brief Serializes a row of fields into a comma-separated CSV line without trailing newline.
     * @param fields Column values.
     * @return Serialized CSV row.
     */
    static std::string serializeRow(const std::vector<std::string>& fields);

    /**
     * @brief Parses complete CSV content (supporting embedded newlines and quotes) into logical rows.
     * @param content Full CSV text.
     * @return Vector of parsed rows.
     */
    static std::vector<std::vector<std::string>> parseRecords(const std::string& content);

    /**
     * @brief Reads a versioned CSV file, skipping malformed rows with logged warnings.
     * @param filePath Path to CSV file.
     * @param expectedColumnCount Expected number of columns in header/data rows (0 = skip check).
     * @return Parsed CsvTable (empty rows if file does not exist yet).
     * @throws StorageException on unreadable I/O failure when file exists.
     */
    static CsvTable readTable(const std::string& filePath, std::size_t expectedColumnCount = 0);

    /**
     * @brief Atomically writes a versioned CSV table using a temp file and filesystem rename.
     * @param filePath Target CSV file path.
     * @param headers Column headers.
     * @param rows Data rows.
     * @param schemaVersion Schema version integer (default 1).
     * @throws StorageException if temp write or atomic rename fails.
     */
    static void writeTableAtomic(const std::string& filePath,
                               const std::vector<std::string>& headers,
                               const std::vector<std::vector<std::string>>& rows,
                               int schemaVersion = 1);
};

}  // namespace sioms

#endif  // SIOMS_UTIL_CSV_UTILS_H
