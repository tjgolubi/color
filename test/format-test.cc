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

} // namespace
