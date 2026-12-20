#include <tjg/color/styled_text.hpp>
#include <tjg/color.hpp>
#include "test-support.h"

#include <format>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include <cstddef>
#include <cstdint>

namespace {
using namespace tjg::color;

template<typename Char>
auto ascii(std::string_view value) -> std::basic_string<Char> {
  return {value.begin(), value.end()};
}

template<typename Char>
auto encoded(std::u32string_view value) -> std::basic_string<Char> {
  auto result = std::basic_string<Char>{};
  for (auto cp : value) {
    if constexpr (std::is_same_v<Char, char8_t>) {
      if (cp < 0x80) {
        result.push_back(static_cast<Char>(cp));
      } else {
        const int count = cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
        result.push_back(static_cast<Char>(
          (0xff << (8 - count)) | (cp >> (6 * (count - 1)))));
        for (int i = count - 2; i >= 0; --i)
          result.push_back(static_cast<Char>(0x80 | ((cp >> (6 * i)) & 63)));
      }
    } else {
      if constexpr (sizeof(Char) == 2) {
        if (cp >= 0x10000) {
          cp -= 0x10000;
          result.push_back(static_cast<Char>(0xd800 + (cp >> 10)));
          result.push_back(static_cast<Char>(0xdc00 + (cp & 1023)));
          continue;
        }
      }
      result.push_back(static_cast<Char>(cp));
    }
  }
  return result;
}

template<typename Char>
auto plain(const std::vector<basic_styled_text<Char>>& lines)
  -> std::vector<std::basic_string<Char>>
{
  auto result = std::vector<std::basic_string<Char>>{};
  for (const auto& line : lines)
    result.push_back(line.plain_text());
  return result;
}

template<typename Char>
auto rendered(const basic_styled_text<Char>& text) -> std::basic_string<Char> {
  if constexpr (std::is_same_v<Char, wchar_t>) {
    return std::format(L"{}", text);
  } else {
    const auto bytes = std::format("{}", text);
    return ascii<Char>(bytes);
  }
}

template<typename Char> class WordWrap : public testing::Test {};
using Characters = testing::Types<char8_t>;
TYPED_TEST_SUITE(WordWrap, Characters);

TEST(WrapMeasurement, ExplicitLinesAndNormalizedText) {
  const auto input = styled_text{"one two ", bold()} + styled_text{"three  \n\n"}
                   + styled_text{"\x1b[31mfour\x1b[0m\t5\n \n", underline()};
  const auto [word, hyphenated, line, count] = measure_wrap(input);
  EXPECT_EQ(word, 5u);
  EXPECT_EQ(hyphenated, 5u);
  EXPECT_EQ(line, 13u);
  EXPECT_EQ(count, 3u);
  EXPECT_EQ(count, word_wrap(input, line).size());

  const auto blank = measure_wrap(wstyled_text{L" \t\n\n"});
  EXPECT_EQ(blank.longest_word, 0u);
  EXPECT_EQ(blank.longest_hyphenated, 0u);
  EXPECT_EQ(blank.longest_line, 0u);
  EXPECT_EQ(blank.line_count, 0u);

  const auto wide = measure_wrap(wstyled_text{L"left,right"});
  EXPECT_EQ(wide.longest_word, 5u);
  EXPECT_EQ(wide.longest_line, 10u);
  EXPECT_EQ(wide.line_count, 1u);
}

TEST(WrapMeasurement, VisibleHyphensStayWithinWords) {
  const auto compound = styled_text{"self-", underline()} + "determined";
  const auto measured = measure_wrap(compound);
  EXPECT_EQ(measured.longest_word, 15u);
  EXPECT_EQ(measured.longest_hyphenated, 10u);
  EXPECT_EQ(measured.longest_line, 15u);
  EXPECT_EQ(measure_wrap(wstyled_text{L"self-determined"}).longest_word, 15u);
  EXPECT_EQ(measure_wrap(u8styled_text{u8"self\u2010determined"}).longest_word, 15u);
  EXPECT_EQ(plain(word_wrap(compound, 10)),
            (std::vector<std::string>{"self-", "determined"}));
}

TEST(WrapMeasurement, GraphemesAndPreferredBreaks) {
  const auto text = u8styled_text{u8"abc\u00ad"} + underline(u8"def")
                  + u8"\r\n10\u00a0kg\n\u03c0\u0302\u754c\u754c";
  const auto measured = measure_wrap(text);
  EXPECT_EQ(measured.longest_word, 6u); // The soft hyphen stays within its word.
  EXPECT_EQ(measured.longest_line, 6u);
  EXPECT_EQ(measured.line_count, 3u);
  EXPECT_EQ(measured.line_count, word_wrap(text, measured.longest_line).size());

  const auto soft = measure_wrap(u8styled_text{u8"abc\u00addef"});
  EXPECT_EQ(soft.longest_word, 6u);
  EXPECT_EQ(soft.longest_hyphenated, 4u);
  EXPECT_EQ(soft.longest_line, 6u);

  const auto combined = measure_wrap(u8styled_text{u8"self-determined pre\u00addetermined"});
  EXPECT_EQ(combined.longest_word, 15u);
  EXPECT_EQ(combined.longest_hyphenated, 10u);
  EXPECT_EQ(combined.longest_line, 29u);
  EXPECT_EQ(combined.line_count, 1u);

  const auto hard = measure_wrap(u8styled_text{u8"10\u00a0kg"});
  EXPECT_EQ(hard.longest_word, 5u);
  EXPECT_EQ(hard.longest_hyphenated, 5u);
  EXPECT_EQ(hard.longest_line, 5u);

  const auto ideographic = measure_wrap(u8styled_text{u8"\u754c\u754c"});
  EXPECT_EQ(ideographic.longest_word, 2u);
  EXPECT_EQ(ideographic.longest_line, 4u);

  const auto marked = measure_wrap(u8styled_text{u8"\u03c0\u0302"});
  EXPECT_EQ(marked.longest_word, 1u);
  EXPECT_EQ(marked.longest_line, 1u);
}

TEST(WrapMeasurement, ExplicitUtfEncodingsAgree) {
  const auto utf8 = measure_wrap(u8styled_text{u8"ab\u00adcd\n\u754c\n\U0001f600"});
  const auto utf16 = measure_wrap(u16styled_text{u"ab\u00adcd\n\u754c\n\U0001f600"});
  const auto utf32 = measure_wrap(u32styled_text{U"ab\u00adcd\n\u754c\n\U0001f600"});
  EXPECT_EQ(utf8.longest_word, 4u);
  EXPECT_EQ(utf8.longest_hyphenated, 3u);
  EXPECT_EQ(utf8.longest_line, 4u);
  EXPECT_EQ(utf8.line_count, 3u);
  for (const auto& measured : {utf16, utf32}) {
    EXPECT_EQ(measured.longest_word, utf8.longest_word);
    EXPECT_EQ(measured.longest_hyphenated, utf8.longest_hyphenated);
    EXPECT_EQ(measured.longest_line, utf8.longest_line);
    EXPECT_EQ(measured.line_count, utf8.line_count);
  }
} // ExplicitUtfEncodingsAgree

TEST(WrapMeasurement, HangingIndent) {
  const auto check = []<typename Char>(std::basic_string<Char> input) {
    const auto verify = [](const auto& measured) {
      EXPECT_EQ(measured.longest_word, 13u);
      EXPECT_EQ(measured.longest_hyphenated, 13u);
      EXPECT_EQ(measured.longest_line, 17u);
      EXPECT_EQ(measured.line_count, 1u);
    };
    verify(tjg::measure_wrap(input, 4));
    verify(tjg::measure_wrap(input.c_str(), 4));
    verify(tjg::measure_wrap(std::basic_string_view<Char>{input}, 4));
    verify(measure_wrap(basic_styled_text<Char>{input}, 4));
  };
  check(ascii<char>("extraordinary cat"));
  check(ascii<wchar_t>("extraordinary cat"));
  check(ascii<char8_t>("extraordinary cat"));
  check(ascii<char16_t>("extraordinary cat"));
  check(ascii<char32_t>("extraordinary cat"));

  const auto text = styled_text{"self-", underline()} + "determined\n\ncat";
  const auto measured = measure_wrap(text, 4);
  EXPECT_EQ(measured.longest_word, 15u);
  EXPECT_EQ(measured.longest_hyphenated, 14u);
  EXPECT_EQ(measured.longest_line, 15u);
  EXPECT_EQ(measured.line_count, 3u);
  const auto blank = tjg::measure_wrap("\n  \n", 4);
  EXPECT_EQ(blank.longest_line, 0u);
  EXPECT_EQ(blank.longest_hyphenated, 0u);
  EXPECT_EQ(blank.line_count, 0u);
  const auto later = tjg::measure_wrap("\nabcde\n", 4);
  EXPECT_EQ(later.longest_word, 9u);
  EXPECT_EQ(later.longest_hyphenated, 9u);
  EXPECT_EQ(later.longest_line, 9u);
  EXPECT_EQ(later.line_count, 2u);
  const auto soft = tjg::measure_wrap(u8"abc\u00addefg", 2);
  EXPECT_EQ(soft.longest_word, 7u);
  EXPECT_EQ(soft.longest_hyphenated, 6u);
  EXPECT_EQ(soft.longest_line, 7u);
}

TEST(WrapMeasurement, NumericPunctuation) {
  const auto check = []<typename Char>(std::basic_string<Char> input) {
    using string = std::basic_string<Char>;
    using text = basic_styled_text<Char>;
    const auto expected = std::vector<string>{
      ascii<Char>("ab"), ascii<Char>("1,234.56")};
    EXPECT_EQ(tjg::word_wrap(input, 8), expected);
    EXPECT_EQ(plain(word_wrap(text{input}, 8)), expected);
    const auto measured = tjg::measure_wrap(input);
    EXPECT_EQ(measured.longest_word, 8u);
    EXPECT_EQ(measured.longest_hyphenated, 8u);
    EXPECT_EQ(measure_wrap(text{input}).longest_word, 8u);
    EXPECT_EQ(tjg::measure_wrap(input, 2).longest_word, 10u);
    EXPECT_EQ(tjg::word_wrap(ascii<Char>("12.abc"), 4),
              (std::vector<string>{ascii<Char>("12."), ascii<Char>("abc")}));
    EXPECT_EQ(tjg::word_wrap(ascii<Char>("abc,12"), 4),
              (std::vector<string>{ascii<Char>("abc,"), ascii<Char>("12")}));
  };
  check(ascii<char>("ab 1,234.56"));
  check(ascii<wchar_t>("ab 1,234.56"));
  check(ascii<char8_t>("ab 1,234.56"));
  check(ascii<char16_t>("ab 1,234.56"));
  check(ascii<char32_t>("ab 1,234.56"));

  const auto unicode = u8"abc \u0663.\u0661\u0664";
  EXPECT_EQ(tjg::word_wrap(unicode, 6),
            (std::vector<std::u8string>{u8"abc", u8"\u0663.\u0661\u0664"}));
  EXPECT_EQ(tjg::measure_wrap(unicode).longest_word, 4u);
  EXPECT_EQ(tjg::measure_wrap(unicode).longest_hyphenated, 4u);
}

TYPED_TEST(WordWrap, AsciiAndPhysicalLines) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  auto check = [](std::string_view input,
                  std::initializer_list<std::string_view> expected) {
    auto wanted = std::vector<std::basic_string<Char>>{};
    for (const auto line : expected)
      wanted.push_back(ascii<Char>(line));
    EXPECT_EQ(plain(word_wrap(text{ascii<Char>(input)}, 16)), wanted);
  };
  check("", {});
  check("\t\n \n", {});
  check("a\n\nb\n\n", {"a", "", "b"});
  check("\n\na\n", {"", "", "a"});
  check("  a  b  ", {"  a  b"});
  check("a\r\nb", {"a", "b"});
  check("a\t\v\f\rb", {"a    b"});
  check("one two three four five", {"one two three", "four five"});
  check("abcdefghijklmnop next", {"abcdefghijklmnop", "next"});
  check("abcdefghi  klmnopqr", {"abcdefghi", "klmnopqr"});
  check("a                b", {"a", "b"});
  check("                 b", {"b"});
  check("abcdefghijklmnopqrstuvwxyz", {"abcdefghijklmno-", "pqrstuvwxyz"});
  check("abc abcdefghijklmnopqrstuvwxyz",
        {"abc abcdefghijk-", "lmnopqrstuvwxyz"});
  check("abcdefghijklmn abcdefghijklmnopqrstuvwxyz",
        {"abcdefghijklmn", "abcdefghijklmno-", "pqrstuvwxyz"});
}

TYPED_TEST(WordWrap, BlankLinesPreservePaddingStyle) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto red = bg(term_color::red);
  for (const auto style : {red, absolute(red)}) {
    const auto lines = word_wrap(text{ascii<Char>("\na\n\n \t\nb"), style}, 16);
    ASSERT_EQ(lines.size(), 5u);
    const auto padding = rendered(text{std::basic_string<Char>(16, ' '), style});
    for (const auto i : {0, 2, 3}) {
      EXPECT_TRUE(lines[i].empty());
      EXPECT_EQ(lines[i].style(), style);
      if constexpr (std::is_same_v<Char, char8_t>) {
        EXPECT_EQ(ascii<Char>(std::format("{:16}", lines[i])), padding);
      } else {
        EXPECT_EQ(std::format(L"{:16}", lines[i]), padding);
      }
    }
  }
}

TYPED_TEST(WordWrap, HangingIndent) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto check = [](std::string_view input, std::size_t width,
                        std::size_t indent,
                        std::initializer_list<std::string_view> expected) {
    auto wanted = std::vector<std::basic_string<Char>>{};
    for (const auto line : expected)
      wanted.push_back(ascii<Char>(line));
    EXPECT_EQ(plain(word_wrap(text{ascii<Char>(input)}, width, indent)), wanted);
  };
  check("- one two three four", 9, 2, {"- one two", "  three", "  four"});
  check("  a b c d\n \t\n e\n\t ", 8, 2, {"  a b c", "  d", "", "   e"});
  check("\nx", 6, 2, {"", "  x"});
  check("\n \t\n", 6, 2, {});
  check("first\nabcdef", 6, 2, {"first", "  abc-", "  def"});

  EXPECT_EQ(plain(word_wrap(text{encoded<Char>(U"x\n10\u00a0kg")}, 6, 2)),
            (std::vector{ascii<Char>("x"), ascii<Char>("  10"), ascii<Char>("  kg")}));
  EXPECT_EQ(plain(word_wrap(text{encoded<Char>(U"x\n\u754c\u754c\u754c")}, 6, 2)),
            (std::vector{ascii<Char>("x"), encoded<Char>(U"  \u754c\u754c"),
                         encoded<Char>(U"  \u754c")}));

  const auto root = bg(term_color::red);
  const auto child = text{ascii<Char>("hi"), absolute(underline())};
  auto input = text{ascii<Char>("first\n")} + child;
  input.style(root);
  auto expected = text{ascii<Char>("  ")} + child;
  expected.style(root);
  const auto lines = word_wrap(input, 6, 2);
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(lines[1], expected);
}

TYPED_TEST(WordWrap, WidthValidatedBeforeInput) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  for (const auto width : {std::size_t{0}, std::size_t{3}}) {
    EXPECT_THROW((void)word_wrap(text{}, width), std::invalid_argument);
    EXPECT_THROW((void)word_wrap(text{ascii<Char>(" \n")}, width),
                 std::invalid_argument);
  }
  EXPECT_THROW((void)word_wrap(text{}, 6, 3), std::invalid_argument);
  EXPECT_THROW((void)word_wrap(text{}, 4, std::numeric_limits<std::size_t>::max()),
               std::invalid_argument);
  EXPECT_EQ(plain(word_wrap(text{encoded<Char>(U"\u754c\u754c\u754c")}, 4)),
            (std::vector{encoded<Char>(U"\u754c\u754c"),
                         encoded<Char>(U"\u754c")}));
  const auto input = ascii<Char>("a b");
  EXPECT_EQ(plain(word_wrap(text{input},
                           std::numeric_limits<std::size_t>::max())),
            (std::vector{input}));
}

TYPED_TEST(WordWrap, PunctuationAndQuotes) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto prefix = ascii<Char>("12345678");
  const auto suffix = ascii<Char>("abcdefgh");
  for (const auto cp : U",.;:!?/-)\u3001\u3002\uff09") {
    if (cp == 0) continue;
    const auto punctuation = encoded<Char>(std::u32string{cp});
    const auto lines = plain(word_wrap(
      text{prefix + punctuation + suffix}, 16));
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], prefix + punctuation);
    EXPECT_EQ(lines[1], suffix);
  }
  for (const auto cp : U"('\"\u2019\u201c\u301e\uff02\uff07") {
    if (cp == 0) continue;
    const auto punctuation = encoded<Char>(std::u32string{cp});
    const auto lines = plain(word_wrap(
      text{prefix + punctuation + suffix}, 16));
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0].back(), Char{'-'});
  }
  const auto lines = plain(word_wrap(text{ascii<Char>("123456789 don't")}, 16));
  ASSERT_EQ(lines.size(), 1u);
  EXPECT_EQ(lines[0], ascii<Char>("123456789 don't"));
}

TYPED_TEST(WordWrap, UnicodeWidthsAndWhitespace) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  auto lines = plain(word_wrap(
    text{encoded<Char>(U"abcdefghijklmno\u754c")}, 16));
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(lines[0], ascii<Char>("abcdefghijklmno-"));
  EXPECT_EQ(lines[1], encoded<Char>(U"\u754c"));
  lines = plain(word_wrap(
    text{encoded<Char>(U"12345678901234\U0001f600")}, 16));
  ASSERT_EQ(lines.size(), 1u);
  EXPECT_EQ(lines[0], encoded<Char>(U"12345678901234\U0001f600"));
  lines = plain(word_wrap(text{encoded<Char>(U"\U0001f600\U0001f600\U0001f600"
    U"\U0001f600\U0001f600\U0001f600\U0001f600\U0001f600\U0001f600")}, 16));
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(lines[0], encoded<Char>(U"\U0001f600\U0001f600\U0001f600"
    U"\U0001f600\U0001f600\U0001f600\U0001f600\U0001f600"));
  EXPECT_EQ(lines[1], encoded<Char>(U"\U0001f600"));
  lines = plain(word_wrap(
    text{encoded<Char>(U"a\u0085\u00a0\u2003\u2028\u2029b")}, 16));
  ASSERT_EQ(lines.size(), 1u);
  EXPECT_EQ(lines[0], encoded<Char>(U"a \u00a0   b"));
  // A base and its combining mark occupy one column and stay together.
  lines = plain(word_wrap(text{encoded<Char>(U"123456789012345a\u0301")}, 16));
  EXPECT_EQ(lines, (std::vector{encoded<Char>(U"123456789012345a\u0301")}));
  lines = plain(word_wrap(text{encoded<Char>(U"12\u03c0\u030234")}, 4));
  EXPECT_EQ(lines, (std::vector{encoded<Char>(U"12\u03c0\u0302-"),
                                ascii<Char>("34")}));
}

TYPED_TEST(WordWrap, SoftHyphenBreaks) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto marked = text{encoded<Char>(
    U"super\u00adcalifragilistic\u00adexpiali\u00addocious")};
  EXPECT_EQ(plain(word_wrap(marked, 16)),
            (std::vector{ascii<Char>("super-"), ascii<Char>("califragilistic-"),
                         ascii<Char>("expialidocious")}));
  const auto unmarked = ascii<Char>("supercalifragilisticexpialidocious");
  EXPECT_EQ(plain(word_wrap(marked, unmarked.size())), (std::vector{unmarked}));

  const auto check = [](std::u32string_view input, std::size_t width,
                        std::initializer_list<std::string_view> expected) {
    auto wanted = std::vector<std::basic_string<Char>>{};
    for (const auto line : expected)
      wanted.push_back(ascii<Char>(line));
    EXPECT_EQ(plain(word_wrap(text{encoded<Char>(input)}, width)), wanted);
  };
  check(U"ab\u00adcd\u00adefgh", 5, {"abcd-", "efgh"});
  check(U"abcd\u00adxyz", 4, {"abc-", "dxyz"});
  check(U"x ab\u00adcd", 4, {"x", "abcd"});
  check(U"\u00adabc\u00ad\u00ad", 4, {"abc"});
  check(U"\u00ad \u00ad", 4, {});

  const auto red = fg(term_color::red);
  const auto split = text{ascii<Char>("ab"), red}
                   + text{encoded<Char>(U"\u00ad"), underline()}
                   + text{ascii<Char>("cdef")};
  const auto lines = word_wrap(split, 4);
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(rendered(lines[0]), rendered(text{ascii<Char>("ab-"), red}));
  EXPECT_EQ(rendered(lines[1]), ascii<Char>("cdef"));
}

TYPED_TEST(WordWrap, IdeographicBreaks) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto check = [](std::u32string_view input, std::size_t width,
                        std::initializer_list<std::u32string_view> expected) {
    auto wanted = std::vector<std::basic_string<Char>>{};
    for (const auto line : expected)
      wanted.push_back(encoded<Char>(line));
    EXPECT_EQ(plain(word_wrap(text{encoded<Char>(input)}, width)), wanted);
  };
  check(U"\u5317\u4eac\u5927\u5b66", 4,
        {U"\u5317\u4eac", U"\u5927\u5b66"});
  check(U"\u6771\u4eac\u3002", 4, {U"\u6771", U"\u4eac\u3002"});
  check(U"\u3042\u3044\u3046", 4, {U"\u3042\u3044", U"\u3046"});
  check(U"x \u6771\u4eac", 4, {U"x", U"\u6771\u4eac"});
}

TYPED_TEST(WordWrap, NoBreakSpace) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto check = [](std::u32string_view input, std::size_t width,
                        std::initializer_list<std::u32string_view> expected) {
    auto wanted = std::vector<std::basic_string<Char>>{};
    for (const auto line : expected)
      wanted.push_back(encoded<Char>(line));
    EXPECT_EQ(plain(word_wrap(text{encoded<Char>(input)}, width)), wanted);
  };
  check(U"10\u00a0kg", 5, {U"10\u00a0kg"});
  check(U"x 10\u00a0kg", 5, {U"x", U"10\u00a0kg"});
  check(U"1.\u00a0kg", 5, {U"1.\u00a0kg"});
  check(U"x 1.\u00a0kg", 5, {U"x", U"1.\u00a0kg"});
  check(U"10\u00a0kg", 4, {U"10", U"kg"});
  check(U"10\u00a0\u00a0kg", 4, {U"10", U"kg"});
  check(U"one ab\u00a0abcdef", 8, {U"one", U"ab", U"abcdef"});
  check(U"ab\u00a0cd\u00adefghi", 6, {U"ab\u00a0cd-", U"efghi"});
  check(U"a\u00a0\n\u00a0", 4, {U"a"});
  check(U" \u00a0", 4, {});

  const auto red = fg(term_color::red);
  const auto split = text{ascii<Char>("10"), red}
                   + text{encoded<Char>(U"\u00a0"), underline()}
                   + text{ascii<Char>("kg")};
  EXPECT_EQ(plain(word_wrap(split, 5)),
            (std::vector{encoded<Char>(U"10\u00a0kg")}));
  const auto lines = word_wrap(split, 4);
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(rendered(lines[0]), rendered(text{ascii<Char>("10"), red}));
  EXPECT_EQ(rendered(lines[1]), ascii<Char>("kg"));
}

TYPED_TEST(WordWrap, ControlsAndPerSpanAnsi) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  auto value = ascii<Char>("a");
  for (char32_t cp = 0; cp < 0xa0; ++cp) {
    if (cp > 0x1f && cp < 0x7f) continue;
    if ((cp >= 9 && cp <= 13) || cp == 0x85 || cp == 0x1b) continue;
    value += encoded<Char>(std::u32string{cp});
  }
  value += ascii<Char>("b\x1b");
  EXPECT_EQ(plain(word_wrap(text{value}, 16)),
            (std::vector{ascii<Char>("ab")}));
  EXPECT_EQ(plain(word_wrap(text{ascii<Char>("a\x1b[31mb\x1b[0m")}, 16)),
            (std::vector{ascii<Char>("ab")}));
  EXPECT_EQ(plain(word_wrap(text{ascii<Char>("a\x1b[31")}
                         + text{ascii<Char>("mb")}, 16)),
            (std::vector{ascii<Char>("a[31mb")}));
  EXPECT_EQ(plain(word_wrap(text{ascii<Char>("a\x1b]unfinished\x1b[31m")}, 32)),
            (std::vector{ascii<Char>("a]unfinished[31m")}));
  EXPECT_EQ(plain(word_wrap(text{encoded<Char>(U"a\u00e9\u0100b")}, 16)),
            (std::vector{encoded<Char>(U"a\u00e9\u0100b")}));
}

TYPED_TEST(WordWrap, StylesHyphensAndInputPreservation) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  const auto red = fg(term_color::red);
  const auto input = bold(text{ascii<Char>("abc "), red}
    + absolute(underline(text{ascii<Char>("abcdefghijkl")}
                       + text{ascii<Char>("mnopqrstuvwxyz")})));
  const auto saved = input;
  const auto lines = word_wrap(input, 16);
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(input, saved);
  const auto expected0 = bold(text{ascii<Char>("abc "), red}
    + absolute(underline(text{ascii<Char>("abcdefghijk-")})));
  const auto expected1 = absolute(underline(
    text{ascii<Char>("l")} + text{ascii<Char>("mnopqrstuvwxyz")}));
  for (const auto style : {bg(term_color::blue), fg(term_color::green)}) {
    EXPECT_EQ(rendered(underlay(style, lines[0])),
              rendered(underlay(style, expected0)));
    EXPECT_EQ(rendered(overlay(style, lines[0])),
              rendered(overlay(style, expected0)));
    EXPECT_EQ(rendered(underlay(style, lines[1])),
              rendered(expected1));
    EXPECT_EQ(rendered(overlay(style, lines[1])),
              rendered(overlay(style, expected1)));
  }
  // A style change does not create a word boundary.
  const auto joined = text{ascii<Char>("12345678 abc"), red}
                    + text{ascii<Char>("defghij"), underline()};
  EXPECT_EQ(plain(word_wrap(joined, 16)),
            (std::vector{ascii<Char>("12345678"), ascii<Char>("abcdefghij")}));
  const auto trailing = text{ascii<Char>("a  "), red}
                      + text{ascii<Char>(" \n  "), underline()};
  EXPECT_EQ(plain(word_wrap(trailing, 16)), (std::vector{ascii<Char>("a")}));
}

TEST(WordWrapEncoding, MalformedUtf8AndSplitSequences) {
  const auto invalid = std::u8string{
    0x80, 0xc0, 0xaf, 0xed, 0xa0, 0x80, 0xf4, 0x90, 0x80, 0x80};
  EXPECT_EQ(plain(word_wrap(u8styled_text{invalid}, 16)), (std::vector{invalid}));
  const auto first = std::u8string(14, u8'a') + char8_t{0xe7};
  const auto tail = std::u8string{0x95, 0x8c};
  const auto input = u8styled_text{first} + u8styled_text{tail};
  const auto lines = plain(word_wrap(input, 16));
  ASSERT_EQ(lines.size(), 2u);
  EXPECT_EQ(lines[0], first + u8"-");
  EXPECT_EQ(lines[1], tail);
}

TEST(WordWrapEncoding, ByteTextUsesAsciiBreaks) {
  const auto sbcs = styled_text{"ab\xad" "cde"};
  EXPECT_EQ(plain(word_wrap(sbcs, 4)), (std::vector<std::string>{"ab\xad-", "cde"}));
  const auto byte = styled_text{"ab\xa0" "cde"};
  EXPECT_EQ(plain(word_wrap(byte, 4)), (std::vector<std::string>{"ab\xa0-", "cde"}));
  EXPECT_EQ(plain(word_wrap(styled_text{"ab cd"}, 4)),
            (std::vector<std::string>{"ab", "cd"}));
}

TEST(WordWrapEncoding, WideTextUsesCodeUnitsAndAsciiBreaks) {
  const auto high = static_cast<wchar_t>(0xd83d);
  const auto low = static_cast<wchar_t>(0xde00);
  const auto input = wstyled_text{std::wstring{L'a', L'b', high, low, L'c'}};
  EXPECT_EQ(plain(word_wrap(input, 4)),
            (std::vector<std::wstring>{{L'a', L'b', high, L'-'}, {low, L'c'}}));
  EXPECT_EQ(plain(word_wrap(wstyled_text{L"ab\x00ad" L"cde"}, 4)),
            (std::vector<std::wstring>{L"ab\x00ad-", L"cde"}));
  EXPECT_EQ(plain(word_wrap(wstyled_text{L"ab\x00a0" L"cde"}, 4)),
            (std::vector<std::wstring>{L"ab\x00a0-", L"cde"}));
}

TEST(WordWrapStructure, ManyLinesAndNestedGroups) {
  auto input = styled_text{};
  for (int i = 0; i < 1000; ++i)
    input += styled_text{"abcdefghijklmnop\n", bold()};
  const auto lines = word_wrap(input, 16);
  ASSERT_EQ(lines.size(), 1000u);
  for (const auto& line : lines)
    EXPECT_EQ(rendered(line), rendered(bold("abcdefghijklmnop")));
  auto deep = styled_text{"abcdefghijklmnop next"};
  for (int i = 0; i < 300; ++i)
    deep = bold(styled_text{" "} + std::move(deep));
  const auto wrapped = word_wrap(deep, 16);
  ASSERT_EQ(wrapped.size(), 2u);
  EXPECT_EQ(wrapped[0].plain_text(), "abcdefghijklmnop");
  EXPECT_EQ(wrapped[1].plain_text(), "next");
}

TYPED_TEST(WordWrap, WidthAndContentInvariants) {
  using Char = TypeParam;
  using text = basic_styled_text<Char>;
  auto state = std::uint32_t{12345};
  for (std::size_t trial = 0; trial < 200; ++trial) {
    auto input = std::basic_string<Char>{};
    auto content = std::basic_string<Char>{};
    for (int i = 0; i < 500; ++i) {
      state = state * 1664525u + 1013904223u;
      const auto cp = "abcdefghij,;(' \t\n"[(state >> 16) % 18];
      input.push_back(static_cast<Char>(cp));
      if (cp != ' ' && cp != '\t' && cp != '\n' && cp != 0)
        content.push_back(static_cast<Char>(cp));
    }
    const auto width = 16 + trial % 33;
    const auto indent = trial % 2 == 0 ? 0 : trial % (width - 3);
    const auto lines = word_wrap(text{input}, width, indent);
    auto recovered = std::basic_string<Char>{};
    for (const auto& line : lines) {
      const auto value = line.plain_text();
      EXPECT_LE(value.size(), width);
      if (!value.empty()) {
        EXPECT_NE(value.back(), Char{' '});
      }
      for (const auto cp : value) {
        if (cp != Char{' '} && cp != Char{'-'})
          recovered.push_back(cp);
      }
    }
    EXPECT_EQ(recovered, content);
    if (!lines.empty()) {
      EXPECT_FALSE(lines.back().plain_text().empty());
    }
  }
}
} // namespace
