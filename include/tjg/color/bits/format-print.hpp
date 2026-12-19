/// @file
/// Color formatting and printing using the encoding-aware TJG APIs.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/print.hpp>
#include "styled_text-format.hpp"
#include "text_style-format.hpp"

namespace tjg {

namespace color {

namespace detail {

template<StyledChar Char, typename... Args>
auto format_with_style(const text_style& style,
             tjg::basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                       Args&&... args)
  -> std::basic_string<Char>
{
  using Native = tjg::detail::native_format_char<Char>;
  const auto lock  = std::lock_guard{style_writer_mutex()};
  const auto reset = reset_style_scope<Native>{};
  std::basic_string<Char> result;
  auto emit = [&](const Native* data, std::size_t size) {
    result += tjg::detail::native_format_result<Char>(
                                    std::basic_string_view<Native>{data, size});
  }; // emit
  auto scope = styled_output_scope{emit, style, get_style_writer<Native>()};
  result += tjg::format(fmt, std::forward<Args>(args)...);
  scope.finish();
  return result;
} // format_with_style

inline void write_print_bytes(FILE* fp, std::string_view text)
{ write_file(fp, text.data(), text.size()); }

inline void write_print_bytes(std::ostream& os, std::string_view text) {
  if (!os.write(text.data(), static_cast<std::streamsize>(text.size())))
    tjg::detail::Throw(std::ios_base::failure{"writing styled output"});
}

template<typename Destination, StyledChar Char, typename... Args>
void vprint_with_style(Destination& dest, const text_style& style, bool newline,
                       std::basic_string_view<Char> fmt,
                       const tjg::detail::format_arg_store<Char, Args...>& args)
{
  using Native = tjg::detail::native_format_char<Char>;
  const auto writer_scope =
                        print_writer_scope{dest, std::same_as<Native, wchar_t>};
  const auto reset = reset_style_scope<Native>{};
  auto emit = [&](const Native* data, std::size_t size) {
    const std::basic_string_view<Native> native{data, size};
    if constexpr (std::same_as<Char, char>) {
      write_print_bytes(dest, tjg::detail::native_format_result<char>(native));
    } else if constexpr (std::same_as<Native, char>) {
      write_print_bytes(dest, native);
    } else {
      write_print_bytes(dest, tjg::detail::native_format_text<char>(native));
    }
  }; // emit
  auto scope = styled_output_scope{emit, style, get_style_writer<Native>()};
  tjg::detail::vprint_impl(dest, newline, fmt, args);
  scope.finish();
} // vprint_with_style

template<typename Destination, StyledChar Char, typename... Args>
void print_with_style(Destination& dest, const text_style& style, bool newline,
              tjg::basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                      Args&&... args)
{
  vprint_with_style(dest, style, newline, fmt.get(),
                    tjg::make_format_args<Char>(args...));
}

} // detail

// The format string determines the result encoding.
#define TJG_COLOR_FORMAT(Char, FormatString) \
  template<typename... Args> \
  auto format(const text_style& style, tjg::FormatString<Args...> fmt, \
              Args&&... args) \
    -> std::basic_string<Char> \
  { \
    return detail::format_with_style(style, fmt, std::forward<Args>(args)...); \
  } \
  template<std::output_iterator<Char> OutputIt, typename... Args> \
  auto format_to(OutputIt out, const text_style& style, \
                 tjg::FormatString<Args...> fmt, \
                 Args&&... args) -> OutputIt \
  { \
    const auto result = tjg::color::format(style, fmt, std::forward<Args>(args)...); \
    return std::ranges::copy(result, std::move(out)).out; \
  }

TJG_COLOR_FORMAT(    char, format_string)
TJG_COLOR_FORMAT( wchar_t, wformat_string)
TJG_COLOR_FORMAT( char8_t, u8format_string)
TJG_COLOR_FORMAT(char16_t, u16format_string)
TJG_COLOR_FORMAT(char32_t, u32format_string)

#undef TJG_COLOR_FORMAT

} // color

template<TextCodeUnit Char, typename... Args>
void vprint(FILE* fp, const color::text_style& style,
            std::type_identity_t<std::basic_string_view<Char>> fmt,
            const detail::format_arg_store<Char, Args...>& args)
{ color::detail::vprint_with_style(fp, style, false, fmt, args); }

template<TextCodeUnit Char, typename... Args>
void vprint(const color::text_style& style,
            std::type_identity_t<std::basic_string_view<Char>> fmt,
            const detail::format_arg_store<Char, Args...>& args)
{ tjg::vprint(stdout, style, fmt, args); }

template<TextCodeUnit Char, typename... Args>
void vprint(std::ostream& os, const color::text_style& style,
            std::type_identity_t<std::basic_string_view<Char>> fmt,
            const detail::format_arg_store<Char, Args...>& args)
{ color::detail::vprint_with_style(os, style, false, fmt, args); }

// Style overloads complement the plain print and println overloads.
#define TJG_STYLED_PRINT(FormatString) \
  template<typename... Args> \
  void print(FILE* fp, const color::text_style& style, \
             FormatString<Args...> fmt, Args&&... args) \
  { \
    color::detail::print_with_style(fp, style, false, fmt, \
                                    std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(const color::text_style& style, \
             FormatString<Args...> fmt, Args&&... args) \
  { tjg::print(stdout, style, fmt, std::forward<Args>(args)...); } \
  template<typename... Args> \
  void print(std::ostream& os, const color::text_style& style, \
             FormatString<Args...> fmt, Args&&... args) \
  { \
    color::detail::print_with_style(os, style, false, \
                                    fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(FILE* fp, const color::text_style& style, \
               FormatString<Args...> fmt, Args&&... args) \
  { \
    color::detail::print_with_style(fp, style, true, \
                                    fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(const color::text_style& style, \
               FormatString<Args...> fmt, Args&&... args) \
  { tjg::println(stdout, style, fmt, std::forward<Args>(args)...); } \
  template<typename... Args> \
  void println(std::ostream& os, const color::text_style& style, \
               FormatString<Args...> fmt, Args&&... args) \
  { \
    color::detail::print_with_style(os, style, true, \
                                    fmt, std::forward<Args>(args)...); \
  }

TJG_STYLED_PRINT(   format_string)
TJG_STYLED_PRINT(  wformat_string)
TJG_STYLED_PRINT( u8format_string)
TJG_STYLED_PRINT(u16format_string)
TJG_STYLED_PRINT(u32format_string)

#undef TJG_STYLED_PRINT

#define TJG_STD_STYLED_PRINT(Name, Newline) \
  template<typename F, typename... Args> \
    requires std::same_as<std::remove_cvref_t<F>, std::format_string<Args...>> \
  void Name(FILE* fp, const color::text_style& style, F&& fmt, Args&&... args) { \
    color::detail::vprint_with_style(fp, style, Newline, fmt.get(), \
                                   tjg::make_format_args(args...)); \
  } \
  template<typename F, typename... Args> \
    requires std::same_as<std::remove_cvref_t<F>, std::format_string<Args...>> \
  void Name(const color::text_style& style, F&& fmt, Args&&... args) { \
    tjg::Name(stdout, style, fmt, std::forward<Args>(args)...); \
  } \
  template<typename F, typename... Args> \
    requires std::same_as<std::remove_cvref_t<F>, std::format_string<Args...>> \
  void Name(std::ostream& os, const color::text_style& style, \
            F&& fmt, Args&&... args) \
  { \
    color::detail::vprint_with_style(os, style, Newline, fmt.get(), \
                                     tjg::make_format_args(args...)); \
  }

TJG_STD_STYLED_PRINT(print,  false)
TJG_STD_STYLED_PRINT(println, true)

#undef TJG_STD_STYLED_PRINT

} // tjg
