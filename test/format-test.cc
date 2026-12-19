#include <tjg/format.hpp>
#include <tjg/print.hpp>

#include <gtest/gtest.h>
#include <sstream>
#include <type_traits>

struct ordinary_value { int number; };

template<tjg::CharType Char>
struct std::formatter<ordinary_value, Char> : std::formatter<int, Char> {
  template<typename Context>
  auto format(ordinary_value value, Context& ctx) const {
    return std::formatter<int, Char>::format(value.number, ctx);
  }
};

namespace {

TEST(Format, Encodings) {
  const std::string latin1{"Caf\xe9"};
  const std::wstring wide{L"Caf\u00e9"};
  const std::u8string utf8{u8"Caf\u00e9"};
  const std::u16string utf16{u"Caf\u00e9"};
  const std::u32string utf32{U"Caf\u00e9"};

  auto check = [&](const auto& text) {
    EXPECT_EQ(tjg::format("{}", text), latin1);
    EXPECT_EQ(tjg::format(L"{}", text), wide);
    EXPECT_EQ(tjg::format(u8"{}", text), utf8);
    EXPECT_EQ(tjg::format(u"{}", text), utf16);
    EXPECT_EQ(tjg::format(U"{}", text), utf32);
  };
  check(latin1);
  check(wide);
  check(utf8);
  check(utf16);
  check(utf32);

  EXPECT_EQ(tjg::format("{}", U"\u20ac"), "?");
  EXPECT_EQ(tjg::format(u8"{}", U"\U0001f600"), u8"\U0001f600");
  EXPECT_EQ(tjg::format(u"{}", std::string_view{"a\0b", 3}),
            (std::u16string{u"a\0b", 3}));
  EXPECT_EQ(tjg::format(u"{}", std::u8string{char8_t{0xff}}), u"\ufffd");
  EXPECT_EQ(tjg::format(u8"{}", std::u8string{char8_t{0xff}}),
            std::u8string{char8_t{0xff}});
}

TEST(Format, Specifications) {
  EXPECT_EQ(tjg::format("{:*>5.2}", "abcd"), "***ab");
  EXPECT_EQ(tjg::format(u8"{:>{}}", u8"x", 3), u8"  x");
  EXPECT_EQ(tjg::format(u"{0:.{1}}", U"abcd", 2), u"ab");
  EXPECT_EQ(tjg::format(U"{:04x}", 42), U"002a");
  EXPECT_EQ(tjg::format(u8"{:04x}", ordinary_value{42}), u8"002a");
  EXPECT_EQ(tjg::format(u"{:04x}", ordinary_value{42}), u"002a");
  EXPECT_EQ(tjg::format("{:?}", U"\u20ac"), "\"\\u20ac\"");
  EXPECT_EQ(tjg::format(u8"{:?}", u8"x\n"), u8"\"x\\n\"");
  EXPECT_EQ(tjg::format(u8"{:?}", std::u8string{char8_t{0xff}}), u8"\"\\xff\"");
  EXPECT_EQ(tjg::format(u8"{:?}", U'\''), u8"'\\''");
  EXPECT_EQ(tjg::format("{:#06x}", u'A'), "0x0041");
  EXPECT_EQ(tjg::format(u8"{}", static_cast<char>(0xe9)), u8"\u00e9");
  EXPECT_EQ(tjg::format(u8"{}", L'A'), u8"A");
  EXPECT_EQ(tjg::format(u8"{}", u8'A'), u8"A");
  EXPECT_EQ(tjg::format(u8"{}", u'\u20ac'), u8"\u20ac");
  EXPECT_EQ(tjg::format(u8"{}", U'\U0001f600'), u8"\U0001f600");
}

TEST(Print, NarrowDestinations) {
  std::ostringstream out;
  tjg::print(out, "{}", U"\u00e9\u20ac");
  tjg::println(out, u"{}", U"\u20ac");
  tjg::print(out, L"{}", U"\u20ac");
  tjg::print(out, u8"{}", U"\u20ac");
  tjg::print(out, U"{}", U"\u20ac");
  tjg::println(out);
  EXPECT_EQ(out.str(), "\xe9?\xe2\x82\xac\n\xe2\x82\xac\xe2\x82\xac\xe2\x82\xac\n");

  std::ostringstream malformed;
  tjg::print(malformed, u8"{}", std::u8string{char8_t{0xff}});
  EXPECT_EQ(malformed.str(), "\xef\xbf\xbd");

  auto* fp = std::tmpfile();
  ASSERT_NE(fp, nullptr);
  tjg::print(fp, "{}", U"\u00e9\u20ac");
  tjg::println(fp, u"{}", U"\u20ac");
  std::rewind(fp);
  char bytes[16]{};
  const auto count = std::fread(bytes, 1, sizeof(bytes), fp);
  std::fclose(fp);
  EXPECT_EQ((std::string_view{bytes, count}), "\xe9?\xe2\x82\xac\n");
}

TEST(Format, RuntimeArgumentStores) {
  std::string latin1{"\xe9"};
  const std::u16string unicode{u"\u20ac"};
  const auto value = ordinary_value{42};
  int width = 4;
  auto args = tjg::make_format_args(latin1, unicode, value, width);
  auto wargs = tjg::make_format_args<wchar_t>(latin1, unicode, value, width);
  auto u8args = tjg::make_format_args<char8_t>(latin1, unicode, value, width);
  auto u16args = tjg::make_format_args<char16_t>(latin1, unicode, value, width);
  auto u32args = tjg::make_format_args<char32_t>(latin1, unicode, value, width);
  static_assert(!std::is_move_constructible_v<decltype(args)>);

  EXPECT_EQ(tjg::vformat("{}{} {:0{}}", args.get()), "\xe9? 0042");
  EXPECT_EQ(tjg::vformat(L"{}{} {:0{}}", wargs), L"\u00e9\u20ac 0042");
  EXPECT_EQ(tjg::vformat(u8"{}{} {:0{}}", u8args), u8"\u00e9\u20ac 0042");
  EXPECT_EQ(tjg::vformat(u"{}{} {:0{}}", u16args), u"\u00e9\u20ac 0042");
  EXPECT_EQ(tjg::vformat(U"{}{} {:0{}}", u32args), U"\u00e9\u20ac 0042");
  const std::u8string pattern{u8"{1:?}/{0}"};
  EXPECT_EQ(tjg::vformat(pattern, u8args.get()), u8"\"\u20ac\"/\u00e9");
  EXPECT_THROW(tjg::vformat("{", args), std::format_error);
  EXPECT_EQ(tjg::vformat("literal", tjg::make_format_args()), "literal");
}

TEST(Print, RuntimeArgumentStores) {
  const auto text = U"\u00e9\u20ac";
  std::ostringstream out;
  auto args = tjg::make_format_args(text);
  auto wargs = tjg::make_format_args<wchar_t>(text);
  auto u8args = tjg::make_format_args<char8_t>(text);
  auto u16args = tjg::make_format_args<char16_t>(text);
  auto u32args = tjg::make_format_args<char32_t>(text);
  tjg::vprint(out, "{}", args);
  tjg::vprint(out, L"{}", wargs);
  tjg::vprint(out, u8"{}", u8args);
  const std::u16string pattern{u"{}"};
  tjg::vprint(out, pattern, u16args);
  tjg::vprint(out, U"{}", u32args);
  EXPECT_EQ(out.str(), "\xe9?\xc3\xa9\xe2\x82\xac\xc3\xa9\xe2\x82\xac"
                       "\xc3\xa9\xe2\x82\xac\xc3\xa9\xe2\x82\xac");
}

} // namespace
