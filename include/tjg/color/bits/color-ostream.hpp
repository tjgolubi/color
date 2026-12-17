/// @file
/// Styled std::ostream output
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include "styled_text-format.hpp"
#include "text_style-format.hpp"
#include "colors-format.hpp"
#include "emphasis-format.hpp"
#include "sgr-support.hpp"
#include <tjg/inline_buffer.hpp>
#include <tjg/utility.hpp>

#include <ostream>
#include <string_view>
#include <iterator>
#include <concepts>
#include <type_traits>
#include <utility>

namespace tjg::color {

namespace detail {

template<CharType Char>
void write_stream(std::basic_ostream<Char>& os, const Char* data,
                  std::size_t size) {
  if (!os.write(data, static_cast<std::streamsize>(size)))
    TJG_THROW(std::ios_base::failure{"writing styled output"});
}

} // detail

/**
 * Inserts color values and emphasis using their value notation.
 * Emphasis names are enclosed in braces; empty emphasis displays `{}`.
 * Width, fill, and alignment apply as for ordinary string insertion.
 */
template<CharType Char, typename T>
  requires (Color<T>
            || std::same_as<std::remove_cvref_t<T>, color_t>
            || std::same_as<std::remove_cvref_t<T>, no_color_t>
            || std::same_as<std::remove_cvref_t<T>, emphasis>)
        && requires(char* out, const T& value)
           { (void) tjg::color::write_value(out, value); }
auto operator<<(std::basic_ostream<Char>& os, const T& value)
  -> std::basic_ostream<Char>&
{
  auto buf = basic_inline_buffer<Char>{};
  (void) write_value(std::back_inserter(buf), value);
  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  return os << buf.view();
}

/**
 * Writes a standalone style through the selected writer. With SGR, an empty
 * style writes a reset. Pending stream formatting settings are preserved.
 */
template<CharType Char>
auto operator<<(std::basic_ostream<Char>& os, const text_style& style)
  -> std::basic_ostream<Char>&
{
  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  class stream_output : public detail::render_context<Char> {
    std::basic_ostream<Char>& _stream;

  public:
    explicit stream_output(std::basic_ostream<Char>& stream) : _stream{stream} {}

    void write(std::basic_string_view<Char> text, std::size_t count) override {
      for (std::size_t i = 0; i < count; ++i)
        detail::write_stream(_stream, text.data(), text.size());
    }
  } out{os};
  detail::get_style_writer<Char>().write(
      out, style.empty() ? absolute(style) : style);
  return os;
}

namespace detail {

template<typename T, CharType Char>
auto operator<<(std::basic_ostream<Char>& os, const styled_arg<T>& arg)
  -> std::basic_ostream<Char>&
{
  const auto lock = std::lock_guard{style_writer_mutex()};
  if (arg.style.empty())
    return os << arg.value;

  auto writer = [&os](const Char* data, std::size_t size)
    { write_stream(os, data, size); };
  auto scope = styled_output_scope{writer, arg.style, get_style_writer<Char>()};
  os << arg.value;
  scope.finish();
  return os;
} // << styled_arg

/// Inserts wrapped lines, consuming the stream's field width.
auto operator<<(std::ostream&  os, const wrapped_arg<char   >& arg)
  -> std::ostream&;
auto operator<<(std::ostream& os, const wrapped_arg<char8_t>& arg)
  -> std::ostream&;
auto operator<<(std::wostream& os, const wrapped_arg<wchar_t>& arg)
  -> std::wostream&;
auto operator<<(std::wostream& os, const wrapped_arg<char16_t>& arg)
  -> std::wostream&;
auto operator<<(std::wostream& os, const wrapped_arg<char32_t>& arg)
  -> std::wostream&;

} // detail

/**
 * Prints styled text using the standard non-Unicode stream output path.
 * Restores the enclosing style after the formatted text.
 */
void vprint_nonunicode(std::ostream& os, const text_style& style,
                              std::string_view fmt, std::format_args args);

/// Prints styled text using the standard Unicode stream output path.
/// Restores the enclosing style after the formatted text.
void vprint_unicode(std::ostream& os, const text_style& style,
                           std::string_view fmt, std::format_args args);

/**
 * Prints formatted text to `os` using `style`, then restores the enclosing
 * style.
 *
 * **Example**:
 *
 *     tjg::color::print(os, tjg::color::text_style{tjg::color::emphasis::bold}, "Result: {}", 42);
 */
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(std::ostream& os, const text_style& style,
           F&& fmt, T&&... args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  auto writer = [&](const char* data, std::size_t size)
    { detail::write_stream(os, data, size); };
  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::print(os, fmt, std::forward<T>(args)...);
  scope.finish();
}

template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(std::ostream& os, F&& fmt, T&&... args) {
  const auto writer_scope = detail::print_writer_scope{os};
  const auto scope = detail::reset_style_scope<char>{};
  std::print(os, fmt, std::forward<T>(args)...);
}

/**
 * Prints formatted text to `os` using `style`, then restores the enclosing
 * style.
 */
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(std::ostream& os, const text_style& style,
             F&& fmt, T&&... args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  auto writer = [&](const char* data, std::size_t size)
    { detail::write_stream(os, data, size); };
  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::println(os, fmt, std::forward<T>(args)...);
  scope.finish();
}

template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(std::ostream& os, F&& fmt, T&&... args) {
  const auto writer_scope = detail::print_writer_scope{os};
  const auto scope = detail::reset_style_scope<char>{};
  std::println(os, fmt, std::forward<T>(args)...);
}

/**
 * Inserts styled text using the formatter's ANSI rendering machinery.
 * Stream width, fill, and alignment control padding. Stream precision is
 * ignored, as for string insertion. Internal alignment behaves as right
 * alignment; only left places padding after text.
 * Field width is consumed; other stream settings are preserved.
 */
auto operator<<(std::ostream&  os, const styled_text&  value) -> std::ostream&;
auto operator<<(std::ostream& os, const u8styled_text& value) -> std::ostream&;
auto operator<<(std::wostream& os, const wstyled_text& value) -> std::wostream&;
auto operator<<(std::wostream& os, const u16styled_text& value) -> std::wostream&;
auto operator<<(std::wostream& os, const u32styled_text& value) -> std::wostream&;

template<CharType Char>
auto operator<<(std::basic_ostream<Char>& os,
                const basic_styled_text<Char>& value)
  -> std::basic_ostream<Char>&
{ return operator<<(os, value); }

} // tjg::color

#include "format-print.hpp"
