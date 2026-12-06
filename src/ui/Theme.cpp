#include "sioms/ui/Theme.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <sstream>

namespace sioms {

namespace {

bool& ansiFlag() {
    static bool enabled = false;
    return enabled;
}

std::string fgRgb(int r, int g, int b) {
    return "\033[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) +
           "m";
}

std::string bgRgb(int r, int g, int b) {
    return "\033[48;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) +
           "m";
}

const char* kReset = "\033[0m";

}  // namespace

void Theme::initialize(bool forcePlain) {
    if (forcePlain) {
        ansiFlag() = false;
        return;
    }
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr) {
        ansiFlag() = false;
        return;
    }
    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode)) {
        ansiFlag() = false;
        return;
    }
    mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    ansiFlag() = (SetConsoleMode(hOut, mode) != 0);
#else
    ansiFlag() = true;
#endif
}

bool Theme::isAnsiEnabled() {
    return ansiFlag();
}

std::string Theme::headingBar(const std::string& text, int width) {
    std::string padded = " " + text;
    if (static_cast<int>(padded.size()) < width) {
        padded.append(static_cast<std::size_t>(width - static_cast<int>(padded.size())), ' ');
    }
    if (!ansiFlag()) {
        return padded;
    }
    return bgRgb(69, 9, 32) + fgRgb(255, 241, 230) + padded + kReset;
}

std::string Theme::primary(const std::string& text) {
    if (!ansiFlag()) {
        return text;
    }
    return fgRgb(69, 9, 32) + text + kReset;
}

std::string Theme::normal(const std::string& text) {
    if (!ansiFlag()) {
        return text;
    }
    return fgRgb(51, 36, 42) + text + kReset;
}

std::string Theme::border(const std::string& text) {
    if (!ansiFlag()) {
        return text;
    }
    return fgRgb(232, 213, 202) + text + kReset;
}

std::string Theme::error(const std::string& text) {
    if (!ansiFlag()) {
        return "[ERROR] " + text;
    }
    return fgRgb(180, 35, 24) + "[ERROR] " + text + kReset;
}

std::string Theme::success(const std::string& text) {
    if (!ansiFlag()) {
        return "[OK] " + text;
    }
    return fgRgb(40, 122, 80) + "[OK] " + text + kReset;
}

std::string Theme::highlight(const std::string& text) {
    if (!ansiFlag()) {
        return text;
    }
    return bgRgb(69, 9, 32) + fgRgb(255, 241, 230) + text + kReset;
}

}  // namespace sioms
