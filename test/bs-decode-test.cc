#include <tjg/bs_codec.hpp>

#include "gtest/gtest.h"

#include <stdexcept>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <cstddef>

namespace {

using namespace tjg;
using namespace std::string_view_literals;

template<typename Char>
auto ascii(const char* text) -> std::basic_string<Char> {
  auto result = std::basic_string<Char>{};
  while (*text) result.push_back(static_cast<Char>(*text++));
  return result;
}

using strict_char = bs_policy<DefaultBsPolicy<char>::kinds,
                               bs_encoding::latin1, bs_error::strict>;
using utf8_char = bs_policy<DefaultBsPolicy<char>::kinds | bs_kind::unicode,
                             bs_encoding::utf8>;
using utf8_wide = bs_policy<DefaultBsPolicy<wchar_t>::kinds | bs_kind::unicode,
                             bs_encoding::utf8>;
using unicode_latin1 = bs_policy<DefaultBsPolicy<char>::kinds
                                | bs_kind::unicode, bs_encoding::latin1>;

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
struct throwing_output {
  using difference_type = std::ptrdiff_t;

  auto operator*() noexcept -> throwing_output& { return *this; }
  auto operator++() noexcept -> throwing_output& { return *this; }
  auto operator++(int) noexcept -> throwing_output { return *this; }
  void operator=(char) const { throw std::runtime_error{"output failure"}; }
};

static_assert(std::output_iterator<throwing_output, char>);
static_assert(!noexcept(bs_decode_to<char>(throwing_output{}, ""sv)));
#endif

constexpr auto check_constexpr_resume() -> bool {
  char output[16]{};
  const auto input = u8"\u00e9\\_\\n"sv;
  auto [out, pos] = bs_decode_to<char>(output, input);
  if (pos != 2 || out != output + 1 || output[0] != '\xe9') return false;
  *out++ = '_';
  const auto [end, done] = bs_decode_to<char>(out, input, pos + 2);
  return done == input.npos && std::string_view{output, end} == "\xe9_\n";
}

static_assert(check_constexpr_resume());
static_assert(BsPolicy<DefaultBsPolicy<char>>);
static_assert(DefaultBsPolicy<char>::on_error == bs_error::stop);
static_assert(DefaultBsPolicy<char>::encoding == bs_encoding::latin1);
static_assert(DefaultBsPolicy<wchar_t>::encoding ==
              (sizeof(wchar_t) == 2 ? bs_encoding::utf16 : bs_encoding::utf32));
static_assert((DefaultBsPolicy<char>::kinds & bs_kind::unicode) ==
              bs_kind::none);
static_assert((DefaultBsPolicy<wchar_t>::kinds & bs_kind::unicode) ==
              bs_kind::none);
static_assert((DefaultBsPolicy<char8_t>::kinds & bs_kind::unicode) !=
              bs_kind::none);
static_assert((DefaultBsPolicy<char16_t>::kinds & bs_kind::unicode) !=
              bs_kind::none);
static_assert((DefaultBsPolicy<char32_t>::kinds & bs_kind::unicode) !=
              bs_kind::none);

static_assert(noexcept(bs_decode_to<char>(static_cast<char*>(nullptr), ""sv)));
static_assert(noexcept(bs_decode_to<char16_t>(static_cast<char16_t*>(nullptr),
                                              u8""sv)));
static_assert(!noexcept(bs_decode_to<char>(
                 std::back_inserter(std::declval<std::string&>()), ""sv)));
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
static_assert(!noexcept(bs_decode_to<char, strict_char>(
                                      static_cast<char*>(nullptr), ""sv)));
#else
static_assert(noexcept(bs_decode_to<char, strict_char>(
                                      static_cast<char*>(nullptr), ""sv)));
#endif

static_assert(bs_decode(R"(\x41\o{102}\103\?)") == "ABC?");
static_assert(bs_decode<char>(u8"\u00e9\U0001f600e\u0301") == "\xe9?e?");
static_assert(bs_decode<char16_t>(u8"\u00e9\U0001f600\\n\u0301") ==
              u"\u00e9\U0001f600\n\u0301");
static_assert(bs_decode<char32_t>(u"\U0001f600\\t\u00e9") ==
              U"\U0001f600\t\u00e9");
static_assert(bs_decode<char8_t>(U"\u00e9\\n\U0001f600") ==
              u8"\u00e9\n\U0001f600");
static_assert(bs_decode<wchar_t>(u8"\U0001f600") == L"\U0001f600");
static_assert(bs_decode<char32_t>("\x80\xff") == U"\u0080\u00ff");
static_assert(bs_decode<char, utf8_char>("\xe9") == "\xc3\xa9");

template<typename Char>
void check_simple_escapes() {
  const auto input = ascii<Char>(R"(\a\b\e\f\n\r\t\v\'\"\`\?\\)");
  const auto expected = ascii<Char>("\a\b\x1b\f\n\r\t\v'\"`?\\");
  EXPECT_EQ(bs_decode(input), expected);
  auto output = std::basic_string<Char>{};
  const auto view = std::basic_string_view<Char>{input};
  const auto [out, pos] = bs_decode_to<Char>(std::back_inserter(output), view);
  (void)out;
  EXPECT_EQ(output, expected);
  EXPECT_EQ(pos, std::basic_string_view<Char>::npos);
}

template<typename Char>
void check_conversions(std::basic_string_view<Char> input) {
  EXPECT_EQ(bs_decode<char>(input), "\xe9\n");
  EXPECT_EQ(bs_decode<wchar_t>(input), L"\u00e9\n");
  EXPECT_EQ(bs_decode<char8_t>(input), u8"\u00e9\n");
  EXPECT_EQ(bs_decode<char16_t>(input), u"\u00e9\n");
  EXPECT_EQ(bs_decode<char32_t>(input), U"\u00e9\n");
}

} // namespace

TEST(bs_decode_test, simple_escapes) {
  check_simple_escapes<char>();
  check_simple_escapes<wchar_t>();
  check_simple_escapes<char8_t>();
  check_simple_escapes<char16_t>();
  check_simple_escapes<char32_t>();
  EXPECT_EQ(bs_decode(R"(\\n\x5c\x6e)"), R"(\n\n)");
  EXPECT_EQ(bs_decode(R"("quoted")"), "\"quoted\"");
}

TEST(bs_decode_test, numeric_escapes) {
  EXPECT_EQ(bs_decode(R"(\1Z\12Z\1234)"), "\1Z\12ZS4");
  EXPECT_EQ(bs_decode(R"(\x1G\x00000041\x{42}C\o{103})"), "\1GABCC");
  EXPECT_EQ(bs_decode(R"(\377\xFF\o{377})"), std::string(3, '\xff'));
  EXPECT_EQ(bs_decode(R"(\0\00\000\x0\x{0}\o{0})"), std::string(6, '\0'));
  EXPECT_EQ(bs_decode(LR"(\x1234\o{1234})"), L"\x1234\x029c");
  EXPECT_EQ(bs_decode(uR"(\x{100}\o{1000})"), u"\x0100\x0200");

  // Numeric escapes denote code units, even surrogate values.
  EXPECT_EQ(bs_decode(uR"(\x{d800})"), std::u16string(1, char16_t{0xd800}));
  EXPECT_EQ(bs_decode(UR"(\x{ffffffff})"),
            std::u32string(1, char32_t{0xffffffffu}));
}

TEST(bs_decode_test, unicode_escapes) {
  EXPECT_EQ(bs_decode(u8R"(\u0000\u0041f\U00000042a\u{1f600})"),
            std::u8string(u8"\0AfBa\U0001f600", 9));
  EXPECT_EQ(bs_decode(uR"(\u007f\u0080\u07ff\u0800\u{ffff}\U00010000)"),
            u"\u007f\u0080\u07ff\u0800\uffff\U00010000");
  EXPECT_EQ(bs_decode(UR"(\u{0}\u{10ffff})"),
            (std::u32string{char32_t{0}, char32_t{0x10ffff}}));
  EXPECT_EQ(bs_decode(R"(\u0041\U00000042\u{43})"),
            R"(\u0041\U00000042\u{43})");
  EXPECT_EQ(bs_decode(LR"(\u0041)"), LR"(\u0041)");
  EXPECT_EQ((bs_decode<char, utf8_char>(R"(\u00e9\u{1f600})")),
            "\xc3\xa9\xf0\x9f\x98\x80");
  EXPECT_EQ((bs_decode<wchar_t, utf8_wide>(LR"(\u00e9\u{1f600})")),
            L"\x00c3\x00a9\x00f0\x009f\x0098\x0080");
  EXPECT_EQ((bs_decode<char, unicode_latin1>(R"(\u00ff\u{100})")), "\xff?");
  EXPECT_EQ(bs_decode(u8"\\n\u0301"), u8"\n\u0301");
  EXPECT_EQ(bs_decode(u8"\\x41\u0301"), u8"A\u0301");
}

TEST(bs_decode_test, escape_kind_policy) {
  using controls = bs_policy<bs_kind::control, bs_encoding::latin1>;
  using punctuation = bs_policy<bs_kind::punctuation, bs_encoding::latin1>;
  using backslashes = bs_policy<bs_kind::backslash, bs_encoding::latin1>;
  using numeric = bs_policy<bs_kind::numeric, bs_encoding::latin1>;
  using unicode = bs_policy<bs_kind::unicode, bs_encoding::utf8>;
  using literal = bs_policy<bs_kind::none, bs_encoding::latin1>;

  EXPECT_EQ((bs_decode<char, controls>(R"(\n\x41\')")), "\n\\x41\\'");
  EXPECT_EQ((bs_decode<char, punctuation>(R"(\'\"\`\?\n)")), "'\"`?\\n");
  EXPECT_EQ((bs_decode<char, backslashes>(R"(\\n\x41)")), R"(\n\x41)");
  EXPECT_EQ((bs_decode<char, numeric>(R"(\101\x42\o{103}\n)")), "ABC\\n");
  EXPECT_EQ((bs_decode<char, unicode>(R"(\u00e9\n)")), "\xc3\xa9\\n");
  EXPECT_EQ((bs_decode<char, literal>(R"(\n\'\\\x41\u0042)")),
            R"(\n\'\\\x41\u0042)");

  char output[4]{};
  const auto [out, pos] = bs_decode_to<char, numeric>(output, R"(A\n)"sv);
  EXPECT_EQ(out, output + 1);
  EXPECT_EQ(pos, 1u);
  EXPECT_EQ(output[0], 'A');
}

TEST(bs_decode_test, malformed_and_out_of_range_escapes) {
  for (const auto input : {"\\"sv, R"(\q)"sv, R"(\_)"sv, R"(\<)"sv,
                          R"(\8)"sv, R"(\x)"sv, R"(\xG)"sv, R"(\x{})"sv,
                          R"(\x{1)"sv, R"(\x{1G})"sv, R"(\o{})"sv,
                          R"(\o{8})"sv, R"(\o77)"sv, R"(\400)"sv,
                          R"(\x100)"sv, R"(\x{100})"sv,
                          R"(\x{ffffffffffffffffffffffff})"sv}) {
    SCOPED_TRACE(input);
    EXPECT_EQ(bs_decode(input), input);
    char output[2] = {'!', '!'};
    const auto [out, pos] = bs_decode_to<char>(output, input);
    EXPECT_EQ(out, output + 0);
    EXPECT_EQ(pos, 0u);
    EXPECT_EQ(output[0], '!');
  }
  for (const auto input : {u8R"(\u123)"sv, u8R"(\u12g4)"sv,
                          u8R"(\U0001234)"sv, u8R"(\u{})"sv,
                          u8R"(\u{123)"sv, u8R"(\u{aG})"sv,
                          u8R"(\ud800)"sv, u8R"(\u{dfff})"sv,
                          u8R"(\U00110000)"sv, u8R"(\u{110000})"sv}) {
    EXPECT_EQ(bs_decode(input), input);
    char8_t output[2] = {u8'!', u8'!'};
    const auto [out, pos] = bs_decode_to<char8_t>(output, input);
    EXPECT_EQ(out, output + 0);
    EXPECT_EQ(pos, 0u);
    EXPECT_EQ(output[0], u8'!');
  }
  EXPECT_EQ(bs_decode(R"(before\_text\_ after\n)"), "before\\_text\\_ after\n");
}

TEST(bs_decode_test, stop_and_resume) {
  const auto input = u8"\u00e9\\_\\n\\qend"sv;
  auto output = std::string{"prefix:"};
  auto [out, pos] = bs_decode_to<char>(std::back_inserter(output), input);
  EXPECT_EQ(output, "prefix:\xe9");
  ASSERT_EQ(pos, 2u);
  *out++ = '_';
  auto [next, second] = bs_decode_to<char>(out, input, pos + 2);
  EXPECT_EQ(output, "prefix:\xe9_\n");
  ASSERT_EQ(second, 6u);
  *next++ = 'q';
  auto [last, done] = bs_decode_to<char>(next, input, second + 2);
  EXPECT_EQ(done, input.npos);
  *last = '!';
  EXPECT_EQ(output, "prefix:\xe9_\nqend!");

  char buffer[4]{};
  const auto [end, empty] = bs_decode_to<char>(buffer, ""sv);
  EXPECT_EQ(end, buffer + 0);
  EXPECT_EQ(empty, std::string_view::npos);
  const auto [at_end, finished] = bs_decode_to<char>(buffer, input,
                                                     input.size());
  EXPECT_EQ(at_end, buffer + 0);
  EXPECT_EQ(finished, input.npos);
}

TEST(bs_decode_test, strict_error_policy) {
  auto output = std::string{};
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  EXPECT_THROW((bs_decode_to<char, strict_char>(std::back_inserter(output),
                                                R"(ok\q)"sv)),
               std::invalid_argument);
  EXPECT_EQ(output, "ok");
  output.clear();
  EXPECT_THROW((bs_decode_to<char, strict_char>(std::back_inserter(output),
                                                R"(ok\x100)"sv)),
               std::out_of_range);
  EXPECT_EQ(output, "ok");
  output.clear();
  EXPECT_THROW((bs_decode_to<char, strict_char>(std::back_inserter(output),
                                                u8"e\u0301"sv)),
               std::out_of_range);
  EXPECT_EQ(output, "e");
#else
  const auto [out, pos] = bs_decode_to<char, strict_char>(
                                   std::back_inserter(output), R"(ok\q)"sv);
  EXPECT_EQ(pos, 2u);
  EXPECT_EQ(output, "ok");
  output.clear();
  const auto [next, overflow] = bs_decode_to<char, strict_char>(out,
                                                               R"(ok\x100)"sv);
  EXPECT_EQ(overflow, 2u);
  EXPECT_EQ(output, "ok");
  output.clear();
  const auto [last, unrepresentable] = bs_decode_to<char, strict_char>(next,
                                                             u8"e\u0301"sv);
  (void)last;
  EXPECT_EQ(unrepresentable, 1u);
  EXPECT_EQ(output, "e");
#endif
  output.clear();
  const auto [end, done] = bs_decode_to<char, strict_char>(
                                  std::back_inserter(output), R"(ok\n)"sv);
  (void)end;
  EXPECT_EQ(done, std::string_view::npos);
  EXPECT_EQ(output, "ok\n");
  EXPECT_EQ((bs_decode<char, strict_char>(R"(\q)")), R"(\q)");
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
TEST(bs_decode_test, output_iterator_exceptions_propagate) {
  EXPECT_THROW(bs_decode_to<char>(throwing_output{}, "text"sv),
               std::runtime_error);
  EXPECT_THROW(bs_decode_to<char>(throwing_output{}, R"(\n)"sv),
               std::runtime_error);
}
#endif

TEST(bs_decode_test, character_type_conversions) {
  check_conversions("\xe9\\n"sv);
  check_conversions(L"\u00e9\\n"sv);
  check_conversions(u8"\u00e9\\n"sv);
  check_conversions(u"\u00e9\\n"sv);
  check_conversions(U"\u00e9\\n"sv);

  EXPECT_EQ(bs_decode<char32_t>(L"\U0001f600"), U"\U0001f600");
  EXPECT_EQ(bs_decode<wchar_t>(u"\U0001f600"), L"\U0001f600");
  EXPECT_EQ(bs_decode<char>(u8"e\u0301\U0001f600"), "e??");
  EXPECT_EQ((bs_decode<char, utf8_char>(u"\U0001f600")), "\xf0\x9f\x98\x80");

  auto latin1 = std::string{};
  for (unsigned i = 0; i < 256; ++i) latin1.push_back(static_cast<char>(i));
  const auto unicode = bs_decode<char32_t>(latin1);
  ASSERT_EQ(unicode.size(), latin1.size());
  for (unsigned i = 0; i < 256; ++i) EXPECT_EQ(unicode[i], char32_t{i});
  EXPECT_EQ(bs_decode<char>(unicode), latin1);
}

TEST(bs_decode_test, unrepresentable_code_points) {
  const auto input = u8"Ae\u0301Z"sv;
  char output[8]{};
  const auto [out, pos] = bs_decode_to<char>(output, input);
  ASSERT_EQ(pos, 2u);
  EXPECT_EQ(std::string_view(output, out), "Ae");
  const auto [end, done] = bs_decode_to<char>(out, input, pos + 2);
  EXPECT_EQ(done, input.npos);
  EXPECT_EQ(std::string_view(output, end), "AeZ");

  const auto [escaped, escape_pos] = bs_decode_to<char, unicode_latin1>(
                                              output, R"(\u0100)"sv);
  EXPECT_EQ(escaped, output + 0);
  EXPECT_EQ(escape_pos, 0u);
  EXPECT_EQ((bs_decode<char, unicode_latin1>(R"(\u0100)")), "?");
}

TEST(bs_decode_test, malformed_unicode_input) {
  const auto malformed = std::u8string{u8'A', char8_t{0xff}, u8'B'};
  EXPECT_EQ(bs_decode(malformed), malformed);
  EXPECT_EQ(bs_decode<char>(malformed), "A?B");
  EXPECT_EQ(bs_decode<char16_t>(malformed), u"A\ufffdB");
  EXPECT_EQ(bs_decode<char32_t>(std::u16string{char16_t{0xd800}}), U"\ufffd");

  char32_t output[3]{};
  const auto [out, pos] = bs_decode_to<char32_t>(output,
                                               std::u8string_view{malformed});
  EXPECT_EQ(out, output + 1);
  EXPECT_EQ(pos, 1u);
  EXPECT_EQ(output[0], U'A');
}

TEST(bs_decode_test, embedded_null_and_ownership) {
  auto input = std::string{"a\0b\\0c", 6};
  const auto decoded = bs_decode(input);
  input.assign(100, 'x');
  EXPECT_EQ(decoded, (std::string{"a\0b\0c", 5}));
  EXPECT_EQ(bs_decode<char16_t>(std::string_view{"a\0b", 3}),
            (std::u16string{u"a\0b", 3}));
  static_assert(std::same_as<decltype(bs_decode(u8"")), std::u8string>);
  static_assert(std::same_as<decltype(bs_decode<char32_t>("")),
                             std::u32string>);
}
