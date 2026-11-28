/// @file
/// Formatting for `text_style`.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/text_style.hpp>
#include "colors-format.hpp"
#include "emphasis-format.hpp"
#include "format-support.hpp"
#include "sgr-support.hpp"
#include <tjg/inline_buffer.hpp>
#include "error-support.hpp"
#include <tjg/utility.hpp>

#include <print>
#include <format>
#include <locale>
#include <string>
#include <string_view>

#include <algorithm>
#include <iterator>
#include <exception>
#include <concepts>
#include <type_traits>
#include <utility>

#include <cstdio>
#include <cstddef>

namespace tjg::color::detail {

[[nodiscard]] auto get_style_state() noexcept -> text_style&;
[[nodiscard]] auto get_sgr_enable()  noexcept -> bool&;
[[nodiscard]] auto get_force_tty()   noexcept -> bool&;

[[nodiscard]] inline bool sgr_enabled() noexcept { return get_sgr_enable(); }

inline
void enable_sgr(bool enable = true) noexcept { get_sgr_enable() = enable; }

inline
void force_tty(bool force = true) noexcept { get_force_tty() = force; }

class style_scope {
  text_style& _state;
  const text_style _saved;

 public:
  style_scope() noexcept : _state{get_style_state()}, _saved{_state} {}

  // Restore shared state on exceptions; partial output may remain.
  ~style_scope() { _state = _saved; }

  style_scope(const style_scope&) = delete;
  void operator=(const style_scope&) = delete;
}; // style_scope

template<std::output_iterator<char> OutputIt> inline
auto write_reset(OutputIt out) -> OutputIt
{ return detail::write_ascii(std::move(out), tjg::color::sgr_reset()); }

template<std::output_iterator<char> OutputIt> inline
auto write_debug_value(OutputIt out, const text_style& value) -> OutputIt {
  if (value.empty()) {
    *out++ = '{';
    *out++ = '}';
    return out;
  }
  if (value.is_absolute()) *out++ = '=';
  if (value.emph() != emphasis::none)
    out = tjg::color::write_debug_value(std::move(out), value.emph());
  if (!value.has_fg() && !value.has_bg()) return out;
  if (value.is_absolute() || value.emph() != emphasis::none) *out++ = ' ';
  if (value.has_fg()) out = tjg::color::write_value(std::move(out), value.fg());
  if (value.has_bg()) {
    *out++ = '/';
    out = tjg::color::write_value(std::move(out), value.bg());
  }
  return out;
} // write_debug_value text_style

class sgr_enable_scope {
  bool& _enable;
  const bool _save;

public:
  explicit sgr_enable_scope(bool enable) noexcept
    : _enable{get_sgr_enable()}, _save{_enable} { _enable = enable && _enable; }
  ~sgr_enable_scope() { _enable = _save; }

  sgr_enable_scope(const sgr_enable_scope&) = delete;
  void operator=(const sgr_enable_scope&) = delete;
}; // sgr_enable_scope

} // tjg::color::detail

namespace std {

template<tjg::CharType Char>
struct formatter<tjg::color::text_style, Char>
  : tjg::color::detail::standard_value_specs<Char>
{
  template<typename FormatContext>
  auto format(const tjg::color::text_style& value, FormatContext& ctx) const
    -> decltype(ctx.out())
  {
    if (this->debug_format()) {
      auto buffer = tjg::basic_inline_buffer<Char>{};
      (void) tjg::color::detail::write_debug_value(
                                            std::back_inserter(buffer), value);
      return this->write(buffer.view(), ctx);
    }

    if (value.empty() || !tjg::color::detail::sgr_enabled())
      return ctx.out();

    auto sgr = tjg::color::detail::sgr_buffer{};
    tjg::color::detail::append_sgr(sgr, value);
    return std::copy(sgr.begin(), sgr.end(), ctx.out());
  }
}; // text_style formatter

} // std

namespace tjg::color {

namespace detail {

template<typename Fn>
    requires requires(Fn& writer, const char* data, std::size_t size) {
      writer(data, size);
    }
class sgr_scope {
  Fn _writer;
  text_style& _state;
  const text_style _saved;
  bool _enabled = false;
  int _exceptions = std::uncaught_exceptions();
  sgr_buffer _sgr;
  bool _finished = false;

  void transition(text_style target) {
    if (_enabled) {
      _sgr.clear();
      append_sgr_transition(_sgr, target, _state);
      if (!_sgr.empty()) _writer(_sgr.data(), _sgr.size());
    }
    _state = target.absolute(false);
  }

 public:
  sgr_scope(Fn writer_, text_style style)
    : _writer{std::move(writer_)}
    , _state{get_style_state()}
    , _saved{_state}
    , _enabled{sgr_enabled()}
  {
    if (!style.is_absolute()) style.underlay(_saved);
    transition(style);
  }

  void finish() {
    transition(_saved);
    _finished = true;
  }

  ~sgr_scope() {
    if (_finished) return;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
#endif
      // A throwing nested formatter may have emitted SGR before restoring its
      // logical state. Rebuild the entry style when unwinding in that case.
      transition(text_style{_saved}.absolute(
          std::uncaught_exceptions() > _exceptions));
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    } catch (...) {
      // Closing SGR is best effort.
    }
#endif
    _state = _saved;
  }

  sgr_scope(const sgr_scope&) = delete;
  void operator=(const sgr_scope&) = delete;
}; // sgr_scope

#define TJG_SGR_SCOPE(writer, style) \
  TJG_ASSERT(detail::get_style_state().empty(), " non-default style state"); \
  auto scope = detail::sgr_scope{writer, style}

template<CharType Char>
using format_context =
    std::conditional_t<std::same_as<Char, char>, std::format_context,
                                                 std::wformat_context>;
template<CharType Char>
using format_args = std::basic_format_args<format_context<Char>>;

template<CharType Char, std::output_iterator<Char> OutputIt>
auto vformat_to(OutputIt out, const text_style& style,
                std::basic_string_view<Char> fmt, format_args<Char> args,
                const std::locale* locale = nullptr)
  -> OutputIt
{
  bool can_write = true;

  auto writer = [&](const char* data, std::size_t size) {
    if (!can_write) return;
    can_write = false;
    for (std::size_t i = 0; i < size; ++i)
      *out++ = static_cast<Char>(data[i]);
    can_write = true;
  }; // writer

  TJG_SGR_SCOPE(writer, style);

  can_write = false;
  if (locale)
    out = std::vformat_to(std::move(out), *locale, fmt, args);
  else
    out = std::vformat_to(std::move(out), fmt, args);
  can_write = true;

  scope.finish();
  return out;
}  // vformat_to

} // detail

/**
 * The colored analog of
 * [std::vformat_to()](https://en.cppreference.com/w/cpp/utility/format/vformat_to.html).
 *
 * Writes the formatted text with `style` and then restores the enclosing
 * style in the output.
 */
template<std::output_iterator<const char&> OutputIt>
auto vformat_to(OutputIt out, const text_style& style,
                std::string_view fmt, std::format_args args)
  -> OutputIt
{ return detail::vformat_to(std::move(out), style, fmt, args); }

template<std::output_iterator<const wchar_t&> OutputIt>
auto vformat_to(OutputIt out, const text_style& style,
                std::wstring_view fmt, std::wformat_args args)
  -> OutputIt
{ return detail::vformat_to(std::move(out), style, fmt, args); }

template<std::output_iterator<const char&> OutputIt>
auto vformat_to(OutputIt out, const std::locale& loc, const text_style& style,
                std::string_view fmt, std::format_args args)
  -> OutputIt
{ return detail::vformat_to(std::move(out), style, fmt, args, &loc); }

template<std::output_iterator<const wchar_t&> OutputIt>
auto vformat_to(OutputIt out, const std::locale& loc, const text_style& style,
                std::wstring_view fmt, std::wformat_args args)
  -> OutputIt
{ return detail::vformat_to(std::move(out), style, fmt, args, &loc); }

namespace detail {

[[nodiscard]] auto is_tty(FILE* fp) noexcept -> bool;

void write_file(FILE* fp, const char* data, std::size_t size);

} // detail

/**
 * The colored analog of
 * [std::vprint_nonunicode()](https://en.cppreference.com/w/cpp/io/vprint_nonunicode.html).
 *
 * Prints the formatted text with `style`, then restores the enclosing style.
 */
void vprint_nonunicode(FILE* fp, std::string_view fmt, std::format_args args);

/// Prints a styled message to stdout without Unicode-specific handling.
inline void vprint_nonunicode(std::string_view fmt, std::format_args args)
{ tjg::color::vprint_nonunicode(stdout, fmt, args); }

/// Prints a styled message using the standard Unicode output path.
void vprint_unicode(FILE* fp, std::string_view fmt, std::format_args args);

/// Prints a styled message to stdout using the standard Unicode output path.
inline void vprint_unicode(std::string_view fmt, std::format_args args)
{ tjg::color::vprint_unicode(stdout, fmt, args); }

/**
 * The colored analog of
 * [std::vprint_nonunicode()](https://en.cppreference.com/w/cpp/io/vprint_nonunicode.html).
 *
 * Prints the formatted text with `style`, then restores the enclosing style.
 */
void vprint_nonunicode(FILE* fp, const text_style& style,
                       std::string_view fmt, std::format_args args);

/// Prints a styled message to stdout without Unicode-specific handling.
inline void vprint_nonunicode(const text_style& style,
                              std::string_view fmt, std::format_args args)
{ vprint_nonunicode(stdout, style, fmt, args); }

/// Prints a styled message using the standard Unicode output path.
void vprint_unicode(FILE* fp, const text_style& style,
                    std::string_view fmt, std::format_args args);

/// Prints a styled message to stdout using the standard Unicode output path.
inline void vprint_unicode(const text_style& style,
                           std::string_view fmt, std::format_args args)
{ vprint_unicode(stdout, style, fmt, args); }

/**
 * The colored analog of
 * [std::print()](https://en.cppreference.com/w/cpp/io/print.html).
 *
 * that restores the enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::print(stderr, "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void print(FILE* fp, std::format_string<T...> fmt, T&&... args) {
  auto guard = detail::sgr_enable_scope{detail::is_tty(fp)};
  auto scope = detail::style_scope{};
  std::print(fp, fmt, std::forward<T>(args)...);
}

template<typename... T>
void print(std::format_string<T...> fmt, T&&... args)
{ tjg::color::print(stdout, fmt, std::forward<T>(args)...); }

/**
 * The colored analog of
 * [std::print(ln)](https://en.cppreference.com/w/cpp/io/println.html).
 *
 * that restores the enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::println(stderr, "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void println(FILE* fp, std::format_string<T...> fmt, T&&... args) {
  auto guard = detail::sgr_enable_scope{detail::is_tty(fp)};
  auto scope = detail::style_scope{};
  std::println(fp, fmt, std::forward<T>(args)...);
}

template<typename... T>
void println(std::format_string<T...> fmt, T&&... args)
{ tjg::color::println(stdout, fmt, std::forward<T>(args)...); }

inline void println(FILE* fp = stdout) {
  auto guard = detail::sgr_enable_scope{detail::is_tty(fp)};
  auto scope = detail::style_scope{};
  std::println(fp);
}

/**
 * The colored analog of
 * [std::print()](https://en.cppreference.com/w/cpp/io/print.html).
 *
 * Prints the formatted text with `style`, then restores the enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::print(stderr, tjg::color::bold().fg(tjg::color::rgb::red),
 *                "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void print(FILE* fp, const text_style& style,
           std::format_string<T...> fmt, T&&... args)
{
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  auto guard = detail::sgr_enable_scope{detail::is_tty(fp)};
  TJG_SGR_SCOPE(writer, style);
  std::print(fp, fmt, std::forward<T>(args)...);
}

/**
 * The colored analog of
 * [std::print()](https://en.cppreference.com/w/cpp/io/print.html).
 *
 * Prints the formatted text with `style`, then restores the enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::print(tjg::color::bold().fg(tjg::color::rgb::red),
 *                "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void print(const text_style& style, std::format_string<T...> fmt, T&&... args)
{ print(stdout, style, fmt, std::forward<T>(args)...); }

/**
 * The colored analog of
 * [std::println()](https://en.cppreference.com/w/cpp/io/println.html).
 *
 * Prints the formatted text and a newline with `style`, then restores the
 * enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::println(stderr, tjg::color::bold().fg(tjg::color::rgb::red),
 *                  "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void println(FILE* fp, const text_style& style,
             std::format_string<T...> fmt, T&&... args)
{
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  auto guard = detail::sgr_enable_scope{detail::is_tty(fp)};
  TJG_SGR_SCOPE(writer, style);
  std::println(fp, fmt, std::forward<T>(args)...);
}

/**
 * The colored analog of
 * [std::println()](https://en.cppreference.com/w/cpp/io/println.html).
 *
 * Prints the formatted text and a newline with `style`, then restores the
 * enclosing style.
 *
 * **Example**:
 *
 *     tjg::color::println(tjg::color::bold().fg(tjg::color::rgb::red),
 *                  "Elapsed time: {0:.2f} seconds", 1.23);
 */
template<typename... T>
void println(const text_style& style, std::format_string<T...> fmt, T&&... args)
{ println(stdout, style, fmt, std::forward<T>(args)...); }

/**
 * The colored analog of
 * [std::vformat()](https://en.cppreference.com/w/cpp/utility/format/vformat.html).
 *
 * Returns the formatted text with SGR sequences to apply `style` and restore
 * the enclosing style after the text.
 */
auto vformat(const text_style& style,
             std::string_view fmt, std::format_args args)
  -> std::string;

/**
 * The colored analog of
 * [std::format()](https://en.cppreference.com/w/cpp/utility/format/format.html).
 *
 * Returns the formatted text with SGR sequences to apply `style` and restore
 * the enclosing style after the text.
 *
 * **Example**:
 *
 * ```
 * #include <tjg/color.h>
 * std::string message = tjg::color::format(tjg::color::bold().fg(tjg::color::rgb::red),
 *                                   "The answer is {}", 42);
 * ```
 */
template<typename... T>
auto format(const text_style& style, std::format_string<T...> fmt, T&&... args)
  -> std::string
{ return vformat(style, fmt.get(), std::make_format_args(args...)); }

/**
 * The colored analog of
 * [std::format_to()](https://en.cppreference.com/w/cpp/utility/format/format_to.html).
 *
 * Writes the formatted text with `style` and then restores the enclosing
 * style in the output.
 *
 * **Example**:
 *
 *     std::vector<char> out;
 *     tjg::color::format_to(std::back_inserter(out),
 *                    tjg::color::bold().fg(tjg::color::rgb::red), "{}", 42);
 */
template<std::output_iterator<const char&> OutputIt, typename... T>
auto format_to(OutputIt out, const text_style& style,
               std::format_string<T...> fmt, T&&... args)
  -> OutputIt
{
  return vformat_to(std::move(out), style, fmt.get(),
                    std::make_format_args(args...));
}

auto vformat(const text_style& style,
             std::wstring_view pattern, std::wformat_args args)
  -> std::wstring;

template<typename... T>
auto format(const text_style& style,
            std::wformat_string<T...> pattern, T&&... args)
  -> std::wstring
{ return vformat(style, pattern.get(), std::make_wformat_args(args...)); }

template<std::output_iterator<const wchar_t&> OutputIt, typename... T>
auto format_to(OutputIt out, const text_style& style,
               std::wformat_string<T...> pattern, T&&... args)
  -> OutputIt
{
  return vformat_to(std::move(out), style, pattern.get(),
                    std::make_wformat_args(args...));
}

namespace detail {

template<typename T>
struct styled_arg {
  const T& value;
  const text_style& style;
  constexpr styled_arg(const T& v, const text_style& s) : value{v}, style{s} {}
};  // styled_arg

/// Formats a styled argument using the underlying type's format specifications.
template<typename T, CharType Char, typename Formatter>
struct basic_styled_arg_formatter : Formatter {
  template<typename FormatContext>
  auto format(const detail::styled_arg<T>& arg, FormatContext& ctx) const
    -> decltype(ctx.out())
  {
    auto out = ctx.out();
    auto can_write = true;

    auto writer = [&](const char* data, std::size_t size) {
      if (!can_write) return;
      can_write = false;
      for (auto i = std::size_t{0}; i < size; ++i)
        *out++ = static_cast<Char>(data[i]);
      can_write = true;
    }; // writer

    auto scope = sgr_scope{writer, arg.style};

    can_write = false;
    ctx.advance_to(std::move(out));
    out = Formatter::format(arg.value, ctx);
    can_write = true;

    scope.finish();
    return out;
  }
};  // basic_styled_arg_formatter

} // detail

/** Returns a formatting argument that applies text style `style` to `value`
 * using ANSI escape sequences. The underlying type's format specifications are
 * preserved, including width, alignment, and precision. Padding produced by the
 * underlying formatter is inside the styled span.
 *
 * Relative styles inherit the shared terminal state's missing colors
 * and combine emphasis. Absolute styles use terminal defaults for unspecified
 * components. After the value, including padding, the enclosing style is
 * restored.
 *
 * **Example**:
 *
 *     using namespace tjg::color;
 *     tjg::color::print(stdout, "Elapsed time: {:.2f} seconds",
 *                       styled(1.23, fg(rgb::green).bg(rgb::midnight_blue)));
 */
template<typename T>
constexpr auto styled(const T& value, const text_style& style)
  -> detail::styled_arg<std::remove_cvref_t<T>>
{ return detail::styled_arg<std::remove_cvref_t<T>>{value, style}; }

} // tjg::color

namespace std {

template<typename T, tjg::CharType Char>
  requires formattable<decay_t<const T>, Char>
struct formatter<tjg::color::detail::styled_arg<T>, Char>
  : tjg::color::detail::basic_styled_arg_formatter<
                                    T, Char, formatter<decay_t<const T>, Char>>
{};

} // std
