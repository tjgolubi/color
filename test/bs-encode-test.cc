#include <tjg/bs_codec.hpp>

#include "gtest/gtest.h"

#include <stdexcept>
#include <iterator>
#include <string>
#include <string_view>

namespace {

using namespace tjg;
using namespace std::string_view_literals;

using ascii_utf8 = bs_encode_policy<DefaultBsPolicy<char8_t>, bs_escape_ascii>;
using numeric_utf8 = bs_encode_policy<bs_policy<bs_kind::numeric,
                                               bs_encoding::native>,
                                     bs_escape_ascii>;
using unicode_latin1 = bs_encode_policy<bs_policy<bs_kind::unicode,
                                                 bs_encoding::native>>;
using strict_latin1 = bs_encode_policy<bs_policy<bs_kind::none,
                            bs_encoding::native, bs_error::strict>>;

static_assert(BsEncodePolicy<DefaultBsEncodePolicy<char>>);
static_assert(BsPolicy<DefaultBsEncodePolicy<char32_t>>);
static_assert(bs_encode("\n\x1b\"\\") == R"(\n\e\"\\)");
static_assert(bs_encode("\x01" "a") == R"(\x{1}a)");
static_assert(bs_encode<char8_t, ascii_utf8>(u8"\u00e9\U0001f600") ==
              u8R"(\u{e9}\u{1f600})");
static_assert(bs_encode<char8_t, numeric_utf8>(u8"\u00e9") ==
              u8R"(\x{c3}\x{a9})");
static_assert(bs_encode<char, unicode_latin1>(u8"\U0001f600") ==
              R"(\u{1f600})");
static_assert(bs_decode<char, unicode_latin1>(R"(\u{e9})") == "\xe9");
static_assert(bs_decode(bs_encode(u"\U0001f600\n\u00e9\\")) ==
              u"\U0001f600\n\u00e9\\");

constexpr auto check_constexpr_allocations() -> bool {
  const auto narrow = std::string(100, '\x1b');
  const auto wide = std::wstring(100, L'\x1b');
  return bs_decode(bs_encode(narrow)) == narrow
      && bs_decode(bs_encode(wide)) == wide;
}

static_assert(check_constexpr_allocations());
static_assert(noexcept(bs_encode_to<char>(static_cast<char*>(nullptr), ""sv)));
static_assert(!noexcept(bs_encode_to<char>(
                   std::back_inserter(std::declval<std::string&>()), ""sv)));
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
static_assert(!noexcept(bs_encode_to<char, strict_latin1>(
                                       static_cast<char*>(nullptr), ""sv)));
#else
static_assert(noexcept(bs_encode_to<char, strict_latin1>(
                                       static_cast<char*>(nullptr), ""sv)));
#endif

constexpr auto check_resume() -> bool {
  char output[16]{};
  const auto input = u8"A\U0001f600\nB"sv;
  auto [out, pos] = bs_encode_to<char>(output, input);
  if (pos != 1 || out != output + 1 || output[0] != 'A') return false;
  *out++ = '?';
  const auto [end, done] = bs_encode_to<char>(out, input, pos + 4);
  return done == input.npos && std::string_view{output, end} == R"(A?\nB)";
}

static_assert(check_resume());

} // namespace

TEST(bs_encode_test, default_escapes) {
  EXPECT_EQ(bs_encode("\a\b\x1b\f\n\r\t\v\"\\"), R"(\a\b\e\f\n\r\t\v\"\\)");
  EXPECT_EQ(bs_encode("'`?"), "'`?");
  EXPECT_EQ(bs_encode("\x01\x7f\x80\x9f"), R"(\x{1}\x{7f}\x{80}\x{9f})");
  EXPECT_EQ(bs_encode("\xa0\xff"), "\xa0\xff");
  EXPECT_EQ(bs_encode(std::string_view{"\0f", 2}), R"(\x{0}f)");
  EXPECT_EQ(bs_encode(L"\n\""), LR"(\n\")");
  EXPECT_EQ(bs_encode(u8"\n\""), u8R"(\n\")");
  EXPECT_EQ(bs_encode(u"\n\""), uR"(\n\")");
  EXPECT_EQ(bs_encode(U"\n\""), UR"(\n\")");
}

TEST(bs_encode_test, predicates) {
  using controls = bs_encode_policy<DefaultBsPolicy<char>, bs_escape_controls>;
  using single = bs_encode_policy<DefaultBsPolicy<char>,
                                 bs_escape_single_quoted>;
  using custom = bs_encode_policy<DefaultBsPolicy<char>,
                                  [](char32_t cp) noexcept {
    return cp == U'?' || cp == U'`';
  }>;
  EXPECT_EQ((bs_encode<char, controls>("\\_\n\"")), "\\_\\n\"");
  EXPECT_EQ((bs_encode<char, single>("'\"\\")), R"(\'"\\)");
  EXPECT_EQ((bs_encode<char, custom>("`?\\n")), R"(\`\?\n)");
  EXPECT_EQ((bs_encode<char8_t, ascii_utf8>(u8"A\u00e9\U0001f600")),
            u8R"(A\u{e9}\u{1f600})");
}

TEST(bs_encode_test, escape_kind_fallbacks) {
  using numeric = bs_encode_policy<bs_policy<bs_kind::numeric,
                                             bs_encoding::native>>;
  using unicode = bs_encode_policy<bs_policy<bs_kind::unicode,
                                             bs_encoding::native>>;
  using controls = bs_encode_policy<bs_policy<bs_kind::control,
                                              bs_encoding::native>>;
  EXPECT_EQ((bs_encode<char, numeric>("\n\\\"")), R"(\x{a}\x{5c}\x{22})");
  EXPECT_EQ((bs_encode<char, unicode>("\n\\\"")), R"(\u{a}\u{5c}\u{22})");
  EXPECT_EQ((bs_encode<char, controls>("\n\\\"")), "\\n\\\"");
  EXPECT_EQ((bs_encode<char8_t, numeric_utf8>(u8"\U0001f600")),
            u8R"(\x{f0}\x{9f}\x{98}\x{80})");

  char output[8]{};
  const auto [out, pos] = bs_encode_to<char, controls>(output, "A\\B"sv);
  EXPECT_EQ(out, output + 1);
  EXPECT_EQ(pos, 1u);
  EXPECT_EQ(output[0], 'A');
}

TEST(bs_encode_test, round_trips) {
  auto bytes = std::string{};
  for (unsigned i = 0; i < 256; ++i) bytes.push_back(static_cast<char>(i));
  EXPECT_EQ(bs_decode(bs_encode(bytes)), bytes);
  EXPECT_EQ(bs_decode(bs_encode(L"\u00e9\U0001f600\n\\")),
            L"\u00e9\U0001f600\n\\");
  EXPECT_EQ(bs_decode(bs_encode(u8"\u00e9\U0001f600\n\\")),
            u8"\u00e9\U0001f600\n\\");
  EXPECT_EQ(bs_decode(bs_encode(u"\u00e9\U0001f600\n\\")),
            u"\u00e9\U0001f600\n\\");
  EXPECT_EQ(bs_decode(bs_encode(U"\u00e9\U0001f600\n\\")),
            U"\u00e9\U0001f600\n\\");
  EXPECT_EQ(bs_decode(bs_encode<char8_t, numeric_utf8>(u8"\U0001f600")),
            u8"\U0001f600");
}

TEST(bs_encode_test, encodings_and_errors) {
  EXPECT_EQ(bs_encode<char32_t>("\xe9\n"), U"\u00e9\\n");
  EXPECT_EQ(bs_encode<char>(u8"\u00e9\U0001f600"), "\xe9?");
  EXPECT_EQ((bs_encode<char, unicode_latin1>(u8"\U0001f600")), R"(\u{1f600})");
  using utf8_output = bs_encode_policy<bs_policy<bs_kind::backslash,
                                                 bs_encoding::utf8>>;
  EXPECT_EQ((bs_encode<char, utf8_output>(u"\U0001f600")), "\xf0\x9f\x98\x80");

  const auto input = u8"A\U0001f600\nB"sv;
  auto output = std::string{};
  auto [out, pos] = bs_encode_to<char>(std::back_inserter(output), input);
  EXPECT_EQ(output, "A");
  ASSERT_EQ(pos, 1u);
  *out++ = '?';
  const auto [end, done] = bs_encode_to<char>(out, input, pos + 4);
  (void)end;
  EXPECT_EQ(done, input.npos);
  EXPECT_EQ(output, R"(A?\nB)");
}

TEST(bs_encode_test, strict_mode) {
  auto output = std::string{};
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  EXPECT_THROW((bs_encode_to<char, strict_latin1>(std::back_inserter(output),
                                                 "A\n"sv)),
               std::invalid_argument);
  EXPECT_EQ(output, "A");
  output.clear();
  EXPECT_THROW((bs_encode_to<char, strict_latin1>(std::back_inserter(output),
                                                 u8"A\u0100"sv)),
               std::out_of_range);
  EXPECT_EQ(output, "A");
#else
  const auto [out, pos] = bs_encode_to<char, strict_latin1>(
                                      std::back_inserter(output), "A\n"sv);
  EXPECT_EQ(pos, 1u);
  EXPECT_EQ(output, "A");
  output.clear();
  const auto [end, next] = bs_encode_to<char, strict_latin1>(out,
                                                            u8"A\u0100"sv);
  (void)end;
  EXPECT_EQ(next, 1u);
  EXPECT_EQ(output, "A");
#endif
  EXPECT_EQ((bs_encode<char, strict_latin1>("\n")), "\n");
}

TEST(bs_encode_test, malformed_input) {
  const auto input = std::u8string{u8'A', char8_t{0xff}, u8'B'};
  EXPECT_EQ(bs_encode(input), u8R"(A\x{ff}B)");
  EXPECT_EQ(bs_decode(bs_encode(input)), input);
  EXPECT_EQ(bs_encode<char>(input), "A?B");
  EXPECT_EQ(bs_encode<char16_t>(input), u"A\ufffdB");

  char16_t output[8]{};
  const auto [out, pos] = bs_encode_to<char16_t>(output,
                                               std::u8string_view{input});
  EXPECT_EQ(out, output + 1);
  EXPECT_EQ(pos, 1u);
  EXPECT_EQ(output[0], u'A');
}
