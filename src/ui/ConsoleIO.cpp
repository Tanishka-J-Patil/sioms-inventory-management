#include "sioms/ui/ConsoleIO.h"

#include <cctype>
#include <limits>

#include "sioms/domain/Money.h"
#include "sioms/ui/Theme.h"

namespace sioms {

ConsoleIO::ConsoleIO(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

std::string ConsoleIO::trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

void ConsoleIO::printBanner(const std::string& title) const {
    const std::string borderLine(static_cast<std::size_t>(kBoxWidth), '=');
    out_ << '\n' << Theme::border(borderLine) << '\n';
    out_ << Theme::headingBar(title, kBoxWidth) << '\n';
    out_ << Theme::border(borderLine) << '\n';
}

void ConsoleIO::printDivider() const {
    out_ << Theme::border(std::string(static_cast<std::size_t>(kBoxWidth), '-')) << '\n';
}

void ConsoleIO::println(const std::string& line) const {
    out_ << line << '\n';
}

void ConsoleIO::printSuccess(const std::string& msg) const {
    out_ << Theme::success(msg) << '\n';
}

void ConsoleIO::printError(const std::string& msg) const {
    out_ << Theme::error(msg) << '\n';
}

void ConsoleIO::printMenuOptions(const std::vector<std::string>& options) const {
    for (std::size_t i = 0; i < options.size(); ++i) {
        out_ << "  " << Theme::primary(std::to_string(i + 1) + ".") << " " << options[i] << '\n';
    }
    printDivider();
}

std::optional<std::string> ConsoleIO::readLine(const std::string& prompt, bool allowEmpty) const {
    while (true) {
        out_ << prompt;
        out_.flush();
        std::string line;
        if (!std::getline(in_, line)) {
            return std::nullopt;
        }
        std::string trimmed = trim(line);
        if (!allowEmpty && trimmed.empty()) {
            printError("Input cannot be empty. Please try again.");
            continue;
        }
        return trimmed;
    }
}

std::optional<int> ConsoleIO::readInt(const std::string& prompt, int minVal, int maxVal) const {
    while (true) {
        auto lineOpt = readLine(prompt, false);
        if (!lineOpt.has_value()) {
            return std::nullopt;
        }
        const std::string& text = *lineOpt;
        try {
            std::size_t pos = 0;
            const long long val = std::stoll(text, &pos, 10);
            if (pos != text.size()) {
                printError("Please enter a valid whole number.");
                continue;
            }
            if (val < static_cast<long long>(minVal) || val > static_cast<long long>(maxVal)) {
                printError("Enter a number between " + std::to_string(minVal) + " and " +
                           std::to_string(maxVal) + ".");
                continue;
            }
            return static_cast<int>(val);
        } catch (...) {
            printError("Invalid or out-of-range integer.");
        }
    }
}

std::optional<std::int64_t> ConsoleIO::readPaise(const std::string& prompt, bool allowZero) const {
    while (true) {
        auto lineOpt = readLine(prompt, false);
        if (!lineOpt.has_value()) {
            return std::nullopt;
        }
        try {
            const std::int64_t paise = Money::parseRupees(*lineOpt);
            if (paise < 0 || (!allowZero && paise == 0)) {
                printError(allowZero ? "Amount cannot be negative." : "Amount must be > 0.");
                continue;
            }
            return paise;
        } catch (const std::exception& ex) {
            printError(ex.what());
        }
    }
}

std::optional<Date> ConsoleIO::readDate(const std::string& prompt) const {
    while (true) {
        auto lineOpt = readLine(prompt, false);
        if (!lineOpt.has_value()) {
            return std::nullopt;
        }
        try {
            return Date::parse(*lineOpt);
        } catch (const std::exception& ex) {
            printError(ex.what());
        }
    }
}

std::optional<bool> ConsoleIO::confirm(const std::string& prompt) const {
    while (true) {
        auto lineOpt = readLine(prompt + " (y/n): ", false);
        if (!lineOpt.has_value()) {
            return std::nullopt;
        }
        if (*lineOpt == "y" || *lineOpt == "Y" || *lineOpt == "yes") {
            return true;
        }
        if (*lineOpt == "n" || *lineOpt == "N" || *lineOpt == "no") {
            return false;
        }
        printError("Please enter y or n.");
    }
}

bool ConsoleIO::isEof() const {
    return in_.eof();
}

}  // namespace sioms
