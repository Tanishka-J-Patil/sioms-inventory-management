#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "sioms/domain/Date.h"
#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"
#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {
namespace {

TEST(FoundationTest, DateValidationAndComparisons) {
    Date d1(2026, 2, 28);
    Date d2 = d1.addDays(1);
    EXPECT_EQ(d2.toString(), "2026-03-01");
    EXPECT_EQ(d1.daysUntil(d2), 1);
    EXPECT_TRUE(d1 < d2);
    EXPECT_TRUE(d2 > d1);
    EXPECT_TRUE(d1 <= d1);
    EXPECT_EQ(Date::parse("2024-02-29").toCompactString(), "20240229");
    EXPECT_THROW(Date::parse("2025-02-29"), InvalidQuantityException);
    EXPECT_THROW(Date::parse("2026/03/01"), InvalidQuantityException);
}

TEST(FoundationTest, MoneyFormattingAndRounding) {
    EXPECT_EQ(Money::format(123450), "Rs. 1,234.50");
    EXPECT_EQ(Money::format(0), "Rs. 0.00");
    EXPECT_EQ(Money::format(-505), "-Rs. 5.05");
    EXPECT_EQ(Money::parseRupees("1,234.50"), 123450);
    EXPECT_EQ(Money::parseRupees("Rs. 99.5"), 9950);
    EXPECT_EQ(Money::applyBasisPoints(10000, 1800), 1800);
    EXPECT_EQ(Money::applyBasisPoints(105, 500), 5);  // 5.25 -> 5
    EXPECT_EQ(Money::applyBasisPoints(110, 500), 6);  // 5.50 -> 6 (half-up)
    EXPECT_THROW(Money::parseRupees("abc"), InvalidQuantityException);
}

TEST(FoundationTest, CsvRoundTripWithCommasQuotesAndNewlines) {
    const std::filesystem::path tempCsv =
        std::filesystem::temp_directory_path() / "sioms_csv_roundtrip_test.csv";
    std::filesystem::remove(tempCsv);

    const std::vector<std::string> headers = {"id", "name", "notes"};
    const std::vector<std::vector<std::string>> rows = {
        {"P1", "Widget, \"Pro\"", "Line1\nLine2"},
        {"P2", "Plain Item", "Simple"}
    };
    CsvUtils::writeTableAtomic(tempCsv.string(), headers, rows, 1);

    const auto loaded = CsvUtils::readTable(tempCsv.string(), 3);
    EXPECT_EQ(loaded.schemaVersion, 1);
    ASSERT_EQ(loaded.rows.size(), 2u);
    EXPECT_EQ(loaded.rows[0][1], "Widget, \"Pro\"");
    EXPECT_EQ(loaded.rows[0][2], "Line1\nLine2");
    EXPECT_EQ(loaded.rows[1][0], "P2");

    std::filesystem::remove(tempCsv);
}

TEST(FoundationTest, CsvSkipsCorruptRowsWithLoggedWarning) {
    Logger::clear();
    const std::filesystem::path tempCsv =
        std::filesystem::temp_directory_path() / "sioms_csv_corrupt_test.csv";
    {
        std::ofstream out(tempCsv, std::ios::trunc);
        out << "# schema_version=1\n";
        out << "id,name,qty\n";
        out << "P1,Valid,10\n";
        out << "CORRUPT_ONLY_TWO_COLS,Bad\n";
        out << "P2,AlsoValid,5\n";
    }
    const auto loaded = CsvUtils::readTable(tempCsv.string(), 3);
    ASSERT_EQ(loaded.rows.size(), 2u);
    EXPECT_EQ(loaded.rows[0][0], "P1");
    EXPECT_EQ(loaded.rows[1][0], "P2");
    EXPECT_FALSE(Logger::warnings().empty());

    std::filesystem::remove(tempCsv);
}

}  // namespace
}  // namespace sioms
