#ifndef SIOMS_UI_THEME_H
#define SIOMS_UI_THEME_H

#include <string>

namespace sioms {

/**
 * @brief Manages 24-bit ANSI terminal palette with automatic Windows VT setup and plain-text fallback.
 */
class Theme {
public:
    /**
     * @brief Attempts to enable ANSI virtual terminal processing on the host console.
     * @param forcePlain If true, disables ANSI escape codes regardless of terminal capability.
     */
    static void initialize(bool forcePlain = false);

    /** @brief Returns whether 24-bit ANSI styling is currently enabled. */
    static bool isAnsiEnabled();

    /** @brief Formats a full-width 48-column heading bar (Cream #FFF1E6 on Deep Burgundy #450920). */
    static std::string headingBar(const std::string& text, int width = 48);

    /** @brief Formats text with primary burgundy foreground (#450920). */
    static std::string primary(const std::string& text);

    /** @brief Formats normal text (#33242A). */
    static std::string normal(const std::string& text);

    /** @brief Formats border text (#E8D5CA). */
    static std::string border(const std::string& text);

    /** @brief Formats error message (#B42318). */
    static std::string error(const std::string& text);

    /** @brief Formats success message (#287A50). */
    static std::string success(const std::string& text);

    /** @brief Formats menu highlight button (#FFF1E6 on #450920). */
    static std::string highlight(const std::string& text);
};

}  // namespace sioms

#endif  // SIOMS_UI_THEME_H
