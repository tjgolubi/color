/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color.hpp>
#include "test-support.h"

#include <format>
#include <iomanip>
#include <sstream>
#include <array>
#include <vector>

namespace {
using namespace tjg::color;

TEST(table_test, borrowed_ragged_rows) {
  std::vector<std::vector<styled_text>> rows;
  const auto report = table(rows);
  EXPECT_TRUE(tjg::format("{:#}", report).empty());
  rows = {{"A", "", "Z"}, {"BB"}, {}};
  EXPECT_EQ(tjg::format("{}", report), "A     Z\nBB     \n       ");
  EXPECT_EQ(tjg::format("{:|0||>2|40}", report),
            "A      Z\nBB      \n        ");
  rows[0][0] = "C";
  EXPECT_EQ(std::format("{:=}", report),
            "+--++-+\n"
            "|C ||Z|\n"
            "+==++=+\n"
            "|BB|| |\n"
            "+--++-+\n"
            "|  || |\n"
            "+--++-+");
}

TEST(table_test, fixed_and_flexible_widths) {
  const styled_text rows[][3] = {{"ID", "aaaa bbbb", "cccc dddd"}};
  const auto report = table(rows);
  EXPECT_EQ(tjg::format("{:16}", report),
            "ID  aaaa   cccc \n    bbbb   dddd ");
  EXPECT_EQ(tjg::format("{:1}", report), "ID  aaaa  cccc\n    bbbb  dddd");
  EXPECT_EQ(tjg::format("{:100}", report), "ID  aaaa bbbb  cccc dddd");
  EXPECT_EQ(tjg::format("{:1|>4|3|1}", report), "  ID  aaa  c");
  EXPECT_EQ(tjg::format("{:#12|1|1|1}", report),
            "+-+-+-+\n|I|a|c|\n+-+-+-+");
}

TEST(table_test, fill_indent_and_multiline_heading) {
  const styled_text rows[][2] = {{"X\nY", "ab cd ef"}, {"A", "B"}};
  EXPECT_EQ(tjg::format("{:=|.^3|_>6.2}", table(rows)),
            "+---+------+\n"
            "|.X.|_ab cd|\n"
            "|.Y.|  __ef|\n"
            "+===+======+\n"
            "|.A.|_____B|\n"
            "+---+------+");
  EXPECT_EQ(tjg::format("{:|2.1|4.1}", table(rows)),
            tjg::format("{:|2|4}", table(rows)));
}

TEST(table_test, dynamic_and_uncached_columns) {
  const styled_text rows[][10] = {{"1","2","3","4","5","6","7","8","9","X"}};
  const auto report = table(rows);
  const auto expected = "1  2  3  4  5  6  7  8  ..9  X___!";
  EXPECT_EQ(tjg::format("{:{}|{}||||||||.>{}|_<{}.{}}{}",
                        report, 80, 1, 3, 4, 0, "!"), expected);
  EXPECT_EQ(std::format("{0:{1}|{2}||||||||.>{3}|_<{4}.{5}}!",
                        report, 80, 1, 3, 4, 0), expected);
  EXPECT_EQ(tjg::format("{:{}.{}|{}||||||||.>{}|_<{}.{}}{}",
                        report, 80, 2, 1, 3, 4, 0, "!"), expected);
  EXPECT_THROW((void)std::vformat("{:|?}", std::make_format_args(report)),
               std::format_error);
  EXPECT_THROW(tjg::format("{:|{}}", report, -1), std::format_error);
}

TEST(table_test, unicode_cells_and_output) {
  const u16styled_text rows[][2] = {{u"\u6771X", u"e\u0301X"}, {u"B", u"C"}};
  const auto report = table(rows);
  EXPECT_EQ(tjg::format(u8"{:|1|1}", report), u8"   e\u0301\nB  C");
  EXPECT_EQ(tjg::format(u"{:|2|1}", report), u"\u6771  e\u0301\nB   C");
  EXPECT_EQ(tjg::format(U"{:|2|1}", report), U"\u6771  e\u0301\nB   C");
  EXPECT_EQ(tjg::format(L"{:|2|1}", report), L"\u6771  e\u0301\nB   C");
  EXPECT_EQ(tjg::format("{:#|1|1}", report).substr(0, 5), "+-+-+");
  EXPECT_NE(tjg::format(u8"{:=}", report).find(
              u8"\u255e\u2550\u2550\u2550\u256a\u2550\u2550\u2561"),
            std::u8string::npos);
  std::wostringstream os;
  os << report;
  EXPECT_EQ(os.str(), std::format(L"{}", report));
}

TEST(table_test, streams_and_writers) {
  const std::array<std::array<styled_text, 2>, 1> rows{{{"abcd efgh", "X"}}};
  std::ostringstream os;
  os << std::setw(8) << table(rows);
  EXPECT_EQ(os.str(), "abcd   X\nefgh    ");
  EXPECT_EQ(os.width(), 0);
  const u8styled_text cells[][1] = {{bold(u8"<&")}};
  html_writer<char> writer{true};
  const auto selection = scoped_style_writer<char>{writer};
  std::ostringstream html;
  tjg::print(html, u"{:|1}", table(cells));
  EXPECT_NE(html.str().find("&lt;"), std::string::npos);
  EXPECT_EQ(html.str().find("&amp;"), std::string::npos);
  EXPECT_TRUE(writer.style().empty());
}

TEST(table_test, runtime_store_and_surplus_specs) {
  const u32styled_text rows[][1] = {{U"abcdef"}};
  const auto report = table(rows);
  int width = 3;
  const auto args = tjg::make_format_args<char8_t>(report, width);
  EXPECT_EQ(tjg::vformat(u8"{:|{}|7|8}", args), u8"abc");
  EXPECT_EQ(tjg::vformat(u8"{:|{}|1|2|3|4|5|6|7|8}", args), u8"abc");
  EXPECT_THROW((void)tjg::vformat(u8"{:|1|2|3|4|5|6|7|8|?}", args),
               std::format_error);
  EXPECT_THROW((void)tjg::vformat(u8"{:|\u6771<8}", args), std::format_error);
  EXPECT_EQ(tjg::format(u8"{:|\u00b7>8}", report), u8"\u00b7\u00b7abcdef");
}

TEST(table_test, widths_and_borders) {
  const wstyled_text rows[][2] = {{L"abc def", L"foo bar"}};
  EXPECT_EQ(std::format(L"{:12}", table(rows)), L"abc    foo  \ndef    bar  ");
  EXPECT_EQ(tjg::format("{:#15}", table(rows)),
            "+------+------+\n|abc   |foo   |\n|def   |bar   |\n+------+------+");
  const styled_text single[][1] = {{"one"}, {"two"}, {"end"}};
  EXPECT_EQ(tjg::format("{:=}", table(single)),
            "+---+\n|one|\n+===+\n|two|\n+---+\n|end|\n+---+");
  EXPECT_EQ(tjg::format("a{}b", table(std::vector<std::vector<styled_text>>(2))),
            "ab");
}

TEST(table_test, column_spacing) {
  const styled_text rows[][2] = {{"ABC", "DEF"}};
  const auto report = table(rows);
  EXPECT_EQ(tjg::format("{:.0}", report), "ABCDEF");
  EXPECT_EQ(tjg::format("{:.4}", report), "ABC    DEF");
  EXPECT_EQ(tjg::format("{:#20.1}", report),
            "+---+---+\n|ABC|DEF|\n+---+---+");
  EXPECT_EQ(tjg::format("{:#20.2}", report),
            "+----+----+\n| ABC| DEF|\n+----+----+");
  EXPECT_EQ(tjg::format("{:#{}.{}|3|3}", report, 20, 3),
            "+-----+-----+\n| ABC | DEF |\n+-----+-----+");
  EXPECT_EQ(tjg::format(u8"{:#.3}", report),
            u8"\u250c\u2500\u2500\u2500\u2500\u2500"
            u8"\u252c\u2500\u2500\u2500\u2500\u2500\u2510\n"
            u8"\u2502 ABC \u2502 DEF \u2502\n"
            u8"\u2514\u2500\u2500\u2500\u2500\u2500"
            u8"\u2534\u2500\u2500\u2500\u2500\u2500\u2518");
  EXPECT_EQ(std::format("{0:#20.{1}}", report, 4),
            "+------+------+\n|  ABC |  DEF |\n+------+------+");
  EXPECT_THROW((void)std::vformat("{:#.0}", std::make_format_args(report)),
               std::format_error);
  EXPECT_THROW(tjg::format("{:=.{}}", report, 0), std::format_error);
  EXPECT_THROW(tjg::format("{:.{}}", report, -1), std::format_error);

  const styled_text words[][2] = {{"abcd efgh", "X"}};
  EXPECT_EQ(tjg::format("{:#12.3}", table(words)),
            "+------+---+\n| abcd | X |\n| efgh |   |\n+------+---+");
  EXPECT_EQ(tjg::format("{:#{}.{}|<{}.{}}", table(words), 14, 3, 6, 2),
            "+--------+---+\n| abcd   | X |\n|   efgh |   |\n+--------+---+");
  const styled_text single[][1] = {{"X"}};
  EXPECT_EQ(tjg::format("{:#.2}", table(single)),
            "+--+\n| X|\n+--+");
}

TEST(table_test, column_width_bounds) {
  const styled_text rows[][2] = {{"abcdefgh ij", "12345678 90"}};
  const auto report = table(rows);
  EXPECT_EQ(tjg::format("{:10}", report), "abcdefgh  12345678\nij        90      ");
  EXPECT_EQ(tjg::format("{:1|*|*}", report), "abcdefgh ij  12345678 90");
  EXPECT_EQ(tjg::format("{:1|3-|3-}", report), tjg::format("{:1|4|4}", report));
  EXPECT_EQ(tjg::format("{:1|-3|-2}", report), "abc  12");
  EXPECT_EQ(tjg::format("{:1|0-3|0-2}", report), "abc  12");
  EXPECT_EQ(tjg::format("{:20|12-15|4-6!}", report),
            "abcdefgh ij   123456");
  EXPECT_EQ(tjg::format("{:20|{}-{}|{}-{}!}", report, 12, 15, 4, 6),
            tjg::format("{:20|12-15|4-6!}", report));
  EXPECT_EQ(tjg::format("{:1|12-0|0-0}", report),
            tjg::format("{:1|12-|0}", report));
  EXPECT_THROW((void)std::vformat("{:|12-4}", std::make_format_args(report)),
               std::format_error);
  EXPECT_THROW(tjg::format("{:|{}-{}}", report, 12, 4), std::format_error);

  const styled_text words[][2] = {{"abcd efgh", "X"}};
  EXPECT_EQ(tjg::format("{:1|0.4|*}", table(words)),
            "abcd      X\n    efgh   ");
  const styled_text uneven[][2] = {{"aa aa aa", "bb bb bb"}};
  EXPECT_EQ(tjg::format("{:13|4-8!|4-8!}", table(uneven)),
            "aa aa   bb bb");
}

TEST(table_test, column_truncation) {
  const styled_text rows[][2] = {{"abcd efgh\n12345678", "X"}};
  const auto report = table(rows);
  EXPECT_EQ(tjg::format("{:|<5!|1}", report), "abcd   X\n12345   ");
  EXPECT_EQ(tjg::format("{:|<{}!|1}", report, 5),
            tjg::format("{:|<5!|1}", report));
  EXPECT_THROW((void)std::vformat("{:|5!.2}", std::make_format_args(report)),
               std::format_error);
  EXPECT_THROW((void)std::vformat("{:|5.2!}", std::make_format_args(report)),
               std::format_error);
  const styled_text columns[][9] = {
    {"1", "2", "3", "4", "5", "6", "7", "8", "abcdefgh"}};
  EXPECT_EQ(tjg::format("{:|||||||||{}-{}!}", table(columns), 4, 5),
            "1  2  3  4  5  6  7  8  abcde");
  const u8styled_text unicode[][1] = {
    {bold(u8"abc") + underline(u8"e\u0301\u6771x")}};
  const u8styled_text prefix[][1] = {
    {bold(u8"abc") + underline(u8"e\u0301")}};
  EXPECT_EQ(tjg::format(u8"{:|5!}", table(unicode)),
            tjg::format(u8"{:|5}", table(prefix)));
}
} // namespace
