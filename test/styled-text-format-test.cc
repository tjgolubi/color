#include "tjg/color.hpp"
#include "standard-format-test.h"
#include "test-support.h"

#include <sstream>
#include <format>
#include <iomanip>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <cstdio>

TEST(styled_text_format_test, utf_transcode_between_code_unit_types) {
  using tjg::utf_transcode;
  constexpr auto utf8 = std::u8string_view{u8"A\0\u00e9\u20ac\U0001f600", 11};
  constexpr auto utf16 = std::u16string_view{u"A\0\u00e9\u20ac\U0001f600", 6};
  constexpr auto utf32 = std::u32string_view{U"A\0\u00e9\u20ac\U0001f600", 5};
  constexpr auto wide = std::wstring_view{
    L"A\0\u00e9\u20ac\U0001f600", sizeof(wchar_t) == 2 ? 6u : 5u};
  EXPECT_EQ(utf_transcode<char16_t>(utf8), utf16);
  EXPECT_EQ(utf_transcode<char32_t>(utf16), utf32);
  EXPECT_EQ(utf_transcode<char8_t>(utf32), utf8);
  EXPECT_EQ(utf_transcode<wchar_t>(utf32), wide);
  EXPECT_EQ(utf_transcode<char16_t>(std::wstring{wide}), utf16);
  EXPECT_EQ(utf_transcode<char32_t>(wide), utf32);
  EXPECT_EQ(utf_transcode<char32_t>(u"\U0001f600"), U"\U0001f600");
  const auto bytes = utf_transcode<char>(utf8);
  EXPECT_EQ(bytes, (std::string_view{"A\0\xe9??", 5}));
  EXPECT_EQ(utf_transcode<char32_t>(bytes),
            (std::u32string_view{U"A\0\u00e9??", 5}));
  EXPECT_EQ(utf_transcode<char>(utf32), bytes);
  EXPECT_EQ(utf_transcode<char>(utf16), bytes);
  EXPECT_EQ(utf_transcode<char>(wide), bytes);
  EXPECT_EQ(utf_transcode<char8_t>(bytes),
            (std::u8string_view{u8"A\0\u00e9??", 6}));
  EXPECT_EQ(utf_transcode<char8_t>("\xff"), u8"\u00ff");
  EXPECT_EQ(utf_transcode<char32_t>("\xff"), U"\u00ff");
  EXPECT_EQ(utf_transcode<char8_t>("\xc3\xa9"), u8"\u00c3\u00a9");
  EXPECT_EQ(utf_transcode<char8_t>(u"\xd800" u"x"), u8"\ufffdx");
  EXPECT_EQ(utf_transcode<char>(u"\xd800" u"x"), "?x");
  const auto malformed = std::u8string{char8_t{0xff}};
  EXPECT_EQ(utf_transcode<char>(malformed), "?");
  EXPECT_EQ(utf_transcode<char32_t>(malformed), U"\ufffd");
  EXPECT_EQ(utf_transcode<char8_t>(malformed), malformed);
} // utf_transcode_between_code_unit_types

TEST(styled_text_format_test, utf_transcode_all_latin1_code_units) {
  using tjg::utf_transcode;
  auto bytes = std::string{};
  auto scalars = std::u32string{};
  for (int cp = 0; cp <= 0xff; ++cp) {
    bytes.push_back(static_cast<char>(cp));
    scalars.push_back(static_cast<char32_t>(cp));
  }
  EXPECT_EQ(utf_transcode<char>(bytes), bytes);
  EXPECT_EQ(utf_transcode<char32_t>(bytes), scalars);
  EXPECT_EQ(utf_transcode<char>(scalars), bytes);
  const auto utf8 = utf_transcode<char8_t>(bytes);
  const auto utf16 = utf_transcode<char16_t>(bytes);
  const auto wide = utf_transcode<wchar_t>(bytes);
  EXPECT_EQ(utf8, utf_transcode<char8_t>(scalars));
  EXPECT_EQ(utf16, utf_transcode<char16_t>(scalars));
  EXPECT_EQ(wide, utf_transcode<wchar_t>(scalars));
  EXPECT_EQ(utf_transcode<char>(utf8), bytes);
  EXPECT_EQ(utf_transcode<char>(utf16), bytes);
  EXPECT_EQ(utf_transcode<char>(wide), bytes);
}

TEST(styled_text_format_test, display_width_of_strings_and_styled_text) {
  using namespace tjg::color;
  static_assert(tjg::display_width(std::string_view{"A\0B", 3}) == 3);
  static_assert(tjg::display_width(std::wstring_view{L"\u754c"}) == 1);
  const auto bytes = std::string{"\xe6\x9d\xb1\xe4\xba\xac"};
  EXPECT_EQ(tjg::display_width(bytes), 6u);
  EXPECT_EQ(tjg::display_width(std::u8string{u8"\u6771\u4eac"}), 4u);
  EXPECT_EQ(tjg::display_width(std::u16string_view{u"\u6771\u4eac"}), 4u);
  EXPECT_EQ(tjg::display_width(U"\u6771\u4eac"), 4u);

  EXPECT_EQ(display_width(styled_text{}), 0u);
  EXPECT_EQ(display_width(styled_text{bytes}), 6u);
  EXPECT_EQ(display_width(wstyled_text{L"\u6771\u4eac"}), 2u);
  EXPECT_EQ(display_width(u16styled_text{u"\u6771\u4eac"}), 4u);
  EXPECT_EQ(display_width(u32styled_text{U"\u6771\u4eac"}), 4u);

  const auto utf8 = u8styled_text{u8"\u6771", bold()}
                  + u8styled_text{u8"\u4eac", faint()};
  EXPECT_EQ(display_width(utf8), 4u);
  EXPECT_EQ(std::format("{:>{}}", utf8, display_width(utf8) + 1),
            " " + std::format("{}", utf8));
} // display_width_of_strings_and_styled_text

TEST(styled_text_format_test, utf16_and_utf32_use_input_width_and_wide_output) {
  using namespace tjg::color;
  const auto utf16 = tagged(u"\\U0001F600x");
  const auto utf32 = tagged(U"\\U0001F600x");
  EXPECT_EQ(utf16.plain_text(), u"\U0001F600x");
  EXPECT_EQ(utf32.plain_text(), U"\U0001F600x");
  EXPECT_EQ(std::format(L"{:>4.2}", utf16), L"  \U0001F600");
  EXPECT_EQ(std::format(L"{:>4.2}", utf32), L"  \U0001F600");
  EXPECT_EQ(std::format(L"{:.1}", utf16), L"");
  EXPECT_EQ(std::format(L"{:.1}", utf32), L"");

  const auto note16 = u16styled_text{u"\U0001F600 ab"};
  const auto note32 = u32styled_text{U"\U0001F600 ab"};
  ASSERT_EQ(word_wrap(note16, 4).size(), 2u);
  ASSERT_EQ(word_wrap(note32, 4).size(), 2u);
  EXPECT_EQ(std::format(L"{:4}", wrapped(note16)), L"\U0001F600\nab");
  EXPECT_EQ(std::format(L"{:4}", wrapped(note32)), L"\U0001F600\nab");
  std::wostringstream os;
  os << utf16 << L' ' << utf32 << L'\n'
     << std::setw(4) << wrapped(note16) << L'\n'
     << std::setw(4) << wrapped(note32);
  EXPECT_EQ(os.str(), L"\U0001F600x \U0001F600x\n\U0001F600\nab\n\U0001F600\nab");

  const auto invalid16 = u16styled_text{std::u16string(1, char16_t{0xd800})};
  const auto invalid32 = u32styled_text{std::u32string(1, char32_t{0x110000})};
  EXPECT_EQ(std::format(L"{}", invalid16), L"\ufffd");
  EXPECT_EQ(std::format(L"{}", invalid32), L"\ufffd");
}

namespace {
template<typename Char, typename... Styles>
auto sgr(const Styles&... styles) -> std::basic_string<Char> {
  const auto narrow = tjg::color::to_sgr(styles...);
  return {narrow.begin(), narrow.end()};
}

auto render(const tjg::color::styled_text& value) -> std::string {
  return std::format("{}", value);
}
auto render(const tjg::color::wstyled_text& value) -> std::wstring {
  return std::format(L"{}", value);
}
template<typename Char>
auto chars(const char* value) -> std::basic_string<Char> {
  auto result = std::basic_string<Char>{};
  for (; *value; ++value) result.push_back(static_cast<Char>(*value));
  return result;
}

// A small ANSI interpreter checks the state of each output code unit, without
// using overlay or to_sgr to construct the expected terminal state.
template<typename Char>
void check_states(const std::basic_string<Char>& output,
                  const std::basic_string<Char>& text,
                  const std::vector<tjg::color::text_style>& expected) {
  ASSERT_EQ(text.size(), expected.size());
  auto state = tjg::color::text_style{};
  size_t position = 0;
  for (size_t i = 0; i < output.size();) {
    if (output[i] != Char('\x1b')) {
      ASSERT_LT(position, text.size());
      EXPECT_EQ(output[i++], text[position]);
      EXPECT_EQ(state, expected[position]);
      ++position;
      continue;
    }
    ASSERT_LT(i + 1, output.size());
    ASSERT_EQ(output[i + 1], Char('['));
    i += 2;
    auto parameters = std::vector<unsigned>{};
    unsigned number = 0;
    for (;;) {
      ASSERT_LT(i, output.size());
      auto c = output[i++];
      if (c >= Char('0') && c <= Char('9')) {
        number = number * 10 + static_cast<unsigned>(c - Char('0'));
        continue;
      }
      ASSERT_TRUE(c == Char(';') || c == Char('m'));
      parameters.push_back(number);
      number = 0;
      if (c == Char('m')) break;
    }
    for (size_t p = 0; p < parameters.size(); ++p) {
      const auto code = parameters[p];
      switch (code) {
        case 0: state.clear(); break;
        case 1: state.bold(); break;
        case 2: state.faint(); break;
        case 3: state.italic(); break;
        case 4: state.underline(); break;
        case 5: state.blink(); break;
        case 7: state.reverse(); break;
        case 8: state.conceal(); break;
        case 9: state.strike(); break;
        case 22: state.bold(false).faint(false); break;
        case 23: state.italic(false); break;
        case 24: state.underline(false); break;
        case 25: state.blink(false); break;
        case 27: state.reverse(false); break;
        case 28: state.conceal(false); break;
        case 29: state.strike(false); break;
        case 39: state.fg(tjg::color::no_color); break;
        case 49: state.bg(tjg::color::no_color); break;
        case 38: case 48: {
          ASSERT_LT(p + 1, parameters.size());
          const auto mode = parameters[++p];
          auto color = tjg::color::color_t{};
          if (mode == 2) {
            ASSERT_LT(p + 3, parameters.size());
            color = tjg::color::rgb{static_cast<int>(parameters[p + 1]),
                             static_cast<int>(parameters[p + 2]),
                             static_cast<int>(parameters[p + 3])};
            p += 3;
          } else {
            ASSERT_EQ(mode, 5u);
            ASSERT_LT(p + 1, parameters.size());
            const auto index = parameters[++p];
            if (index >= 232)
              color = tjg::color::gray{static_cast<int>(index - 232)};
            else {
              ASSERT_GE(index, 16u);
              color = tjg::color::cube{static_cast<int>(index - 16)};
            }
          }
          if (code == 38) state.fg(color);
          else state.bg(color);
          break;
        }
        default: {
          const bool background = (code >= 40 && code <= 47) ||
                                  (code >= 100 && code <= 107);
          const auto base = background ? (code >= 100 ? 92u : 40u)
                                       : (code >= 90 ? 82u : 30u);
          ASSERT_GE(code, base);
          const auto index = code - base;
          ASSERT_LT(index, 16u);
          if (background) state.bg(static_cast<tjg::color::term_color>(index));
          else state.fg(static_cast<tjg::color::term_color>(index));
        }
      }
    }
  }
  EXPECT_EQ(position, text.size());
  EXPECT_EQ(state, tjg::color::text_style{});
}

template<typename Char>
void check_nested_formatting() {
  using node = tjg::color::basic_styled_text<Char>;
  const auto outer = tjg::color::text_style{tjg::color::rgb{1, 2, 3}, tjg::color::gray{12},
                                     tjg::color::emphasis::bold};
  auto inner_style = tjg::color::text_style{tjg::color::term_color::green, tjg::color::no_color,
                                    tjg::color::emphasis::italic};
  auto inner = node(chars<Char>("b")) +
               node(chars<Char>("c"), tjg::color::underline());
  inner.style(inner_style);
  auto tree = node(chars<Char>("a")) + inner + node(chars<Char>("d"));
  tree.style(outer);
  const auto saved = tree;
  auto b = outer;
  b.fg(tjg::color::term_color::green).italic();
  auto c = b;
  c.underline();
  check_states(render(tree), chars<Char>("abcd"), {outer, b, c, outer});
  EXPECT_EQ(tree, saved);

  // An absolute group drops outer colors/emphasis, its relative children
  // inherit from that group, and a later sibling resumes the outer state.
  inner_style = tjg::color::absolute(inner_style);
  inner = tjg::color::absolute(inner);
  tree = node(chars<Char>("a")) + inner + node(chars<Char>("d"));
  tree.style(outer);
  b = tjg::color::text_style{tjg::color::term_color::green, tjg::color::no_color,
                       tjg::color::emphasis::italic};
  c = b;
  c.underline();
  check_states(render(tree), chars<Char>("abcd"), {outer, b, c, outer});

  auto plain_absolute = tjg::color::text_style{};
  plain_absolute.absolute();
  tree = node(chars<Char>("a")) + node(chars<Char>("b"), plain_absolute) +
         node(chars<Char>("c"));
  tree.style(outer);
  check_states(render(tree), chars<Char>("abc"), {outer, {}, outer});

  // An absolute outer group does not force a reset at each relative child.
  tree = node(chars<Char>("a")) + node(chars<Char>("b"));
  auto absolute_outer = outer;
  absolute_outer.absolute();
  tree.style(absolute_outer);
  check_states(render(tree), chars<Char>("ab"), {outer, outer});
  // The absolute root resets even from assumed defaults.
  const auto expected = sgr<Char>(absolute_outer) + chars<Char>("ab") +
                        sgr<Char>(tjg::color::text_style{}, outer);
  EXPECT_EQ(render(tree), expected);

  // Equal complete states still honor an explicit absolute child boundary.
  tree = node(chars<Char>("a")) + node(chars<Char>("b"), absolute_outer);
  tree.style(outer);
  const auto boundary = sgr<Char>(outer, tjg::color::text_style{}) +
      chars<Char>("a") + sgr<Char>(absolute_outer) + chars<Char>("b") +
      sgr<Char>(tjg::color::text_style{}, outer);
  EXPECT_EQ(render(tree), boundary);
}
} // namespace

TEST(styled_text_format_test, plain_empty_and_output_iterators) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  EXPECT_EQ(render(tjg::color::styled_text{}), "");
  EXPECT_EQ(render(tjg::color::styled_text{"", tjg::color::bold()}), "");
  EXPECT_EQ(render(tjg::color::styled_text{"literal {}"}), "literal {}");
  EXPECT_EQ(std::format("{:}", tjg::color::styled_text{"plain"}), "plain");
  EXPECT_EQ(render(tjg::color::wstyled_text{L"wide"}), L"wide");
  EXPECT_EQ(std::format("before{}after{}", tjg::color::bold("x"), 42),
            "before\x1b[1mx\x1b[0mafter42");
  auto output = std::vector<char>{'p'};
  std::format_to(std::back_inserter(output), "{}!", tjg::color::bold("x"));
  EXPECT_EQ((std::string{output.begin(), output.end()}), "p\x1b[1mx\x1b[0m!");
  const auto binary = std::string{"a\0{}b", 5};
  EXPECT_EQ(render(tjg::color::styled_text{binary}), binary);
  const auto long_text = std::string(2000, 'x');
  EXPECT_EQ(render(tjg::color::bold(long_text)), "\x1b[1m" + long_text + "\x1b[0m");
  EXPECT_EQ(std::format("before{}after", tjg::color::bold("x")),
            "before\x1b[1mx\x1b[0mafter");
  const auto raw = std::string{"\x1b[4mraw\x1b[24m"};
  EXPECT_EQ(render(tjg::color::styled_text{raw}), raw);
}

TEST(styled_text_format_test, nested_inheritance_and_absolute_boundaries) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  check_nested_formatting<char>();
  check_nested_formatting<wchar_t>();
}

namespace {
template<typename Char, typename... T>
auto format_in_style(tjg::color::text_style style, const char* pattern, const T&... args)
    -> std::basic_string<Char> {
  auto buffer = std::basic_string<Char>{};
  const auto text = chars<Char>(pattern);
  tjg::color::vformat_to(std::back_inserter(buffer), style,
      std::basic_string_view<Char>{text},
      std::make_format_args<tjg::color::detail::format_context<Char>>(args...));
  return buffer;
}

template<typename Char>
void check_context_styles() {
  const auto outer = tjg::color::underline(tjg::color::bg(tjg::color::gray{12}));
  const auto red = tjg::color::fg(tjg::color::term_color::bright_red);
  auto inherited = outer;
  inherited.fg(tjg::color::term_color::bright_red);
  const auto number = 42;
  const auto value = tjg::color::styled(number, red);
  // Both the exact-"{}" shortcut and replacement fields without specs create
  // contexts for custom formatters. Explicit specs use the handler's context.
  check_states(format_in_style<Char>(outer, "{}", value), chars<Char>("42"),
               {inherited, inherited});
  check_states(format_in_style<Char>(outer, "{:}", value), chars<Char>("42"),
               {inherited, inherited});
  check_states(format_in_style<Char>(outer, "a{}z{}", value, 7),
               chars<Char>("a42z7"), {outer, inherited, inherited, outer, outer});
  check_states(format_in_style<Char>(outer, "a{:>{}}z", value, 4),
               chars<Char>("a  42z"),
               {outer, inherited, inherited, inherited, inherited, outer});

  const auto absolute_style = tjg::color::absolute(red);

  const auto absolute = tjg::color::styled(number, absolute_style);
  check_states(format_in_style<Char>(outer, "a{}z", absolute),
               chars<Char>("a42z"), {outer, red, red, outer});
  const auto clear_style = tjg::color::absolute(tjg::color::text_style{});
  const auto clear = tjg::color::styled(number, clear_style);
  check_states(format_in_style<Char>(outer, "a{}z", clear),
               chars<Char>("a42z"), {outer, {}, {}, outer});
  check_states(format_in_style<Char>(outer, "a{}z", tjg::color::styled(42, {})),
               chars<Char>("a42z"), {outer, outer, outer, outer});

  const auto nested_style = tjg::color::bold();

  const auto nested = tjg::color::styled(value, nested_style);
  const auto bold_red = tjg::color::bold(inherited);
  check_states(format_in_style<Char>(outer, "a{}z", nested),
               chars<Char>("a42z"), {outer, bold_red, bold_red, outer});

  using node = tjg::color::basic_styled_text<Char>;
  auto tree = tjg::color::overlay(red, node{chars<Char>("x")}) +
              tjg::color::absolute(tjg::color::bold(node{chars<Char>("y")}));
  check_states(format_in_style<Char>(outer, "a{}z{}", tree, 7),
               chars<Char>("axyz7"), {outer, inherited, tjg::color::bold(), outer, outer});
  check_states(format_in_style<Char>(outer, "a{:>4.1}z", tree),
               chars<Char>("a   xz"),
               {outer, outer, outer, outer, inherited, outer});
  check_states(format_in_style<Char>(outer, "a{:>2.0}z", tree),
               chars<Char>("a  z"), {outer, outer, outer, outer});
  check_states(format_in_style<Char>(outer, "a{}z", node{}),
               chars<Char>("az"), {outer, outer});
  check_states(format_in_style<Char>(tjg::color::absolute(outer), "a{}z", tree),
               chars<Char>("axyz"), {outer, inherited, tjg::color::bold(), outer});

  const auto wrapped_style = tjg::color::italic();

  const auto wrapped = tjg::color::styled(tree, wrapped_style);
  check_states(format_in_style<Char>(outer, "a{}z", wrapped),
               chars<Char>("axyz"),
               {outer, tjg::color::italic(inherited), tjg::color::bold(), outer});
}
} // namespace

struct color_context_nested {};
// A volatile condition keeps the normal return path reachable to the compiler.
struct color_context_throwing { volatile bool should_throw = true; };
struct terminal_state_nested {};

namespace std {
template<> struct formatter<color_context_nested> : formatter<string_view> {
  template<typename Context>
  auto format(color_context_nested, Context& ctx) const
      -> decltype(ctx.out()) {
    const auto text = std::format("a{}z", tjg::color::styled(42, tjg::color::fg(tjg::color::term_color::red)));
    return formatter<string_view>::format(text, ctx);
  }
};
template<> struct formatter<terminal_state_nested> : formatter<int> {
  template<typename Context>
  auto format(terminal_state_nested, Context& ctx) const -> decltype(ctx.out()) {
    return std::format_to(ctx.out(), "a{}z",
                         tjg::color::styled(42, tjg::color::fg(tjg::color::term_color::red)));
  }
};
template<> struct formatter<color_context_throwing> : formatter<int> {
  template<typename Context>
  auto format(const color_context_throwing& value, Context& ctx) const
      -> decltype(ctx.out()) {
    if (value.should_throw) throw format_error("color context test");
    return ctx.out();
  }
};
}

TEST(styled_text_format_test, nested_buffer_context_inherits_style) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto outer = tjg::color::underline();
  const auto red = tjg::color::underline(tjg::color::fg(tjg::color::term_color::red));
  check_states(tjg::color::format(outer, "{}", color_context_nested{}),
               std::string{"a42z"}, {outer, red, red, outer});
  // Nonzero outer width creates a separate buffer context. Its custom child
  // must still inherit underline, even though the complete text exceeds width.
  check_states(tjg::color::format(outer, "{:>1}", color_context_nested{}),
               std::string{"a42z"}, {outer, red, red, outer});
  const auto nested = color_context_nested{};
  const auto wrapped = tjg::color::styled(nested, outer);
  check_states(std::format("{:>1}", wrapped),
               std::string{"a42z"}, {outer, red, red, outer});
}

TEST(styled_text_format_test, separate_format_call_inherits_shared_state) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto outer = tjg::color::underline();
  const auto red = tjg::color::underline(tjg::color::fg(tjg::color::term_color::red));
  check_states(tjg::color::format(outer, "{}", terminal_state_nested{}),
               std::string{"a42z"}, {outer, red, red, outer});
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(), tjg::color::text_style{});
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  EXPECT_THROW((void)tjg::color::format(outer, "{}",
                                tjg::color::styled(color_context_throwing{}, red)),
               std::format_error);
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(), tjg::color::text_style{});
#endif
}

TEST(styled_text_format_test, terminal_state_is_shared_and_exception_safe) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  auto& writer = tjg::color::detail::get_style_writer<char>();
  const auto& terminal = writer.style();
  EXPECT_EQ(terminal, tjg::color::text_style{});
  const auto outer = tjg::color::underline(tjg::color::bg(tjg::color::term_color::blue));
  writer.reset(tjg::color::absolute(outer));
  EXPECT_EQ(writer.style(), outer);
  const auto number = 42;
  const auto inner_style = tjg::color::fg(tjg::color::term_color::red);
  auto inner = tjg::color::styled(number, inner_style);
  (void)std::format("{}", inner);
  EXPECT_EQ(&tjg::color::detail::get_style_writer<char>().style(), &terminal);
  const auto wide_text_style = tjg::color::fg(tjg::color::term_color::red);
  const auto wide_text = tjg::color::styled(number, wide_text_style);
  EXPECT_FALSE(std::format(L"{}", wide_text).empty());
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(), outer);
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  const auto value = color_context_throwing{};
  const auto styled_style = tjg::color::bold();
  auto styled = tjg::color::styled(value, styled_style);
  EXPECT_THROW((void)std::format("{}", styled), std::format_error);
  EXPECT_EQ(writer.style(), tjg::color::bold(outer));
#endif
}

TEST(styled_text_format_test, enclosing_format_context) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  check_context_styles<char>();
  check_context_styles<wchar_t>();
  const auto outer = tjg::color::underline();
  const auto red = tjg::color::fg(tjg::color::term_color::bright_red);
  const auto expected = std::vector<tjg::color::text_style>{
      outer, tjg::color::underline(red), tjg::color::underline(red), outer};
  check_states(tjg::color::format(outer, "a{}z", tjg::color::styled(42, red)),
               std::string{"a42z"}, expected);
  check_states(tjg::color::format(outer, "a{}z",
                          tjg::color::overlay(red, std::to_string(42))),
               std::string{"a42z"}, expected);
  std::wostringstream wide{};
  wide << tjg::color::format(outer, L"a{:}z", tjg::color::styled(42, red)) << L'\n';
  check_states(wide.str(), std::wstring{L"a42z\n"},
               {outer, tjg::color::underline(red), tjg::color::underline(red), outer, {}});
  {
    auto plain = tjg::color::detail::style_writer<char>{};
    const auto select = tjg::color::scoped_style_writer{plain};
    std::ostringstream os{};
    tjg::color::print(os, outer, "a{}z", tjg::color::styled(42, red));
    EXPECT_EQ(os.str(), "a42z");
    EXPECT_WRITE(stdout, tjg::color::print(outer, "a{}z",
                                   tjg::color::styled(42, red)),
        "a42z");
  }
  auto output = std::vector<char>{};
  tjg::color::format_to(std::back_inserter(output), outer, "a{}z",
                 tjg::color::overlay(red, "42"));
  check_states(std::string{output.begin(), output.end()}, std::string{"a42z"},
               expected);
  // Independent operations begin at defaults, even after styled output.
  EXPECT_EQ(std::format("{}", 42), "42");
}

TEST(styled_text_format_test, compiled_nested_style_and_pointer_output) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto inner = tjg::color::bold("x");
  const auto wrapped_style = tjg::color::underline();
  const auto wrapped = tjg::color::styled(inner, wrapped_style);
  const auto both = tjg::color::underline(tjg::color::bold());
  check_states(std::format("a{}z", wrapped),
               std::string{"axz"}, {{}, both, {}});
  auto buffer = std::string(128, '\0');
  const auto end = std::format_to(&buffer[0], "a{:>3}z", wrapped);
  buffer.resize(static_cast<size_t>(end - &buffer[0]));
  check_states(buffer, std::string{"a  xz"},
               {{}, both, both, both, {}});
}

TEST(styled_text_format_test, unsupported_specifications) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  const auto value = tjg::color::bold("text");
  EXPECT_THROW((void)runtime_format("{:+}", value), std::format_error);
#endif
}

TEST(styled_text_format_test, stream_insertion_options) {
  const auto writers = tjg::test::scoped_plain_writers{};
  const auto tree = tjg::color::bold(tjg::color::styled_text{"ab"} +
                             tjg::color::styled_text{"cdefgh", tjg::color::fg(tjg::color::term_color::red)});
  for (auto alignment : {std::ios_base::left, std::ios_base::right,
                         std::ios_base::internal, std::ios_base::fmtflags{}}) {
    std::ostringstream os;
    os.setf(alignment, std::ios_base::adjustfield);
    os << std::hex << std::setprecision(4) << std::setfill('*') << std::setw(11);
    const auto flags = os.flags();
    auto& result = (os << tree);
    EXPECT_EQ(&result, &os);
    if (alignment == std::ios_base::left) {
      EXPECT_EQ(os.str(), "abcdefgh***");
    } else {
      EXPECT_EQ(os.str(), "***abcdefgh");
    }
    EXPECT_EQ(os.width(), 0);
    EXPECT_EQ(os.precision(), 4);
    EXPECT_EQ(os.fill(), '*');
    EXPECT_EQ(os.flags(), flags);
    os << '!';
    EXPECT_EQ(os.str().back(), '!');
  }
  std::ostringstream default_stream;
  default_stream << tree;
  EXPECT_EQ(default_stream.str(), "abcdefgh");
  std::ostringstream zero;
  zero << std::setprecision(0) << std::setfill('*') << std::setw(3) << tree;
  EXPECT_EQ(zero.str(), "abcdefgh");
  EXPECT_EQ(zero.precision(), 0);
  std::ostringstream empty;
  empty << std::setfill('*') << std::setw(3) << tjg::color::bold("");
  EXPECT_EQ(empty.str(), "***");
}

TEST(styled_text_format_test, stream_insertion_wide_and_utf8) {
  const auto writers = tjg::test::scoped_plain_writers{};
  std::wostringstream wide;
  wide << std::left << std::setfill(L'\u2603') << std::setprecision(2)
       << std::setw(5) << tjg::color::bold(tjg::color::wstyled_text{L"abcd"});
  EXPECT_EQ(wide.str(), L"abcd\u2603");
  EXPECT_EQ(wide.width(), 0);
  EXPECT_EQ(wide.fill(), L'\u2603');
  const auto tree = tjg::color::bold(
    tjg::color::u8styled_text{u8"\u6771\u4eac"} + u8"abc");
  std::ostringstream utf8;
  utf8 << std::left << std::setprecision(3) << std::setw(9) << tree;
  EXPECT_EQ(utf8.str(), "\xe6\x9d\xb1\xe4\xba\xac" "abc  ");
  std::ostringstream absolute;
  const auto protected_tree = tjg::color::bold(
      tjg::color::styled_text{"a"} + tjg::color::absolute(tjg::color::underline("b")) + "c");
  absolute << protected_tree;
  EXPECT_EQ(absolute.str(), "abc");
}

TEST(styled_text_format_test, stream_insertion_writes_text_in_bulk) {
  const auto writers = tjg::test::scoped_plain_writers{};
  struct bulk_buffer : std::streambuf {
    std::string text;
    int writes = 0;

    std::streamsize xsputn(const char* data, std::streamsize size) override {
      ++writes;
      text.append(data, static_cast<std::size_t>(size));
      return size;
    }
  } buffer;
  std::ostream os{&buffer};
  os << tjg::color::bold("bulk output");
  EXPECT_TRUE(os.good());
  EXPECT_EQ(buffer.text, "bulk output");
  EXPECT_EQ(buffer.writes, 1);
}

TEST(styled_text_format_test, stream_insertion_failure) {
  std::ostringstream os;
  os.setstate(std::ios_base::failbit);
  os << std::setw(3) << tjg::color::bold("text");
  EXPECT_EQ(os.str(), "");
  EXPECT_EQ(os.width(), 3);
  std::wostringstream wide;
  wide.setstate(std::ios_base::failbit);
  wide << tjg::color::bold(L"text");
  EXPECT_EQ(wide.str(), L"");
  struct failing_buffer : std::streambuf {
    std::streamsize xsputn(const char*, std::streamsize) override { return 0; }
  } buffer;
  std::ostream failing{&buffer};
  failing << tjg::color::bold("text");
  EXPECT_TRUE(failing.bad());
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  failing.clear();
  failing.exceptions(std::ios_base::badbit);
  EXPECT_THROW(failing << tjg::color::bold("text"), std::ios_base::failure);
#endif
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
TEST(styled_text_format_test, stream_insertion_buffer_exception) {
  struct write_error {};
  struct throwing_buffer : std::streambuf {
    int_type overflow(int_type) override { throw write_error{}; }
    std::streamsize xsputn(const char*, std::streamsize) override {
      throw write_error{};
    }
  } buffer;
  std::ostream os{&buffer};
  const auto text = tjg::color::bold("text");

  EXPECT_NO_THROW(os << text);
  EXPECT_TRUE(os.bad());
  EXPECT_TRUE(tjg::color::detail::get_style_writer<char>().style().empty());

  os.clear();
  os.exceptions(std::ios_base::badbit);
  EXPECT_THROW(os << text, write_error);
  EXPECT_TRUE(os.bad());
  EXPECT_TRUE(tjg::color::detail::get_style_writer<char>().style().empty());
}
#endif

TEST(styled_text_format_test, all_parent_child_emphasis_pairs) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto colors = tjg::color::text_style{tjg::color::term_color::red,
                                      tjg::color::cube{1, 2, 3}};
  for (unsigned parent = 0; parent < 256; ++parent) {
    auto enclosing = colors;
    enclosing.emph(static_cast<tjg::color::emphasis>(parent));
    for (unsigned child = 0; child < 256; ++child) {
      auto relative = tjg::color::text_style{static_cast<tjg::color::emphasis>(child)};
      auto absolute = relative;
      absolute.absolute();
      auto tree = tjg::color::styled_text{"a"} + tjg::color::styled_text{"b", relative} +
                  tjg::color::styled_text{"c", absolute} + tjg::color::styled_text{"d"};
      tree.style(enclosing);
      auto inherited = colors;
      inherited.emph(static_cast<tjg::color::emphasis>(parent | child));
      check_states(render(tree), std::string{"abcd"},
                   {enclosing, inherited, relative, enclosing});
    }
  }
}

namespace {
template<typename Char>
void check_string_specifications() {
  using node = tjg::color::basic_styled_text<Char>;
  const char* specifications[] = {
      "{}", "{:s}", "{:8}", "{:>8}", "{:_<8}", "{:*^9}",
      "{:.0}", "{:.1}", "{:.3}", "{:.20}", "{:>8.3s}", "{:*^8.0}"};
  const auto plain = chars<Char>("abcdef");
  const auto tree = node{chars<Char>("ab")} + node{chars<Char>("cde")} +
                    node{chars<Char>("f")};
  for (const auto spec : specifications) {
    const auto pattern = chars<Char>(spec);
    EXPECT_EQ(runtime_format(pattern, tree),
              runtime_format(pattern, plain));
    EXPECT_EQ(runtime_format(pattern, node{}),
              runtime_format(pattern, std::basic_string<Char>{}));
  }
  EXPECT_EQ(runtime_format(chars<Char>("{:>{}.{}}"), tree, 8, 3),
            runtime_format(chars<Char>("{:>{}.{}}"), plain, 8, 3));
  const auto root = tjg::color::fg(tjg::color::term_color::red);
  const auto child = tjg::color::bold(root);
  const auto absolute = tjg::color::underline();
  auto styled = node{chars<Char>("ab"), tjg::color::bold()} +
      tjg::color::absolute(node{chars<Char>("cd"), absolute}) +
      node{chars<Char>("ef")};
  styled.style(root);
  const auto saved = styled;
  check_states(runtime_format(chars<Char>("{:*^8.3}"), styled),
      chars<Char>("**abc***"), {root, root, child, child, absolute, root, root, root});
  check_states(runtime_format(chars<Char>("{:>3.0}"), styled),
      chars<Char>("   "), {root, root, root});
  check_states(runtime_format(chars<Char>("{:>3}"), node{std::basic_string<Char>{}, root}),
      chars<Char>("   "), {root, root, root});
  EXPECT_EQ(styled, saved);
}
} // namespace

TEST(styled_text_format_test, string_specifications) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  check_string_specifications<char>();
  check_string_specifications<wchar_t>();
  EXPECT_EQ(std::format("{:>6.3}", tjg::color::styled_text{"abcdef"}),
            "   abc");
  auto output = std::vector<char>{};
  std::format_to(std::back_inserter(output), "{:>6.3}",
                 tjg::color::styled_text{"abcdef"});
  EXPECT_EQ((std::string{output.begin(), output.end()}), "   abc");
  EXPECT_EQ(std::format("{0:>{1}.{2}}", tjg::color::styled_text{"abcdef"}, 6, 3),
            "   abc");
}

TEST(styled_text_format_test, unicode_precision) {
  struct unicode_case {
    std::u8string text;
    int precision;
    std::string prefix;
    std::size_t width;
  };
  const unicode_case cases[] = {
      {u8"caf\u00e9", 3, "caf", 3},
      {u8"caf\u00e9", 4, "caf\xc3\xa9", 4},
      {u8"\u754c!", 1, "", 0},
      {u8"\u754c!", 2, "\xe7\x95\x8c", 2},
      {u8"\u754c!", 3, "\xe7\x95\x8c!", 3},
      {u8"\U0001f600!", 1, "", 0},
      {u8"\U0001f600!", 2, "\xf0\x9f\x98\x80", 2},
      {u8"e\u0301", 1, "e\xcc\x81", 1},
      {u8"e\u0301!", 2, "e\xcc\x81!", 2},
      {std::u8string{char8_t{0xff}, u8'!'}, 1, "\xff", 1},
      {std::u8string{u8"a\0b", 3}, 2, std::string{"a\0b", 3}, 2}};
  for (const auto& sample : cases) {
    const auto tree = tjg::color::u8styled_text{u8"x"}
                    + tjg::color::u8styled_text{sample.text} + u8"later";
    const auto padding = std::size_t{14} - 1 - sample.width;
    const auto expected = std::string(padding / 2, '*') + "x" + sample.prefix +
                          std::string(padding - padding / 2, '*');
    EXPECT_EQ(std::format("{:*^14.{}}", tree, sample.precision + 1), expected);
  }
  // A wide grapheme that cannot fit stops the traversal, including later leaves.
  const auto tree = tjg::color::u8styled_text{u8"a"} + u8"\u754c" + u8"b";
  EXPECT_EQ(std::format("{:.2}", tree), "a");
  EXPECT_EQ(std::format("{:\xc2\xb7^5.1}", tree),
            std::format("{:\xc2\xb7^5.1}", "a"));
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  EXPECT_THROW((void)runtime_format("{:>{}}", tree, -1), std::format_error);
  EXPECT_THROW((void)runtime_format("{:.{}}", tree, -1), std::format_error);
#endif
}

TEST(styled_text_format_test, byte_precision) {
  const auto text = tjg::color::styled_text{"\xcf\x80\xcc\x82"};
  EXPECT_EQ(std::format("{:>5}", text), " \xcf\x80\xcc\x82");
  EXPECT_EQ(std::format("{:.1}", text), "\xcf");
}

TEST(styled_text_format_test, wide_code_unit_precision) {
  using namespace tjg::color;
  const auto high = static_cast<wchar_t>(0xd83d);
  const auto low = static_cast<wchar_t>(0xde00);
  const auto units = std::wstring{high, low};
  const auto text = wstyled_text{units};
  EXPECT_EQ(std::format(L"{:.1}", text), std::wstring(1, high));
  EXPECT_EQ(std::format(L"{:>3}", text), L" " + units);
  EXPECT_EQ(std::format(L"{:?}", text), L"\"\\ud83d\\ude00\"");
  const auto symbols = tjg::display_symbols{std::wstring_view{units}};
  EXPECT_EQ(symbols.front().text.size(), 1u);
  EXPECT_EQ(tjg::display_width(symbols.begin(), symbols.end()), 2u);
}

TEST(styled_text_format_test, display_symbol_iteration) {
  using namespace tjg::color;
  constexpr auto bytes = std::string_view{"a\x1b[31mb\x1b[m"};
  constexpr auto visible = tjg::make_display_symbols<true>(bytes);
  static_assert(std::ranges::forward_range<decltype(visible)>);
  static_assert(!std::ranges::bidirectional_range<decltype(visible)>);
  static_assert(tjg::display_width(visible.begin(), visible.end()) == 2);
  static_assert(tjg::display_width(bytes.data(), bytes.data() + bytes.size()) == bytes.size());

  static_assert(tjg::make_display_symbols<true>(L"a\x1b[0m").front().text == L"a");
  const auto utf8_text = std::u8string{u8"\u03c0\u0302\U0001f469\u200d\U0001f4bb"};
  const auto utf8 = tjg::make_display_symbols(utf8_text);
  const auto utf16 = tjg::make_display_symbols(u"\u03c0\u0302\U0001f469\u200d\U0001f4bb");
  const auto utf32 = tjg::make_display_symbols(U"\u03c0\u0302\U0001f469\u200d\U0001f4bb");
  EXPECT_EQ(utf8.front().text, u8"\u03c0\u0302");
  EXPECT_EQ(utf16.front().text, u"\u03c0\u0302");
  EXPECT_EQ(utf32.front().text, U"\u03c0\u0302");
  EXPECT_EQ(tjg::display_width(utf8.begin(), utf8.end()), 3u);
  EXPECT_EQ(tjg::display_width(utf16.begin(), utf16.end()), 3u);
  EXPECT_EQ(tjg::display_width(utf32.begin(), utf32.end()), 3u);
  EXPECT_EQ(std::format("{:>4.1}", u8styled_text{u8"\u03c0\u0302\u00b2"}),
            "   \xcf\x80\xcc\x82");
  EXPECT_EQ(std::format("{:4}", wrapped(u8styled_text{u8"12\u03c0\u0302" u8"34"})),
            "12\xcf\x80\xcc\x82-\n34");
}

namespace {
template<typename Char>
void check_deferred_transitions() {
  using node = tjg::color::basic_styled_text<Char>;
  const auto root = tjg::color::fg(tjg::color::term_color::red);
  const auto child = tjg::color::bold(root);
  const auto inner = tjg::color::underline(child);
  auto tree = tjg::color::overlay(root, tjg::color::bold(
      tjg::color::underline(node{chars<Char>("abc")}) + chars<Char>("later")) +
      chars<Char>("tail"));
  const auto opening = sgr<Char>(inner, tjg::color::text_style{});
  const auto reset = sgr<Char>(tjg::color::text_style{}, inner);
  EXPECT_EQ(runtime_format(chars<Char>("{:.1}"), tree),
            opening + chars<Char>("a") + reset);
  const auto padded = opening + chars<Char>("a") +
      sgr<Char>(root, inner) + chars<Char>("  ") +
      sgr<Char>(tjg::color::text_style{}, root);
  EXPECT_EQ(runtime_format(chars<Char>("{:<3.1}"), tree), padded);
  EXPECT_EQ(runtime_format(chars<Char>("{:.0}"), tree),
            std::basic_string<Char>{});

  // The enclosing group never prints: only its absolute child needs an entry.
  const auto absolute = tjg::color::absolute(tjg::color::underline());
  const auto group = tjg::color::overlay(root, tjg::color::absolute(tjg::color::underline(
      node{chars<Char>("abc")})) + chars<Char>("later"));
  auto relative = absolute;
  relative.absolute(false);
  EXPECT_EQ(runtime_format(chars<Char>("{:.1}"), group),
      sgr<Char>(absolute, tjg::color::text_style{}) + chars<Char>("a") +
      sgr<Char>(tjg::color::text_style{}, relative));
}
} // namespace

TEST(styled_text_format_test, deferred_transitions) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  check_deferred_transitions<char>();
  check_deferred_transitions<wchar_t>();
}


namespace {
template <typename Char> void check_defaults_and_overrides() {
  using node = tjg::color::basic_styled_text<Char>;
  using tc = tjg::color::term_color;
  const auto defaults = tjg::color::fg(tc::white).bg(tc::blue);
  const auto yellow = tjg::color::fg(tc::yellow).bg(tc::blue);
  const auto white = defaults;
  auto protected_group = node{chars<Char>("C"), tjg::color::fg(tc::red)}
      + node{chars<Char>("D")};
  protected_group.style(tjg::color::absolute(tjg::color::text_style{}));
  const auto text = node{chars<Char>("A"), tjg::color::fg(tc::yellow)}
      + node{chars<Char>("B")} + protected_group;
  check_states(render(tjg::color::underlay(defaults, text)), chars<Char>("ABCD"),
               {yellow, white, tjg::color::fg(tc::red), tjg::color::text_style{}});
  check_states(render(tjg::color::overlay(defaults, text)), chars<Char>("ABCD"),
               {white, white, tjg::color::fg(tc::red), tjg::color::text_style{}});
  const auto leaf = node{chars<Char>("A"), tjg::color::fg(tc::yellow)};
  const auto branch = leaf + node{chars<Char>("B")};
  check_states(runtime_format(chars<Char>("{:.1}"),
                          tjg::color::underlay(defaults, leaf)), chars<Char>("A"), {yellow});
  check_states(runtime_format(chars<Char>("{:.1}"),
                          tjg::color::underlay(defaults, branch)), chars<Char>("A"), {yellow});
}
}  // namespace
TEST(styled_text_format_test, defaults_and_recursive_overrides) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  check_defaults_and_overrides<char>();
  check_defaults_and_overrides<wchar_t>();
}

TEST(styled_text_format_test, standard_tree_specs_and_debug) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto tree = tjg::color::bold(tjg::color::styled_text{"hello "} +
      tjg::color::styled_text{"world", tjg::color::fg(tjg::color::term_color::blue)});
  const auto child_open = std::string{"\x1b[34m"};
  const auto child_close = std::string{"\x1b[39m"};
  const auto rendered = "\x1b[1mhello " + child_open + "world\x1b[0m";
  EXPECT_EQ(std::format("{}", tree), rendered);
  EXPECT_EQ(std::format("{:s}", tree), rendered);
  EXPECT_EQ(std::format("{:>15}", tree), "\x1b[1m    hello " + child_open + "world\x1b[0m");
  EXPECT_EQ(std::format("{:*^15.9}", tree),
            "\x1b[1m***hello " + child_open + "wor" + child_close + "***\x1b[0m");
  EXPECT_EQ(std::format("{:.0}", tree), "");
  EXPECT_EQ(std::format("{:*>8.0}", tree), "\x1b[1m********\x1b[0m");
  EXPECT_EQ(std::format("{:?}", tree), "b {\n  \"hello \"\n  blue \"world\"\n}\n");
  EXPECT_EQ(std::format("{:>{}.{}s} {}", tree, 12, 9, 42),
            "\x1b[1m   hello " + child_open + "wor\x1b[0m 42");
  EXPECT_THROW((void)runtime_format("{0:*^{1}.{2}?}", tree, 15, 9),
               std::format_error);
  const auto wide = tjg::color::underline(tjg::color::wstyled_text{L"wide"} + L" tree");
  EXPECT_EQ(std::format(L"{:*^15.6}", wide), L"\x1b[4m****wide t*****\x1b[0m");
  EXPECT_EQ(std::format(L"{:?}", wide), L"_ {\n  \"wide\"\n  \" tree\"\n}\n");
  EXPECT_EQ(std::formatted_size("{}", tree), std::format("{}", tree).size());
  char output[256] = {};
  const auto end = std::format_to(output, "{:*>12.9}", tree);
  EXPECT_EQ(std::string(output, end), std::format("{:*>12.9}", tree));
  const auto result = std::format_to_n(output, 7, "{}", tree);
  EXPECT_EQ(result.size, static_cast<std::ptrdiff_t>(std::formatted_size("{}", tree)));
  EXPECT_EQ(std::string(output, output + 7), std::format("{}", tree).substr(0,7));
}

TEST(styled_text_format_test, standard_tree_inherits_and_restores_style) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto outer = tjg::color::underline(tjg::color::bg(tjg::color::gray{12}));
  const auto tree = tjg::color::styled_text{"a"} +
      tjg::color::styled_text{"b", tjg::color::fg(tjg::color::term_color::red)} +
      tjg::color::absolute(tjg::color::bold("c")) + "d";
  auto red = outer; red.fg(tjg::color::term_color::red);
  check_states(std::format("{}", tjg::color::styled(tree, outer)), std::string{"abcd"},
               {outer, red, tjg::color::bold(), outer});
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(), tjg::color::text_style{});
  const auto empty = tjg::color::absolute(tjg::color::styled_text{});
  EXPECT_EQ(std::format("{}", empty), "");
  EXPECT_EQ(std::format("{:.0}", tree), "");
  EXPECT_EQ(std::format("{:>4.0}", tree), "    ");
  auto width = -1;
  EXPECT_THROW((void)std::vformat("{:>{}}", std::make_format_args(tree, width)),
               std::format_error);
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(), tjg::color::text_style{});
  for (const char* spec : {"{:08}", "{:+}", "{:.}", "{:d}", "{:s?}"}) {
    EXPECT_THROW((void)std::vformat(spec, std::make_format_args(tree)), std::format_error);
  }
}

namespace {
using temporary_file = std::unique_ptr<std::FILE, decltype([](std::FILE* file) {
  std::fclose(file);
})>;

struct tree_throwing_output {
  using difference_type = std::ptrdiff_t;
  int* remaining = nullptr;
  auto operator*() -> tree_throwing_output& { return *this; }
  auto operator++() -> tree_throwing_output& { return *this; }
  auto operator++(int) -> tree_throwing_output { return *this; }
  auto operator=(char) -> tree_throwing_output& {
    if (--*remaining == 0) throw std::runtime_error("output failed");
    return *this;
  }
};
}
TEST(styled_text_format_test, failed_iterator_write_disables_later_writes) {
  int remaining = 1;
  auto out = tjg::color::detail::iterator_output<char, tree_throwing_output>{
    tree_throwing_output{&remaining}};
  EXPECT_THROW(out.write("x"), std::runtime_error);
  ASSERT_EQ(remaining, 0);
  EXPECT_THROW(out.write("y"), std::runtime_error);
  EXPECT_THROW(out.write('z'), std::runtime_error);
  EXPECT_EQ(remaining, 0);
}

TEST(styled_text_format_test, tree_renderer_output_failure_keeps_applied_style) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  const auto outer = tjg::color::underline();
  tjg::color::detail::get_style_writer<char>().reset(outer);
  const auto tree = tjg::color::bold(std::string(40, 'x'));
  int remaining = 20;
  const auto specs = tjg::color::detail::string_format_specs<char>{};
  auto renderer = tjg::color::detail::styled_text_renderer<char>{specs};
  EXPECT_THROW(renderer.format(tree, tree_throwing_output{&remaining}),
               std::runtime_error);
  EXPECT_EQ(remaining, 0);
  EXPECT_EQ(tjg::color::detail::get_style_writer<char>().style(),
            tjg::color::bold(outer));
}
TEST(styled_text_format_test, named_dynamic_specs_are_rejected) {
  const auto tree = tjg::color::styled_text{"hello world"};
  EXPECT_THROW((void)runtime_format("{:>{width}.{prec}}", tree, 9, 5),
               std::format_error);
}

TEST(styled_text_format_test, wrapped_format_uses_display_width) {
  using namespace tjg::color;
  const auto text = wrapped(styled_text{"alpha beta"});
  EXPECT_EQ(std::format("{:5}", text), "alpha\nbeta");
  EXPECT_EQ(std::format("{:{}}", text, 5u), "alpha\nbeta");
  EXPECT_EQ(std::format("{0:*>{1}}", text, 5), "alpha\n*beta");
  EXPECT_EQ(std::format("{:*>5}", wrapped(styled_text{"alpha B"})),
            "alpha\n****B");
  const auto eighty = std::string(80, 'x');
  EXPECT_EQ(std::format("{}", wrapped(styled_text{eighty + " x"})),
            eighty + "\nx");
  auto os = std::ostringstream{};
  os << wrapped(styled_text{eighty + " x"});
  EXPECT_EQ(os.str(), eighty + "\nx");
  EXPECT_EQ(std::format("{}", wrapped(styled_text{"a\n\nb\n"})), "a\n\nb");
  EXPECT_EQ(std::format("{}", wrapped(styled_text{" \t\n"})), "");
}

TEST(styled_text_format_test, selected_writer_handles_wrapped_text_and_fill) {
  using namespace tjg::color;
  class test_writer : public detail::style_writer<char> {
    void write_text(detail::render_context<char>& out, std::string_view text,
                    std::size_t count) const override
    {
      if (text == "\n") text = "|";
      if (text == " ") text = "_";
      out.write(text, count);
    }
  } writer;

  auto selected = scoped_style_writer{writer};
  EXPECT_EQ(&detail::get_style_writer<char>(), &writer);

  {
    auto plain = detail::style_writer<char>{};
    auto nested = scoped_style_writer{plain};
    EXPECT_EQ(&detail::get_style_writer<char>(), &plain);
  }
  EXPECT_EQ(&detail::get_style_writer<char>(), &writer);

  const auto text = bold(styled_text{"alpha B"});
  EXPECT_EQ(std::format("{: >8}", text), "_alpha B");
  EXPECT_EQ(std::format("{:*>5.1}", wrapped(text)), "alpha|_***B");
  EXPECT_TRUE(writer.style().empty());

  auto os = std::ostringstream{};
  os << std::setw(5) << wrapped(text);
  EXPECT_EQ(os.str(), "alpha|B");
  os.str("");
  std::print(os, "{:5}", wrapped(text));
  EXPECT_EQ(os.str(), "alpha|B");
}

TEST(styled_text_format_test, sgr_adapter_supports_temporary_print_destinations) {
  using namespace tjg::color;
  auto& previous = detail::get_style_writer<char>();
  const auto text = wrapped(bold(styled_text{"alpha B"}));
  const auto expected = std::string{"\x1b[1malpha\x1b[0m\n\x1b[1mB\x1b[0m"};
  EXPECT_EQ(std::format("{:5}", text), expected);

  auto os = std::ostringstream{};
  std::print(sgr_writer_adapter(os), "{:5}", text);
  EXPECT_EQ(os.str(), expected);
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);
  os.str("");
  tjg::color::print(sgr_writer_adapter(os), "{:5}", text);
  EXPECT_EQ(os.str(), expected);

  auto file = temporary_file{std::tmpfile()};
  ASSERT_NE(file, nullptr);
  tjg::color::print(sgr_writer_adapter(file.get()), "{:5}", text);
  ASSERT_EQ(std::fseek(file.get(), 0, SEEK_SET), 0);
  auto output = std::string(expected.size(), '\0');
  ASSERT_EQ(std::fread(output.data(), 1, output.size(), file.get()),
            output.size());
  EXPECT_EQ(output, expected);
  EXPECT_EQ(std::fgetc(file.get()), EOF);
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);
}

TEST(styled_text_format_test, tagged_adapter_supports_temporary_destinations) {
  using namespace tjg::color;
  auto& previous = detail::get_style_writer<char>();
  const auto text = bold("a<b");
  const auto expected = std::string{"<b>a\\<b</>"};
  auto os = std::ostringstream{};
  std::print(tagged_writer_adapter(os), "{}", text);
  EXPECT_EQ(os.str(), expected);
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);

  auto file = temporary_file{std::tmpfile()};
  ASSERT_NE(file, nullptr);
  tjg::color::print(tagged_writer_adapter(file.get()), "{}", text);
  ASSERT_EQ(std::fseek(file.get(), 0, SEEK_SET), 0);
  auto output = std::string(expected.size(), '\0');
  ASSERT_EQ(std::fread(output.data(), 1, output.size(), file.get()), output.size());
  EXPECT_EQ(output, expected);
  EXPECT_EQ(std::fgetc(file.get()), EOF);
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);
} // tagged_adapter_supports_temporary_destinations

TEST(styled_text_format_test, html_adapter_preserves_spaces_and_newlines) {
  using namespace tjg::color;
  auto& previous = detail::get_style_writer<char>();
  const auto text = bold(styled_text{"<&>\n  x"});
  const auto lines = wrapped(styled_text{"alpha B"});
  constexpr auto opening =
      "<div style=\"white-space:pre-wrap;font-family:monospace\">";
  auto os = std::ostringstream{};
  {
    const auto out = html_writer_adapter(os);
    std::println(out, "{:>8}", text);
    tjg::color::print(out, "{:5}", lines);
  }
  EXPECT_EQ(os.str(), std::string{opening}
            + "<span style=\"font-weight:bold;\"> &lt;&amp;&gt;\n  x</span>"
              "\nalpha\nB</div>");
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);

  auto file = temporary_file{std::tmpfile()};
  ASSERT_NE(file, nullptr);
  std::print(html_writer_adapter(file.get()), "{:5}", lines);
  ASSERT_EQ(std::fseek(file.get(), 0, SEEK_SET), 0);
  const auto expected = std::string{opening} + "alpha\nB</div>";
  auto output = std::string(expected.size(), '\0');
  ASSERT_EQ(std::fread(output.data(), 1, output.size(), file.get()),
            output.size());
  EXPECT_EQ(output, expected);
  EXPECT_EQ(std::fgetc(file.get()), EOF);
  EXPECT_EQ(&detail::get_style_writer<char>(), &previous);
}

TEST(styled_text_format_test, wrapped_rejects_invalid_specs) {
  const auto text = tjg::color::wrapped(tjg::color::styled_text{"a"});
  EXPECT_THROW((void)runtime_format("{:3}", text), std::format_error);
  EXPECT_THROW((void)runtime_format("{:{}}", text, 0), std::format_error);
  EXPECT_THROW((void)runtime_format("{:6.3}", text), std::format_error);
  EXPECT_THROW((void)runtime_format("{:6.7}", text), std::format_error);
  EXPECT_THROW((void)runtime_format("{:.77}", text), std::format_error);
  EXPECT_THROW((void)runtime_format("{:.{}}", text, -1), std::format_error);
  EXPECT_THROW((void)runtime_format("{:6.{}}", text, 3u), std::format_error);
  EXPECT_THROW((void)runtime_format("{:8.2?}", text), std::format_error);
}

TEST(styled_text_format_test, wrapped_hanging_indent) {
  const auto writers = tjg::test::scoped_sgr_writers{};
  using namespace tjg::color;
  const auto text = wrapped(styled_text{"1234567 x yy\n \t\nz\n"});
  EXPECT_EQ(std::format("{:8.2}", text), "1234567\n  x yy\n\n  z");
  EXPECT_EQ(std::format("{0:{1}.{2}}", text, 8u, 2), "1234567\n  x yy\n\n  z");
  EXPECT_EQ(std::format("{:*<8.2}", text), "1234567*\n  x yy**\n\n  z*****");
  EXPECT_EQ(std::format("{:*>8.2}", text), "*1234567\n  **x yy\n\n  *****z");
  EXPECT_EQ(std::format("{:*^8.2}", text), "1234567*\n  *x yy*\n\n  **z***");
  EXPECT_EQ(std::format("{:*>8.0}", text), std::format("{:*>8}", text));
  EXPECT_EQ(std::format("{:>6.2}", wrapped(styled_text{"\nx"})), "\n     x");
  EXPECT_EQ(std::format("{:.2}", text), "1234567 x yy\n\n  z");
  EXPECT_EQ(std::format("{:6.2}", wrapped(styled_text{"x\nabcdef"})),
            "x\n  abc-\n  def");

  const auto root = bg(term_color::red);
  const auto green = fg(term_color::green);
  auto nested = styled_text{"x\n"} + styled_text{"y", absolute(green)};
  nested.style(root);
  auto states = std::vector<text_style>(13, root);
  states[6] = {};
  states.back() = green;
  check_states(std::format("{:*>6.2}", wrapped(nested)),
               std::string{"*****x\n  ***y"}, states);
}

TEST(styled_text_format_test, wrapped_wide_format_and_stream) {
  using namespace tjg::color;
  const auto text = wrapped(bold(wstyled_text{L"alpha beta"}));
  {
    const auto writers = tjg::test::scoped_sgr_writers{};
    const auto formatted = std::format(L"{:6.2}", text);
    EXPECT_EQ(formatted, std::format(L"{}\n{}", bold(wstyled_text{L"alpha"}),
                                    bold(wstyled_text{L"  beta"})));
  }

  const auto writers = tjg::test::scoped_plain_writers{};
  auto os = std::wostringstream{};
  os << std::setw(5) << text;
  EXPECT_EQ(os.str(), L"alpha\nbeta");
  EXPECT_EQ(os.width(), 0);
}

TEST(styled_text_format_test, wrapped_stream_consumes_width) {
  using namespace tjg::color;
  const auto text = wrapped(bold(styled_text{"alpha beta"}));
  {
    const auto writers = tjg::test::scoped_sgr_writers{};
    const auto expected = render(bold(styled_text{"alpha"})) + '\n'
                        + render(bold(styled_text{"beta"}));
    EXPECT_EQ(std::format("{:5}", text), expected);
  }
  const auto writers = tjg::test::scoped_plain_writers{};
  auto os = std::ostringstream{};
  os << std::setprecision(2) << std::setw(5) << text;
  EXPECT_EQ(os.str(), "alpha\nbeta");
  EXPECT_EQ(os.width(), 0);
  EXPECT_EQ(os.precision(), 2);
  os.str("");
  os << std::left << std::setfill('.') << std::setw(5)
     << wrapped(styled_text{"alpha B"}) << '!';
  EXPECT_EQ(os.str(), "alpha\nB....!");
  EXPECT_EQ(os.fill(), '.');
  EXPECT_THROW(os << std::setw(3) << text, std::format_error);
  EXPECT_EQ(os.width(), 0);
}
