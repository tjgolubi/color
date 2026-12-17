#include <tjg/color.hpp>
#include <tjg/strutil.hpp>
#include <tjg/utf_transcode.hpp>
#include "test-support.h"

#include <stdexcept>

namespace {

using namespace tjg;

constexpr auto invalid_utf8_byte = char8_t{0xff};

static_assert(is_printable(' ') && !is_graph(' '));
static_assert(!is_printable('\t') && !is_printable('\x7f'));
static_assert(is_graph(static_cast<char>(0xff)) && is_graph(L'\u754c'));
static_assert(is_punct('$') && !is_punct(L'\u2014'));
static_assert(is_whitespace('\v') && !is_whitespace(L'\u00a0'));
static_assert(trim(" \tword\r\n") == "word");
static_assert(center("x", 4, '.') == ".x..");
static_assert(left_justify(L"x", 3) == L"x  ");
static_assert(right_justify(L"x", 3, L'.') == L"..x");
static_assert(match_length("yes", "yet").lhs_offset == 2);
static_assert(to_upper('q') == 'Q' && to_lower(L'Q') == L'q');
static_assert(to_upper(L'\u00e9') == L'\u00e9');
static_assert(to_lower(static_cast<char>(0xff)) == static_cast<char>(0xff));
static_assert(to_upper("iPhone") == "IPHONE");
static_assert(to_lower(L"\u00c9A") == L"\u00c9a");
static_assert(compare_caseless('F', 'f') == 0);
static_assert(compare_caseless("Test", "tEsT") == 0);
static_assert(compare_caseless(L"a", L"AB") < 0);

template<typename Text>
concept CanBorrow = requires(Text&& text) {
  tjg::split(std::forward<Text>(text));
  tjg::trim(std::forward<Text>(text));
};
static_assert(CanBorrow<std::string&> && CanBorrow<std::string_view>);
static_assert(!CanBorrow<std::string>);

TEST(StrUtil, StandardStringFamily) {
  auto check = []<TextCodeUnit Char> {
    const auto text = utf_transcode<Char>("  one two  ");
    const auto one = utf_transcode<Char>("one");
    const auto two = utf_transcode<Char>("two");
    const auto fields = split(text);
    ASSERT_EQ(fields.size(), 2u);
    EXPECT_EQ(fields[0], one);
    EXPECT_EQ(fields[1], two);
    EXPECT_EQ(trim(text), utf_transcode<Char>("one two"));
    EXPECT_EQ(match_length(fields[0], one).count, 3u);
    EXPECT_EQ(center(one, 6), utf_transcode<Char>(" one  "));
  };
  check.template operator()<char>();
  check.template operator()<wchar_t>();
  check.template operator()<char8_t>();
  check.template operator()<char16_t>();
  check.template operator()<char32_t>();
}

template<typename Lhs, typename Rhs>
concept CanAppend = requires(Lhs& lhs, const Rhs& rhs) {
  tjg::append(lhs, rhs);
};

static_assert(!CanAppend<std::string, std::u8string>);

TEST(StrUtil, AppendInDestinationEncoding) {
  const auto check = []<TextCodeUnit To>() {
    const auto check_source = []<TextCodeUnit From>() {
      const auto source = utf_transcode<From>(
        std::u8string_view{u8"\u00e9\0\u6771", 6});
      const auto converted = utf_transcode<To>(source);
      auto result = utf_transcode<To>("start");
      auto expected = result;
      expected.append(converted);
      EXPECT_EQ(&tjg::append(result, source), &result);
      EXPECT_EQ(result, expected);
      expected.append(converted);
      EXPECT_EQ(&tjg::append(result, std::basic_string_view<From>{source}), &result);
      EXPECT_EQ(result, expected);
      expected.append(utf_transcode<To>(source.c_str()));
      EXPECT_EQ(&tjg::append(result, source.c_str()), &result);
      EXPECT_EQ(result, expected);
    };
    check_source.template operator()<char>();
    check_source.template operator()<wchar_t>();
    check_source.template operator()<char8_t>();
    check_source.template operator()<char16_t>();
    check_source.template operator()<char32_t>();
  };
  check.template operator()<wchar_t>();
  check.template operator()<char8_t>();
  check.template operator()<char16_t>();
  check.template operator()<char32_t>();

  std::u8string overlapping = u8"abc";
  tjg::append(overlapping, std::u8string_view{overlapping}.substr(1));
  EXPECT_EQ(overlapping, u8"abcbc");
  tjg::append(overlapping, overlapping);
  EXPECT_EQ(overlapping, u8"abcbcabcbc");

  std::u8string malformed;
  tjg::append(malformed, std::u8string{char8_t{0xff}});
  EXPECT_EQ(malformed, std::u8string{char8_t{0xff}});
  std::u16string repaired;
  tjg::append(repaired, malformed);
  EXPECT_EQ(repaired, u"\ufffd");
}

TEST(StrUtil, ClassificationUsesWholeGraphemes) {
  EXPECT_TRUE(is_printable(u8" "));
  EXPECT_TRUE(is_printable(u"\u00a0"));
  EXPECT_FALSE(is_graph(U"\u00a0"));
  EXPECT_TRUE(is_graph(U"\u0301"));
  EXPECT_TRUE(is_graph(u8"\U0001f469\u200d\U0001f4bb"));
  EXPECT_FALSE(is_printable(u"\r\n"));
  EXPECT_TRUE(is_whitespace(u"\r\n"));
  EXPECT_FALSE(is_whitespace(u8" \u0301"));
  EXPECT_TRUE(is_punct(U"\u2014"));
  EXPECT_FALSE(is_punct(u8"$"));
  EXPECT_FALSE(is_printable(u8"ab"));
  EXPECT_FALSE(is_printable(std::u8string{invalid_utf8_byte}));
}

TEST(StrUtil, SplitAndTrim) {
  EXPECT_EQ(split("  one  two  "),
            (std::vector<std::string_view>{"one", "two"}));
  EXPECT_EQ(split("a,,b,", ','), (std::vector<std::string_view>{"a", "", "b", ""}));
  EXPECT_EQ(split("", ','), (std::vector<std::string_view>{""}));
  EXPECT_TRUE(split("").empty());
  EXPECT_EQ(split(L"-a--b-", [](wchar_t c) { return c == L'-'; }),
            (std::vector<std::wstring_view>{L"a", L"b"}));
  EXPECT_EQ(split(u8"a\u0301b", u8"a"),
            (std::vector<std::u8string_view>{u8"a\u0301b"}));
  EXPECT_EQ(split(u8"a\u0301b", u8"a\u0301"),
            (std::vector<std::u8string_view>{u8"", u8"b"}));
  EXPECT_EQ(split(u8"10\u00a0kg next"),
            (std::vector<std::u8string_view>{u8"10\u00a0kg", u8"next"}));
  EXPECT_EQ(trim(u"\u00a010\u00a0kg\r\n"), u"10\u00a0kg");
  const auto malformed = std::u8string{invalid_utf8_byte, u8' '};
  EXPECT_EQ(trim(malformed), std::u8string{invalid_utf8_byte});
  EXPECT_EQ(trim(U" \u0301 "), U" \u0301");
  EXPECT_EQ(ltrim(L"..a..", [](wchar_t c) { return c == L'.'; }), L"a..");
  EXPECT_EQ(rtrim(L"..a..", [](wchar_t c) { return c == L'.'; }), L"..a");
}

TEST(StrUtil, WordPunctuation) {
  EXPECT_EQ(split_words("'tis dogs' don't 'hello' self-contained - '"),
            (std::vector<std::string_view>{
              "'tis", "dogs'", "don't", "'hello'", "self-contained"}));
  EXPECT_EQ(split_words(u"don\u2019t \u00e9\u2010t \u754c\u2011\u754c"),
            (std::vector<std::u16string_view>{
              u"don\u2019t", u"\u00e9\u2010t", u"\u754c\u2011\u754c"}));
  EXPECT_EQ(split_words(U"10\u00a0kg ! \x1b done"),
            (std::vector<std::u32string_view>{U"10\u00a0kg", U"done"}));
}

TEST(StrUtil, MatchReportsBothOffsets) {
  const auto exact = match_length(u8"\u00e9x", u8"\u00e9y");
  EXPECT_EQ(exact.count, 1u);
  EXPECT_EQ(exact.lhs_offset, 2u);
  EXPECT_EQ(exact.rhs_offset, 2u);
  const auto matched = match_length(u8"\u00e9x", u8"e\u0301y",
    [](std::u8string_view l, std::u8string_view r) {
      return l == u8"\u00e9" && r == u8"e\u0301";
    });
  EXPECT_EQ(matched.count, 1u);
  EXPECT_EQ(matched.lhs_offset, 2u);
  EXPECT_EQ(matched.rhs_offset, 3u);
  EXPECT_EQ(match_length(std::u8string{invalid_utf8_byte, u8'x'},
                         std::u8string{invalid_utf8_byte, u8'y'}).count, 1u);
}

TEST(StrUtil, JustificationUsesDisplayColumns) {
  EXPECT_EQ(center(u8"\u6771\u4eac", 7, u8"\u00b7"), u8"\u00b7\u6771\u4eac\u00b7\u00b7");
  EXPECT_EQ(left_justify(u"\u754c", 3), u"\u754c ");
  EXPECT_EQ(right_justify(U"\u754c", 3), U" \u754c");
  EXPECT_EQ(right_justify(u8"\u754c", 1), u8"\u754c");
  EXPECT_EQ(center(std::u8string{u8"x"}, 3, u8"a\u0301"), u8"a\u0301xa\u0301");
  EXPECT_THROW((void)center(u8"full", 1, u8"\u754c"), std::invalid_argument);
  EXPECT_THROW((void)center(u"full", 1, u"xy"), std::invalid_argument);
  EXPECT_THROW((void)center(U"full", 1, U"\u0301"), std::invalid_argument);
  EXPECT_THROW((void)center(u8"", 0, std::u8string{invalid_utf8_byte}),
               std::invalid_argument);
  EXPECT_THROW((void)center(u8"", 0, u8""), std::invalid_argument);
}

TEST(StrUtil, UnicodeCaseMappingsAndContext) {
  const auto check = []<TextCodeUnit Char> {
    const auto encode = [](std::u32string_view text) {
      return utf_transcode<Char>(text);
    };
    EXPECT_EQ(to_upper(encode(U"Stra\u00dfe \uFB03")), encode(U"STRASSE FFI"));
    EXPECT_EQ(to_lower(encode(U"\u0130")), encode(U"i\u0307"));
    EXPECT_EQ(to_lower(encode(U"\u0391\u03A3")), encode(U"\u03B1\u03C2"));
    EXPECT_EQ(to_lower(encode(U"\u0391\u0301\u03A3\u0301\u0391")),
              encode(U"\u03B1\u0301\u03C3\u0301\u03B1"));
    EXPECT_EQ(to_lower(encode(U"\u0391\u03A3\u0301.")),
              encode(U"\u03B1\u03C2\u0301."));
    EXPECT_EQ(to_lower(encode(U"\u03A3")), encode(U"\u03C3"));
    EXPECT_EQ(to_lower(encode(U"\U00010400")), encode(U"\U00010428"));
    EXPECT_EQ(to_upper(encode({U"a\0b", 3})), encode({U"A\0B", 3}));
  };
  check.template operator()<char8_t>();
  check.template operator()<char16_t>();
  check.template operator()<char32_t>();
}

TEST(StrUtil, CapitalizePreservesOtherText) {
  EXPECT_EQ(capitalize("'tis iPhone self-contained"), "'Tis IPhone Self-contained");
  EXPECT_EQ(capitalize(L"..iPhone\t'hello'"), L"..IPhone\t'Hello'");
  EXPECT_EQ(capitalize(u8"\u00dfART \u01c6ABC iPhone"), u8"SsART \u01c5ABC IPhone");
  EXPECT_EQ(capitalize(u"'\u00e9' self-contained"), u"'\u00c9' Self-contained");
  EXPECT_EQ(capitalize(U"42alpha\n\U00010428!"), U"42Alpha\n\U00010400!");
}

TEST(StrUtil, CanonicalCaselessComparison) {
  EXPECT_TRUE(compare_caseless(u8"Stra\u00dfe", u8"STRASSE") == 0);
  EXPECT_TRUE(compare_caseless(u"\u00c9", u"e\u0301") == 0);
  EXPECT_TRUE(compare_caseless(U"\u03a3\u03c2", U"\u03c3\u03c3") == 0);
  EXPECT_TRUE(compare_caseless(U"\uac01", U"\u1100\u1161\u11a8") == 0);
  EXPECT_TRUE(compare_caseless(u8"a\u0301\u0327", u8"A\u0327\u0301") == 0);
  EXPECT_TRUE(compare_caseless(u8"a\u0345\u0301", u8"A\u0301\u03b9") == 0);
  EXPECT_TRUE(compare_caseless(u"\u0130", u"i") != 0);
  EXPECT_TRUE(compare_caseless(U"\uff21", U"a") != 0);
  EXPECT_TRUE(compare_caseless(u8"Stra\u00dfe", u8"STRASSEN") < 0);
}

TEST(StrUtil, CasingPreservesMalformedUnits) {
  EXPECT_EQ(to_upper(std::u8string{u8'a', invalid_utf8_byte, u8'b'}),
            (std::u8string{u8'A', invalid_utf8_byte, u8'B'}));
  EXPECT_EQ(capitalize(std::u8string{invalid_utf8_byte, u8'a', u8'b', u8'c'}),
            (std::u8string{invalid_utf8_byte, u8'A', u8'b', u8'c'}));
  EXPECT_EQ(to_lower(std::u16string{u'A', char16_t{0xd800}, u'B'}),
            (std::u16string{u'a', char16_t{0xd800}, u'b'}));
  EXPECT_EQ(to_upper(std::u32string{U'a', char32_t{0xffffffffu}, U'b'}),
            (std::u32string{U'A', char32_t{0xffffffffu}, U'B'}));
  EXPECT_TRUE(compare_caseless(std::u8string{invalid_utf8_byte, u8'A'},
                               std::u8string{invalid_utf8_byte, u8'a'}) == 0);
  EXPECT_TRUE(compare_caseless(std::u8string{invalid_utf8_byte},
                               std::u8string{char8_t{0xfe}}) > 0);
  EXPECT_TRUE(compare_caseless(std::u8string{invalid_utf8_byte}, u8"\ufffd") != 0);
}

TEST(StyledStrUtil, SplittingAndTrimmingPreserveGroups) {
  using namespace tjg::color;
  const auto outer = bg(term_color::blue);
  const auto accent = fg(term_color::red);
  auto text = styled_text{"  ", faint()} + styled_text{"don", bold()}
            + styled_text{"'t", accent} + styled_text{" ", underline()}
            + styled_text{"stop ", faint()};
  text.style(outer);
  const auto words = split_words(text);
  ASSERT_EQ(words.size(), 2u);
  auto expected = styled_text{"don", bold()} + styled_text{"'t", accent};
  expected.style(outer);
  EXPECT_TRUE(strictly_equal(words[0], expected));
  EXPECT_EQ(words[1].text_view(), "stop");
  EXPECT_EQ(words[1].style(), outer);
  EXPECT_EQ(trim(text).text_view(), "don't stop");
  EXPECT_EQ(ltrim(text).text_view(), "don't stop ");
  EXPECT_EQ(rtrim(text).text_view(), "  don't stop");
  EXPECT_TRUE(equal_with_outer_style(split(text)[0], expected));

  auto fields = split(styled_text{"a,,b,", outer}, ',');
  ASSERT_EQ(fields.size(), 4u);
  EXPECT_TRUE(fields[1].empty());
  EXPECT_TRUE(fields[3].empty());
  EXPECT_EQ(fields[1].style(), outer);
  EXPECT_TRUE(strictly_equal(trim(styled_text{" ", outer}),
                             styled_text{"", outer}));
  EXPECT_EQ(text.text_view(), "  don't stop ");
}

TEST(StyledStrUtil, UnicodeUnitsUseSpanBoundaries) {
  using namespace tjg::color;
  const auto text = u8styled_text{u8"a", bold()}
                  + u8styled_text{u8"\u0301b", underline()};
  const auto fields = split(text, u8"a");
  ASSERT_EQ(fields.size(), 2u);
  EXPECT_TRUE(fields[0].empty());
  EXPECT_EQ(fields[1].text_view(), u8"\u0301b");
  EXPECT_TRUE(fields[1] == u8styled_text(u8"\u0301b", underline()));
  EXPECT_EQ(trim(text, [](std::u8string_view g) { return g == u8"a"; })
              .text_view(), u8"\u0301b");

  const auto prefix = match_length(text,
    u8styled_text{u8"a", faint()} + u8styled_text{u8"\u0301c"});
  EXPECT_EQ(prefix.count, 2u);
  EXPECT_EQ(prefix.lhs_offset, 3u);
  EXPECT_EQ(prefix.rhs_offset, 3u);
  EXPECT_TRUE(compare_caseless(text, u8styled_text{u8"\u00c1B"}) == 0);
}

TEST(StyledStrUtil, CasingKeepsStyleThroughExpansionAndContext) {
  using namespace tjg::color;
  auto text = u8styled_text{u8"Stra", bold()} + u8styled_text{u8"\u00dfe", faint()};
  text.style(underline());
  auto expected = u8styled_text{u8"STRA", bold()} + u8styled_text{u8"SSE", faint()};
  expected.style(underline());
  EXPECT_TRUE(strictly_equal(to_upper(text), expected));
  EXPECT_EQ(text.text_view(), u8"Stra\u00dfe");
  EXPECT_TRUE(compare_caseless(text, expected) == 0);

  const auto greek = u16styled_text{u"\u0391", bold()}
                   + u16styled_text{u"\u03a3", faint()}
                   + u16styled_text{u"\u0301", underline()};
  const auto lowered = u16styled_text{u"\u03b1", bold()}
                     + u16styled_text{u"\u03c2", faint()}
                     + u16styled_text{u"\u0301", underline()};
  EXPECT_TRUE(strictly_equal(to_lower(greek), lowered));
  EXPECT_EQ(to_lower(greek + u16styled_text{u"\u0391"}).text_view(),
            u"\u03b1\u03c3\u0301\u03b1");

  const auto camel = wstyled_text{L"'i", bold()} + wstyled_text{L"Phone'", faint()};
  const auto title = wstyled_text{L"'I", bold()} + wstyled_text{L"Phone'", faint()};
  EXPECT_TRUE(strictly_equal(capitalize(camel), title));
  EXPECT_EQ(capitalize(u32styled_text{U"\u00dfART"}).text_view(), U"SsART");
  EXPECT_EQ(to_upper(styled_text{"a\xff" "b"}).text_view(), "A\xff" "B");
}

TEST(StyledStrUtil, PaddingMatchesFormatting) {
  using namespace tjg::color;
  const auto outer = bg(term_color::blue);
  auto absolute = fg(term_color::red);
  absolute.absolute(true);
  auto text = styled_text{"x", bold()} + styled_text{"y", absolute};
  text.style(outer);
  EXPECT_EQ(std::format("{}", left_justify(text, 7, '.')),
            std::format("{:.<7}", text));
  EXPECT_EQ(std::format("{}", right_justify(text, 7, '.')),
            std::format("{:.>7}", text));
  EXPECT_EQ(std::format("{}", center(text, 7, '.')),
            std::format("{:.^7}", text));
  EXPECT_EQ(center(text, 7).style(), outer);
  EXPECT_TRUE(strictly_equal(center(text, 1), text));

  const auto utf = u8styled_text{u8"\u6771\u4eac", absolute};
  EXPECT_EQ(std::format("{}", center(utf, 7, u8"\u00b7")),
            std::format("{:\xc2\xb7^7}", utf));
  EXPECT_THROW((void)center(utf, 1, u8"\u754c"), std::invalid_argument);
  const auto wide = wstyled_text{L"x", absolute};
  EXPECT_EQ(std::format(L"{}", right_justify(wide, 3)),
            std::format(L"{:>3}", wide));
  const auto empty = styled_text{"", absolute};
  EXPECT_EQ(std::format("{}", center(empty, 3)), std::format("{:^3}", empty));
}

} // namespace
