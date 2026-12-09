// This target deliberately has no {fmt} library or test harness dependency.
#include "tjg/color.hpp"

#include <sstream>

#include <stdexcept>

#include <cstdlib>

#ifdef FMT_VERSION
#  error "The extension must not include the fmt engine"
#endif

auto terminal_state_from_other_translation_unit() -> const tjg::color::text_style&;

namespace {
void check(bool value) {
  if (!value) std::abort();
}
}  // namespace

int main() {
  const auto red = tjg::color::fg(tjg::color::term_color::red);
  check(&terminal_state_from_other_translation_unit() ==
        &tjg::color::detail::get_style_writer<char>().style());
  const auto bold = tjg::color::bold();
  const auto hello = tjg::color::styled("hello", bold);
  auto wide = std::wstring{};
  const int value = 42;
  {
    tjg::color::detail::sgr_writer<char> narrow_writer;
    tjg::color::detail::sgr_writer<wchar_t> wide_writer;
    const auto select_narrow = tjg::color::scoped_style_writer{narrow_writer};
    const auto select_wide = tjg::color::scoped_style_writer{wide_writer};
    const auto rendered = std::format("{}", hello);
    check(rendered == "\x1b[1mhello\x1b[0m");
    check(tjg::strip_ansi(rendered) == "hello");
    check(tjg::backslash_unescape(tjg::backslash_escape(rendered)) == rendered);
    check(tjg::color::format(red, "{} {}", 42, hello) ==
          "\x1b[31m42 \x1b[1mhello\x1b[22m\x1b[0m");
    auto output = std::string{};
    tjg::color::format_to(std::back_inserter(output), red, "{:04x}", 42);
    check(output == "\x1b[31m002a\x1b[0m");
    tjg::color::format_to(std::back_inserter(wide), red, L"{}", 42);
    check(wide == tjg::color::format(red, L"{}", 42));
    check(tjg::color::vformat(red, "{}", std::make_format_args(value)) ==
          "\x1b[31m42\x1b[0m");
  }
  tjg::color::detail::style_writer<char> plain;
  tjg::color::detail::style_writer<wchar_t> wide_plain;
  const auto select_plain = tjg::color::scoped_style_writer{plain};
  const auto select_wide_plain = tjg::color::scoped_style_writer{wide_plain};
  std::ostringstream stream;
  tjg::color::println(stream, red, "{}", value);
  check(stream.str() == "42\n");
  std::wostringstream wide_stream;
  wide_stream << tjg::color::format(red, L"{}", value);
  check(wide_stream.str() == L"42");
  stream.str("");
  stream << hello;
  check(stream.str() == "hello");
  auto file = std::tmpfile();
  check(file);
  tjg::color::println(file, red, "{}", value);
  tjg::color::print(file, "{}{}{}{}", bold, hello,
                    tjg::color::bold("x"),
                    tjg::color::wrapped(tjg::color::bold("y")));
  std::rewind(file);
  char bytes[64]{};
  const auto count = std::fread(bytes, 1, sizeof(bytes), file);
  check(std::string(bytes, count) == "42\nhelloxy");
  std::fclose(file);
  try {
    (void)tjg::color::vformat(red, "{", std::make_format_args());
    return 1;
  } catch (const std::format_error&) {
    check(tjg::color::detail::get_style_writer<char>().style() == tjg::color::text_style{});
  }
  const auto utf8 = tjg::color::styled_text{"a\xe7\x95\x8c"};
  check(std::format("{:.2}", utf8) == "a");
}
