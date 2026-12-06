#include <gtest/gtest.h>

#include <filesystem>
#include <sstream>
#include <string>

#include "sioms/ui/Application.h"
#include "sioms/ui/ConsoleIO.h"
#include "sioms/ui/Theme.h"

namespace sioms {
namespace {

TEST(UiFuzzTest, ConsoleIoSurvivesGarbageOverflowEmptyLinesAndEof) {
    Theme::initialize(true);  // Plain-text fallback mode
    EXPECT_FALSE(Theme::isAnsiEnabled());

    // Huge overflow, negative, non-numeric, empty lines, then valid integer 7
    std::istringstream in(
        "\n   \nabc\n!@#$%\n999999999999999999999999\n-5\n0\n100\n7\n"
        "badmoney\n-10.50\n12.345\nRs. 1,250.75\n"
        "not-a-date\n2026-02-30\n2026-12-06\n"
        "maybe\nyes\n");
    std::ostringstream out;
    ConsoleIO io(in, out);

    auto choice = io.readInt("Choice: ", 1, 10);
    ASSERT_TRUE(choice.has_value());
    EXPECT_EQ(*choice, 7);

    auto paise = io.readPaise("Price: ", false);
    ASSERT_TRUE(paise.has_value());
    EXPECT_EQ(*paise, 125075);

    auto dt = io.readDate("Date: ");
    ASSERT_TRUE(dt.has_value());
    EXPECT_EQ(dt->toString(), "2026-12-06");

    auto yn = io.confirm("Proceed");
    ASSERT_TRUE(yn.has_value());
    EXPECT_TRUE(*yn);

    // Next read hits EOF cleanly without throwing or looping
    EXPECT_FALSE(io.readInt("EOF: ", 1, 5).has_value());
    EXPECT_FALSE(io.readLine("EOF line: ").has_value());
}

TEST(UiFuzzTest, ApplicationEndToEndScriptedGarbageAndEofNeverCrashes) {
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "sioms_ui_fuzz_app";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    // Script:
    // - garbage menu choice -> "99" -> "abc" -> "1" (Login)
    // - wrong password -> "1" (Login) -> admin / admin123
    // - forced password change -> mismatch -> "NewPass#1" / "NewPass#1"
    // - admin dashboard -> garbage "xyz" -> "8" (Alerts) -> "9" (Reports) -> "7" (Back) -> "11" (Logout)
    // - abrupt EOF (no Exit command)
    std::istringstream in(
        "99\nabc\n\n1\nadmin\nwrongpass\n"
        "1\nadmin\nadmin123\n"
        "mismatch1\nmismatch2\nNewPass#1\nNewPass#1\n"
        "xyz\n8\n9\n7\n11\n");
    std::ostringstream out;
    ConsoleIO io(in, out);

    Application app(dir.string(), io);
    EXPECT_NO_THROW(app.run());
    EXPECT_NE(out.str().find("SMART INVENTORY & ORDER MANAGEMENT"), std::string::npos);
    EXPECT_NE(out.str().find("ADMIN DASHBOARD"), std::string::npos);

    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}

}  // namespace
}  // namespace sioms
