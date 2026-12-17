/// @file
/// Color formatting and printing using the encoding-aware TJG APIs.
#pragma once

#include <tjg/print.hpp>
#include "styled_text-format.hpp"
#include "text_style-format.hpp"

namespace tjg::color::detail {

template<StyledChar Char, typename... Args>
auto format_with_style(const text_style& style,
                       tjg::basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                       Args&&... args) -> std::basic_string<Char>
{
  using Native = tjg::detail::native_format_char<Char>;
  const auto lock = std::lock_guard{style_writer_mutex()};
  const auto reset = reset_style_scope<Native>{};
  std::basic_string<Char> result;
  auto emit = [&](const Native* data, std::size_t size) {
    result += tjg::detail::native_format_result<Char>(
      std::basic_string_view<Native>{data, size});
  };
  auto scope = styled_output_scope{emit, style, get_style_writer<Native>()};
  result += tjg::format(fmt, std::forward<Args>(args)...);
  scope.finish();
  return result;
}

inline void write_print_bytes(FILE* fp, std::string_view text) {
  write_file(fp, text.data(), text.size());
}

inline void write_print_bytes(std::ostream& os, std::string_view text) {
  if (!os.write(text.data(), static_cast<std::streamsize>(text.size())))
    TJG_THROW(std::ios_base::failure{"writing styled output"});
}

template<typename Destination, StyledChar Char, typename... Args>
void print_with_style(Destination&& dest, const text_style* style, bool newline,
                      tjg::basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                      Args&&... args)
{
  using Native = tjg::detail::native_format_char<Char>;
  const auto writer_scope = print_writer_scope{dest, std::same_as<Native, wchar_t>};
  const auto reset = reset_style_scope<Native>{};
  auto print_body = [&] {
    if (newline) tjg::println(dest, fmt, std::forward<Args>(args)...);
    else tjg::print(dest, fmt, std::forward<Args>(args)...);
  };
  if (!style) {
    print_body();
    return;
  }

  auto emit = [&](const Native* data, std::size_t size) {
    const std::basic_string_view<Native> native{data, size};
    if constexpr (std::same_as<Char, char>) {
      write_print_bytes(dest, tjg::detail::native_format_result<char>(native));
    } else if constexpr (std::same_as<Native, char>) {
      write_print_bytes(dest, native);
    } else {
      write_print_bytes(dest, tjg::detail::native_format_text<char>(native));
    }
  };
  auto scope = styled_output_scope{emit, *style, get_style_writer<Native>()};
  print_body();
  scope.finish();
}

} // namespace tjg::color::detail

namespace tjg::color {

// The format string determines the result encoding and, for narrow output
// destinations, the Latin-1 or UTF-8 printing path.
#define TJG_COLOR_FORMAT_PRINT(Char, FormatString) \
  template<typename... Args> \
  auto format(const text_style& style, tjg::FormatString<Args...> fmt, Args&&... args) \
    -> std::basic_string<Char> { \
    return detail::format_with_style(style, fmt, std::forward<Args>(args)...); \
  } \
  template<std::output_iterator<Char> OutputIt, typename... Args> \
  auto format_to(OutputIt out, const text_style& style, tjg::FormatString<Args...> fmt, \
                 Args&&... args) -> OutputIt { \
    const auto result = tjg::color::format(style, fmt, std::forward<Args>(args)...); \
    return std::ranges::copy(result, std::move(out)).out; \
  } \
  template<typename... Args> \
  void print(FILE* fp, tjg::FormatString<Args...> fmt, Args&&... args) { \
    detail::print_with_style(fp, nullptr, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(FILE* fp, const text_style& style, tjg::FormatString<Args...> fmt, \
             Args&&... args) { \
    detail::print_with_style(fp, &style, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(tjg::FormatString<Args...> fmt, Args&&... args) { \
    tjg::color::print(stdout, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(const text_style& style, tjg::FormatString<Args...> fmt, Args&&... args) { \
    tjg::color::print(stdout, style, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(std::ostream& os, tjg::FormatString<Args...> fmt, Args&&... args) { \
    detail::print_with_style(os, nullptr, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(std::ostream& os, const text_style& style, tjg::FormatString<Args...> fmt, \
             Args&&... args) { \
    detail::print_with_style(os, &style, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(FILE* fp, tjg::FormatString<Args...> fmt, Args&&... args) { \
    detail::print_with_style(fp, nullptr, true, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(FILE* fp, const text_style& style, tjg::FormatString<Args...> fmt, \
               Args&&... args) { \
    detail::print_with_style(fp, &style, true, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(tjg::FormatString<Args...> fmt, Args&&... args) { \
    tjg::color::println(stdout, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(const text_style& style, tjg::FormatString<Args...> fmt, Args&&... args) { \
    tjg::color::println(stdout, style, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(std::ostream& os, tjg::FormatString<Args...> fmt, Args&&... args) { \
    detail::print_with_style(os, nullptr, true, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(std::ostream& os, const text_style& style, tjg::FormatString<Args...> fmt, \
               Args&&... args) { \
    detail::print_with_style(os, &style, true, fmt, std::forward<Args>(args)...); \
  }

TJG_COLOR_FORMAT_PRINT(char, format_string)
TJG_COLOR_FORMAT_PRINT(wchar_t, wformat_string)
TJG_COLOR_FORMAT_PRINT(char8_t, u8format_string)
TJG_COLOR_FORMAT_PRINT(char16_t, u16format_string)
TJG_COLOR_FORMAT_PRINT(char32_t, u32format_string)

#undef TJG_COLOR_FORMAT_PRINT

inline void println(std::ostream& os) {
  const auto writer_scope = detail::print_writer_scope{os};
  const auto reset = detail::reset_style_scope<char>{};
  tjg::println(os);
}

} // namespace tjg::color
