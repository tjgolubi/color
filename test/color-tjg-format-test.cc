#include <tjg/color.hpp>
#include <tjg/format.hpp>
#include <tjg/print.hpp>
#include "test-support.h"

#include <sstream>

namespace {

using namespace tjg::color;

TEST(ColorTjgFormat, AllEncodings) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto check = [](const auto& text) {
    EXPECT_EQ(tjg::format("{}", bold(text)), "\x1b[1mCaf\xe9\x1b[0m");
    EXPECT_EQ(tjg::format(L"{}", bold(text)), L"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u8"{}", bold(text)), u8"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u"{}", bold(text)), u"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(U"{}", bold(text)), U"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format("{}", styled(text, bold())), "\x1b[1mCaf\xe9\x1b[0m");
    EXPECT_EQ(tjg::format(L"{}", styled(text, bold())), L"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u8"{}", styled(text, bold())), u8"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u"{}", styled(text, bold())), u"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(U"{}", styled(text, bold())), U"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format("{}", wrapped(bold(text))), "\x1b[1mCaf\xe9\x1b[0m");
    EXPECT_EQ(tjg::format(L"{}", wrapped(bold(text))), L"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u8"{}", wrapped(bold(text))), u8"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(u"{}", wrapped(bold(text))), u"\x1b[1mCaf\u00e9\x1b[0m");
    EXPECT_EQ(tjg::format(U"{}", wrapped(bold(text))), U"\x1b[1mCaf\u00e9\x1b[0m");
  };
  check(std::string{"Caf\xe9"});
  check(std::wstring{L"Caf\u00e9"});
  check(std::u8string{u8"Caf\u00e9"});
  check(std::u16string{u"Caf\u00e9"});
  check(std::u32string{U"Caf\u00e9"});
}

TEST(ColorTjgFormat, DebugAndNesting) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  EXPECT_EQ(tjg::format("{:?}", bold(U"\u20ac")),
            tjg::format("{:?}", bold()) + " \"\\u20ac\"");
  EXPECT_EQ(tjg::format(u8"{:?}", styled(U'\u20ac', bold())),
            u8"\x1b[1m'\u20ac'\x1b[0m");
  EXPECT_EQ(tjg::format(u"{:04x}", styled(42, bold())),
            u"\x1b[1m002a\x1b[0m");
  const auto value = bold(u8"one") + underline(u8"two");
  EXPECT_EQ(tjg::format(u"{}", value), tjg::utf_transcode<char16_t>(
    tjg::format(u8"{}", value)));
  EXPECT_EQ(tjg::format(u8"{:<5}", wrapped(u16styled_text{u"one two"})),
            u8"one  \ntwo  ");
  EXPECT_EQ(tjg::format(u8"{:4}", wrapped(u"one two")), u8"one\ntwo");
  EXPECT_EQ(tjg::format(u8"{:4}", wrapped(U"one two")), u8"one\ntwo");
  static_assert(std::same_as<decltype(wrapped("one")), detail::wrapped_arg<char>>);
  static_assert(std::same_as<decltype(wrapped(L"one")), detail::wrapped_arg<wchar_t>>);
  static_assert(std::same_as<decltype(wrapped(u8"one")), detail::wrapped_arg<char8_t>>);
  static_assert(std::same_as<decltype(wrapped(u"one")), detail::wrapped_arg<char16_t>>);
  static_assert(std::same_as<decltype(wrapped(U"one")), detail::wrapped_arg<char32_t>>);
}

TEST(ColorTjgPrint, StyleAndOutputEncoding) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  std::ostringstream out;
  tjg::print(out, bold(), "{}", U"\u00e9\u20ac");
  tjg::println(out, bold(), u"{}", U"\u20ac");
  EXPECT_EQ(out.str(),
            "\x1b[1m\xe9?\x1b[0m\x1b[1m\xe2\x82\xac\n\x1b[0m");
  EXPECT_EQ(tjg::color::format(bold(), U"{}", u8"\u20ac"),
            U"\x1b[1m\u20ac\x1b[0m");
  std::u16string text;
  tjg::color::format_to(std::back_inserter(text), bold(), u"{}", u8"\u20ac");
  EXPECT_EQ(text, u"\x1b[1m\u20ac\x1b[0m");
}

TEST(ColorTjgPrint, DirectPrintAndNarrowWriter) {
  std::ostringstream plain;
  tjg::println(plain, u"{}", bold(u8"\u20ac"));
  EXPECT_EQ(plain.str(), "\xe2\x82\xac\n");

  sgr_writer<char> narrow;
  const auto selection = scoped_style_writer<char>{narrow};
  std::ostringstream out;
  tjg::println(out, u"{}", bold(u8"\u20ac"));
  tjg::println(out, L"{}", wrapped(bold(u8"\u20ac")));
  tjg::println(out, U"{}", styled(u8"\u20ac", bold()));
  EXPECT_EQ(out.str(), "\x1b[1m\xe2\x82\xac\x1b[0m\n"
                       "\x1b[1m\xe2\x82\xac\x1b[0m\n"
                       "\x1b[1m\xe2\x82\xac\x1b[0m\n");
  EXPECT_TRUE(narrow.style().empty());
}

TEST(ColorTjgPrint, HtmlWriterAcrossContexts) {
  html_writer<char> writer{true};
  const auto selection = scoped_style_writer<char>{writer};
  std::ostringstream narrow, wide;
  const auto text = bold(u8"\u00e9 & <");
  tjg::print(narrow, u8"{}", text);
  tjg::print(wide, u"{}", text);
  EXPECT_EQ(wide.str(), narrow.str());
  EXPECT_NE(wide.str().find("&amp;"), std::string::npos);
}

TEST(ColorTjgPrint, RuntimeArgumentStore) {
  const auto text = bold(u8"\u20ac");
  const auto style = underline();
  const auto value = styled(text, style);
  const auto block = wrapped(text);
  auto args = tjg::make_format_args<char16_t>(value, block);
  std::ostringstream plain;
  tjg::vprint(plain, u"{} {}", args);
  EXPECT_EQ(plain.str(), "\xe2\x82\xac \xe2\x82\xac");

  sgr_writer<char> narrow;
  const auto selection = scoped_style_writer<char>{narrow};
  std::ostringstream out;
  tjg::vprint(out, u"{} {}", args);
  EXPECT_EQ(out.str(),
    "\x1b[4m\x1b[1m\xe2\x82\xac\x1b[22m\x1b[0m "
    "\x1b[1m\xe2\x82\xac\x1b[0m");
  EXPECT_TRUE(narrow.style().empty());
}

} // namespace
