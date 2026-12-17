/// @file
/// Formatting for `text_style`.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/text_style.hpp>
#include "colors-format.hpp"
#include "emphasis-format.hpp"
#include "format-support.hpp"
#include "sgr-support.hpp"
#include "sgr_writer.hpp"
#include <tjg/inline_buffer.hpp>
#include "error-support.hpp"
#include <tjg/utility.hpp>
#include <tjg/print.hpp>

#include <print>
#include <format>
#include <iosfwd>
#include <locale>
#include <optional>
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

// A narrow destination may have an explicitly selected writer even when
// the formatting context is wide. Adapt that writer's UTF-8 transport.
class wide_print_writer : public style_writer<wchar_t> {
  style_writer<char>& _narrow;
  const text_style _saved;

  class buffer_output : public render_context<char> {
  public:
    std::string text;
    void write(std::string_view value, std::size_t count) override {
      for (std::size_t i = 0; i < count; ++i) text.append(value);
    }
  };

  template<typename Function>
  void emit(render_context<wchar_t>& output, Function function) const {
    buffer_output buffer;
    function(buffer);
    if (buffer.text.empty()) return;
    const std::u8string utf8{buffer.text.begin(), buffer.text.end()};
    const auto wide = tjg::utf_transcode<wchar_t>(utf8);
    output.write(wide);
  }

  void write_style(render_context<wchar_t>& output,
                   const text_style& style) const override {
    emit(output, [&](auto& sink) { _narrow.write(sink, style); });
  }

  void transition_style(render_context<wchar_t>& output,
                        const text_style& style) const override {
    emit(output, [&](auto& sink) { _narrow.flush(sink, style); });
  }

  void write_text(render_context<wchar_t>& output, std::wstring_view text,
                  std::size_t count) const override {
    const auto native = tjg::detail::native_format_text<char>(text);
    emit(output, [&](auto& sink) { _narrow.write(sink, this->style(), native, count); });
  }

public:
  explicit wide_print_writer(style_writer<char>& narrow)
    : _narrow{narrow}, _saved{narrow.style()} { reset(_saved); }
  ~wide_print_writer() override { _narrow.reset(_saved); }
};

// Preserve an explicit selection. For the default SGR writer, use plain
// output for the duration of a print call to a non-terminal.
class print_writer_scope {
  std::lock_guard<std::recursive_mutex> _lock{style_writer_mutex()};
  std::optional<scoped_style_writer<char>> _selection;
  std::optional<wide_print_writer> _wide_bridge;
  std::optional<scoped_style_writer<wchar_t>> _wide_selection;

public:
  explicit print_writer_scope(FILE* fp, bool wide = false);
  explicit print_writer_scope(std::ostream& os, bool wide = false);
};

template<StyledChar Char>
class encoded_print_scope {
  using Native = tjg::detail::native_format_char<Char>;
  print_writer_scope _selection;
  style_writer<Native>& _writer = get_style_writer<Native>();
  const text_style _saved = _writer.style();

public:
  template<typename Destination>
  explicit encoded_print_scope(Destination& dest)
    : _selection{dest, std::same_as<Native, wchar_t>} {}
  ~encoded_print_scope() { _writer.reset(_saved); }
};

template<CharType Char>
class reset_style_scope {
  style_writer<Char>& _writer = get_style_writer<Char>();
  const int _exceptions = std::uncaught_exceptions();

public:
  reset_style_scope() noexcept {
    TJG_ASSERT(_writer.style().empty(), "non-default style on entry");
  }

  ~reset_style_scope() {
    if (std::uncaught_exceptions() == _exceptions) {
      TJG_ASSERT(_writer.style().empty(), "non-default style on exit");
    }
    _writer.reset();
  }

  reset_style_scope(const reset_style_scope&) = delete;
  void operator=(const reset_style_scope&) = delete;
};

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

    const auto lock = std::lock_guard{tjg::color::detail::style_writer_mutex()};
    auto out = tjg::color::detail::iterator_output<Char, decltype(ctx.out())>{
      ctx.out()};
    tjg::color::detail::get_style_writer<Char>().write(out, value);
    return std::move(out).take_iterator();
  }
}; // text_style formatter

} // std

namespace tjg::color {

namespace detail {

template<typename Fn, CharType Char = char>
class styled_output_scope : private render_context<Char> {
  Fn _writer;
  style_writer<Char>& _active;
  const text_style _saved;
  int _exceptions = std::uncaught_exceptions();
  bool _finished = false;

  void write(std::basic_string_view<Char> text, std::size_t count) override {
    for (std::size_t i = 0; i < count; ++i)
      _writer(text.data(), text.size());
  }

  void transition(text_style target) { _active.flush(*this, target); }

 public:
  styled_output_scope(Fn writer_, text_style style,
            style_writer<Char>& active = get_style_writer<Char>())
    : _writer{std::move(writer_)}
    , _active{active}
    , _saved{_active.style()}
  {
    style.underlay(_saved);
    transition(style);
  }

  styled_output_scope(Fn writer_,
                      style_writer<Char>& active = get_style_writer<Char>())
    : _writer{std::move(writer_)}
    , _active{active}
    , _saved{_active.style()}
  { }

  void finish() {
    transition(_saved);
    _finished = true;
  }

  ~styled_output_scope() {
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
  }

  styled_output_scope(const styled_output_scope&) = delete;
  void operator=(const styled_output_scope&) = delete;
}; // styled_output_scope

template<CharType Char>
using format_context =
    std::conditional_t<std::same_as<Char, char>, std::format_context,
                                                 std::wformat_context>;
template<CharType Char>
using format_args = std::basic_format_args<format_context<Char>>;

template<CharType Char, std::output_iterator<Char> OutputIt>
auto vformat_to(OutputIt out, text_style style,
                std::basic_string_view<Char> fmt, format_args<Char> args,
                const std::locale* locale = nullptr)
  -> OutputIt
{
  const auto lock = std::lock_guard{style_writer_mutex()};
  auto& writer = get_style_writer<Char>();
  const auto saved_style = writer.style();
  TJG_ASSERT(saved_style.empty(), " non-default style state");
  style.underlay(saved_style);
  writer.flush(out, style);

  if (locale)
    out = std::vformat_to(std::move(out), *locale, fmt, args);
  else
    out = std::vformat_to(std::move(out), fmt, args);

  writer.flush(out, saved_style);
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(FILE* fp, F&& fmt, T&&... args) {
  const auto writer_scope = detail::print_writer_scope{fp};
  const auto scope = detail::reset_style_scope<char>{};
  std::print(fp, fmt, std::forward<T>(args)...);
}

template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(F&& fmt, T&&... args)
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(FILE* fp, F&& fmt, T&&... args) {
  const auto writer_scope = detail::print_writer_scope{fp};
  const auto scope = detail::reset_style_scope<char>{};
  std::println(fp, fmt, std::forward<T>(args)...);
}

template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(F&& fmt, T&&... args)
{ tjg::color::println(stdout, fmt, std::forward<T>(args)...); }

inline void println(FILE* fp = stdout) {
  const auto writer_scope = detail::print_writer_scope{fp};
  const auto scope = detail::reset_style_scope<char>{};
  tjg::println(fp);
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(FILE* fp, const text_style& style,
           F&& fmt, T&&... args)
{
  const auto writer_scope = detail::print_writer_scope{fp};
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::print(fp, fmt, std::forward<T>(args)...);
  scope.finish();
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void print(const text_style& style, F&& fmt, T&&... args)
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(FILE* fp, const text_style& style,
             F&& fmt, T&&... args)
{
  const auto writer_scope = detail::print_writer_scope{fp};
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::println(fp, fmt, std::forward<T>(args)...);
  scope.finish();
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
void println(const text_style& style, F&& fmt, T&&... args)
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
template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
auto format(const text_style& style, F&& fmt, T&&... args)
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
template<std::output_iterator<const char&> OutputIt, typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::format_string<T...>>
auto format_to(OutputIt out, const text_style& style,
               F&& fmt, T&&... args)
  -> OutputIt
{
  return vformat_to(std::move(out), style, fmt.get(),
                    std::make_format_args(args...));
}

auto vformat(const text_style& style,
             std::wstring_view pattern, std::wformat_args args)
  -> std::wstring;

template<typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::wformat_string<T...>>
auto format(const text_style& style,
            F&& pattern, T&&... args)
  -> std::wstring
{ return vformat(style, pattern.get(), std::make_wformat_args(args...)); }

template<std::output_iterator<const wchar_t&> OutputIt, typename F, typename... T>
  requires std::same_as<std::remove_cvref_t<F>, std::wformat_string<T...>>
auto format_to(OutputIt out, const text_style& style,
               F&& pattern, T&&... args)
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

template<typename T, StyledChar To>
struct encoded_styled_arg {
  tjg::detail::adapted_format_arg<To, const T&> value;
  const text_style& style;
};

/// Formats a styled argument using the underlying type's format specifications.
template<typename T, CharType Char, typename Formatter>
struct basic_styled_arg_formatter : Formatter {
  template<typename FormatContext>
  auto format(const detail::styled_arg<T>& arg, FormatContext& ctx) const
    -> decltype(ctx.out())
  {
    const auto lock = std::lock_guard{style_writer_mutex()};
    auto& writer = get_style_writer<Char>();
    const auto saved_style = writer.style();
    auto effective = arg.style;
    effective.underlay(saved_style);

    auto out = ctx.out();
    writer.flush(out, effective);
    ctx.advance_to(std::move(out));
    out = Formatter::format(arg.value, ctx);
    writer.flush(out, saved_style);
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

namespace tjg::detail {

template<StyledChar To>
struct print_scope_for<To, color::text_style> {
  using type = color::detail::encoded_print_scope<To>;
};

template<StyledChar To, typename T>
struct format_arg_adapter<To, color::detail::styled_arg<T>> {
  static auto adapt(const color::detail::styled_arg<T>& arg) {
    return color::detail::encoded_styled_arg<T, To>{
      format_arg<To>(arg.value), arg.style};
  }
};

template<StyledChar To, typename T>
struct print_scope_for<To, color::detail::styled_arg<T>> {
  using type = color::detail::encoded_print_scope<To>;
};

} // namespace tjg::detail

namespace std {

template<typename T, tjg::StyledChar To>
struct formatter<tjg::color::detail::encoded_styled_arg<T, To>,
                 tjg::detail::native_format_char<To>>
  : formatter<remove_cvref_t<tjg::detail::adapted_format_arg<To, const T&>>,
              tjg::detail::native_format_char<To>>
{
  using Native = tjg::detail::native_format_char<To>;
  using Base = formatter<
    remove_cvref_t<tjg::detail::adapted_format_arg<To, const T&>>, Native>;

  template<typename Context>
  auto format(const tjg::color::detail::encoded_styled_arg<T, To>& arg,
              Context& ctx) const {
    const auto lock = std::lock_guard{tjg::color::detail::style_writer_mutex()};
    auto& writer = tjg::color::detail::get_style_writer<Native>();
    const auto saved = writer.style();
    auto effective = arg.style;
    effective.underlay(saved);
    auto out = ctx.out();
    writer.flush(out, effective);
    ctx.advance_to(std::move(out));
    out = Base::format(arg.value, ctx);
    writer.flush(out, saved);
    return out;
  }
};

template<typename T, tjg::CharType Char>
  requires formattable<decay_t<const T>, Char>
struct formatter<tjg::color::detail::styled_arg<T>, Char>
  : tjg::color::detail::basic_styled_arg_formatter<
                                    T, Char, formatter<decay_t<const T>, Char>>
{};

} // std
