#ifndef SIOMS_UI_CONSOLE_IO_H
#define SIOMS_UI_CONSOLE_IO_H

#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Safe console input/output helper with 48-column framing and EOF/garbage resilience.
 */
class ConsoleIO {
public:
    /** @brief Default 48-column box width. */
    static constexpr int kBoxWidth = 48;

    /** @brief Constructs ConsoleIO bound to given input/output streams. */
    ConsoleIO(std::istream& in = std::cin, std::ostream& out = std::cout);

    /** @brief Prints the standard 48-column boxed banner/header. */
    void printBanner(const std::string& title) const;

    /** @brief Prints a horizontal box border line. */
    void printDivider() const;

    /** @brief Prints a single line of text inside a menu or report. */
    void println(const std::string& line) const;

    /** @brief Prints a success banner message. */
    void printSuccess(const std::string& msg) const;

    /** @brief Prints an error banner message. */
    void printError(const std::string& msg) const;

    /** @brief Prints numbered menu options inside a 48-column layout. */
    void printMenuOptions(const std::vector<std::string>& options) const;

    /** @brief Reads a trimmed line; returns std::nullopt on EOF (Ctrl+Z). */
    std::optional<std::string> readLine(const std::string& prompt, bool allowEmpty = false) const;

    /** @brief Reads an integer within [minVal, maxVal]; returns std::nullopt on EOF. */
    std::optional<int> readInt(const std::string& prompt, int minVal, int maxVal) const;

    /** @brief Reads a non-negative monetary rupee amount and returns paise; nullopt on EOF. */
    std::optional<std::int64_t> readPaise(const std::string& prompt, bool allowZero = true) const;

    /** @brief Reads a YYYY-MM-DD date; returns std::nullopt on EOF. */
    std::optional<Date> readDate(const std::string& prompt) const;

    /** @brief Reads a yes/no confirmation; returns std::nullopt on EOF. */
    std::optional<bool> confirm(const std::string& prompt) const;

    /** @brief Returns true if the underlying input stream has reached EOF. */
    bool isEof() const;

    /** @brief Trims leading and trailing whitespace from a string. */
    static std::string trim(const std::string& s);

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace sioms

#endif  // SIOMS_UI_CONSOLE_IO_H
