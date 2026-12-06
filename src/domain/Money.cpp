#include "sioms/domain/Money.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <sstream>

#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

namespace {

std::string insertThousandsCommas(const std::string& digits) {
    std::string out;
    out.reserve(digits.size() + digits.size() / 3);
    int count = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (count > 0 && count % 3 == 0) {
            out.push_back(',');
        }
        out.push_back(*it);
        ++count;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string trimCopy(const std::string& raw) {
    std::size_t start = 0;
    while (start < raw.size() && std::isspace(static_cast<unsigned char>(raw[start]))) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1]))) {
        --end;
    }
    return raw.substr(start, end - start);
}

}  // namespace

std::string Money::format(std::int64_t paise) {
    const bool negative = paise < 0;
    const std::uint64_t absPaise = negative
        ? static_cast<std::uint64_t>(-(paise + 1)) + 1ULL
        : static_cast<std::uint64_t>(paise);
    const std::uint64_t rupees = absPaise / 100ULL;
    const std::uint64_t remPaise = absPaise % 100ULL;

    std::string result = negative ? "-Rs. " : "Rs. ";
    result += insertThousandsCommas(std::to_string(rupees));
    result.push_back('.');
    if (remPaise < 10ULL) {
        result.push_back('0');
    }
    result += std::to_string(remPaise);
    return result;
}

std::int64_t Money::parseRupees(const std::string& input) {
    std::string s = trimCopy(input);
    if (s.rfind("Rs.", 0) == 0 || s.rfind("rs.", 0) == 0) {
        s = trimCopy(s.substr(3));
    }
    s.erase(std::remove(s.begin(), s.end(), ','), s.end());
    if (s.empty()) {
        throw InvalidQuantityException("Empty monetary value");
    }
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        s = s.substr(1);
    }
    const std::size_t dotPos = s.find('.');
    const std::string wholeStr = (dotPos == std::string::npos) ? s : s.substr(0, dotPos);
    const std::string fracStr = (dotPos == std::string::npos) ? "" : s.substr(dotPos + 1);
    if (wholeStr.empty() || fracStr.size() > 2 || s.find('.', dotPos + 1) != std::string::npos) {
        throw InvalidQuantityException("Invalid monetary format: " + input);
    }
    for (char c : wholeStr) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw InvalidQuantityException("Non-digit in rupees: " + input);
        }
    }
    for (char c : fracStr) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            throw InvalidQuantityException("Non-digit in paise: " + input);
        }
    }
    const std::int64_t rupees = std::stoll(wholeStr);
    std::int64_t paisePart = 0;
    if (fracStr.size() == 1) {
        paisePart = (fracStr[0] - '0') * 10;
    } else if (fracStr.size() == 2) {
        paisePart = (fracStr[0] - '0') * 10 + (fracStr[1] - '0');
    }
    if (rupees > (std::numeric_limits<std::int64_t>::max() - paisePart) / 100) {
        throw InvalidQuantityException("Monetary amount overflow: " + input);
    }
    const std::int64_t total = rupees * 100 + paisePart;
    return negative ? -total : total;
}

std::int64_t Money::applyBasisPoints(std::int64_t amountPaise, int basisPoints) {
    if (amountPaise < 0 || basisPoints < 0) {
        throw InvalidQuantityException("Amount and basis points must be non-negative");
    }
    const std::int64_t numerator = amountPaise * static_cast<std::int64_t>(basisPoints);
    return (numerator + 5000) / 10000;
}

}  // namespace sioms
