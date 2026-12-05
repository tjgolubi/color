/// @file
/// Owned structured styled text formatting support.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/display_width.hpp>
#include <tjg/color/styled_text.hpp>
#include "format-support.hpp"
#include "sgr-support.hpp"
#include "text_style-format.hpp"
#include "unicode.hpp"

#include <algorithm>
#include <format>
#include <iterator>
#include <limits>
#include <string_view>
#include <utility>

#include <cstddef>

namespace tjg::color::detail {

template<StyledChar Char>
using styled_output_char = std::conditional_t<std::same_as<Char, char8_t>, char, Char>;

/**
 * Formats an owning styled-text tree using ordinary ANSI SGR sequences.
 * Relative nodes inherit their enclosing style; absolute nodes start from
 * terminal defaults. Debug presentation (`?`) displays stored node styles and
 * quoted leaf strings, indenting children by two spaces per level.
 */

template<StyledChar Char>
class styled_text_renderer {
  using OutChar = styled_output_char<Char>;

 private:
  const string_format_specs<OutChar> _specs;
  std::size_t _remaining = 0;
  bool _stopped = false;
  bool _has_text = false;

  void reset() noexcept {
    _remaining = _specs.precision;
    _stopped = _remaining == 0;
    _has_text = false;
  }

  template<std::output_iterator<OutChar> OutputIt>
  static auto transition(text_style& style, OutputIt out) -> OutputIt {
    auto& terminal = get_style_state();
    if (style == terminal)
      return out;
    if (sgr_enabled()) {
      auto sgr = sgr_buffer{};
      detail::append_sgr_transition(sgr, style, terminal);
      for (const auto ch : sgr.view())
        *out++ = static_cast<OutChar>(ch);
    }
    terminal = style.absolute(false);
    return out;
  } // transition

  template<std::output_iterator<OutChar> OutputIt>
  static auto write_debug(const basic_styled_text<Char>& node, OutputIt out,
                          std::size_t indent = 0)
    -> OutputIt
  {
    for (std::size_t i = 0; i < indent; ++i)
      *out++ = OutChar{' '};
    if (!node._style.empty()) {
      out = detail::write_debug_value(std::move(out), node._style);
      *out++ = OutChar{' '};
    }
    if (node._children.empty()) {
      const auto text = node._text
                            ? std::basic_string_view<Char>{*node._text}
                            : std::basic_string_view<Char>{};
      out = tjg::color::detail::unicode::quote_text(text, out);
      if (indent != 0) *out++ = OutChar{'\n'};
      return out;
    }
    *out++ = OutChar{'{'};
    *out++ = OutChar{'\n'};
    for (const auto& child : node._children)
      out = write_debug(child, out, indent + 2);
    for (std::size_t i = 0; i < indent; ++i)
      *out++ = OutChar{' '};
    *out++ = OutChar{'}'};
    *out++ = OutChar{'\n'};
    return out;
  } // write_debug

  struct styled_text_prefix {
    std::size_t size;
    std::size_t width;
  };

  auto take(std::basic_string_view<Char> text) noexcept -> styled_text_prefix {
    const auto prefix =
                    tjg::color::detail::text_prefix(text, _remaining);
    _remaining -= prefix.second;
    _has_text |= prefix.first != 0;
    _stopped = prefix.first < text.size();
    return {prefix.first, prefix.second};
  } // take

  auto measure(const basic_styled_text<Char>& node) noexcept -> std::size_t {
    if (node.empty() || _stopped)
      return 0;
    if (node._children.empty())
      return take(*(node._text)).width;
    auto width = std::size_t{0};
    for (const auto& child : node._children) {
      width += measure(child);
      if (_stopped) break;
    }
    return width;
  } // measure

  template<std::output_iterator<OutChar> OutputIt>
  auto write_node(const basic_styled_text<Char>& node,
                  const text_style& enclosing,
                  OutputIt out,
                  std::size_t left = 0, std::size_t right = 0,
                  std::size_t indent = 0)
    -> OutputIt
  {
    if ((node.empty() || _stopped) && left == 0 && right == 0 && indent == 0)
      return out;
    auto effective = node._style;
    if (!effective.is_absolute())
      effective.underlay(enclosing);
    if (indent != 0 || left != 0) {
      out = transition(effective, std::move(out));
      for (std::size_t i = 0; i < indent; ++i)
        *out++ = OutChar{' '};
      out = _specs.pad(std::move(out), left);
    }
    if (!node._children.empty()) {
      if (effective.is_absolute())
        out = transition(effective, std::move(out));
      for (const auto& child : node._children) {
        if (_stopped) break;
        out = write_node(child, effective, std::move(out));
      }
    } else if (!node.empty() && !_stopped) {
      const auto& text  = *node._text;
      const auto prefix = take(text);
      if (prefix.size != 0) {
        out = transition(effective, std::move(out));
        out = std::copy(text.data(), text.data() + prefix.size, std::move(out));
      }
    }
    if (right != 0) {
      out = transition(effective, std::move(out));
      out = _specs.pad(std::move(out), right);
    }
    return out;
  } // write_node

 public:
  explicit styled_text_renderer(const string_format_specs<OutChar>& specs) noexcept
    : _specs{specs} { }

  // Shared by the formatter and ostream bridge. Options are already resolved;
  // stream insertion never builds or parses a format-specification string.
  template<std::output_iterator<OutChar> OutputIt>
  auto format(const basic_styled_text<Char>& value, OutputIt out,
              std::size_t indent = 0) -> OutputIt
  {
    if (_specs.debug)
      return write_debug(value, std::move(out));

    auto padding = std::size_t{0};
    if ( _specs.width != 0
      || _specs.precision != std::numeric_limits<std::size_t>::max())
    {
      reset();
      const auto width = measure(value);
      if (_specs.width > width) padding = _specs.width - width;
      if (!_has_text && padding == 0)
        return out;
    }

    reset();
    const auto left = (_specs.alignment == '>')
                    ? padding : (_specs.alignment == '^')
                              ? (padding / 2) : 0;
    auto initial = get_style_state();
    auto scope = detail::style_scope{};
    out = write_node(value, initial, std::move(out), left, padding - left,
                     indent);
    return transition(initial, std::move(out));
  } // format

};  // styled_text_renderer

template<StyledChar Char>
struct standard_styled_text_formatter {
  using OutChar = styled_output_char<Char>;
  string_format_specs<OutChar> specs{};

  constexpr auto parse(std::basic_format_parse_context<OutChar>& ctx)
    -> decltype(ctx.begin())
  {
    const auto end = specs.parse(ctx);
    constexpr auto max_prec = std::numeric_limits<std::size_t>::max();
    if (specs.debug
      && (   specs.width     != 0 || specs.precision     != max_prec
          || specs.width_arg >= 0 || specs.precision_arg >= 0))
    {
      standard_format_error(
                "styled_text debug format does not accept width or precision");
    }
    return end;
  } // parse

  template<typename Context>
  auto format(const basic_styled_text<Char>& value, Context& ctx) const
    -> decltype(ctx.out())
  {
    auto renderer = styled_text_renderer<Char>{specs.resolve(ctx)};
    return renderer.format(value, ctx.out());
  } // format

}; // standard_styled_text_formatter

inline constexpr std::size_t default_wrap_width = 80;

template<StyledChar Char>
struct wrapped_arg {
  basic_styled_text<Char> text;
};

auto wrap_for_formatting(const styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<styled_text>;

auto wrap_for_formatting(const wstyled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<wstyled_text>;

auto wrap_for_formatting(const u8styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<u8styled_text>;

template<StyledChar Char, std::output_iterator<styled_output_char<Char>> OutputIt>
auto render_wrapped(const basic_styled_text<Char>& text, std::size_t width,
                    const string_format_specs<styled_output_char<Char>>& specs,
                    OutputIt out,
                    std::size_t indent = 0)
  -> OutputIt
{
  using OutChar = styled_output_char<Char>;
  const auto lines = wrap_for_formatting(text, width, indent);
  auto renderer = styled_text_renderer<Char>{specs};
  auto continuation_specs = specs;
  if (continuation_specs.width != 0) continuation_specs.width -= indent;
  auto continuation = styled_text_renderer<Char>{continuation_specs};
  for (auto line = lines.begin(); line != lines.end(); ++line) {
    const auto first = line == lines.begin();
    if (!first) *out++ = OutChar{'\n'};
    if (indent != 0 && line->empty()) continue;
    if (first || indent == 0)
      out = renderer.format(*line, std::move(out));
    else
      out = continuation.format(*line, std::move(out), indent);
  }
  return out;
}

template<StyledChar Char>
struct wrapped_arg_formatter {
  using OutChar = styled_output_char<Char>;
  string_format_specs<OutChar> specs{};

  constexpr wrapped_arg_formatter() noexcept { specs.alignment = '\0'; }

  constexpr auto parse(std::basic_format_parse_context<OutChar>& ctx)
    -> decltype(ctx.begin())
  {
    const auto end = specs.parse(ctx);
    if (specs.debug)
      standard_format_error("wrapped does not accept debug presentation");
    return end;
  }

  template<typename Context>
  auto format(const wrapped_arg<Char>& arg, Context& ctx) const
    -> decltype(ctx.out())
  {
    auto resolved = specs.resolve(ctx);
    const auto width = specs.width == 0 && specs.width_arg < 0
                     ? default_wrap_width : resolved.width;
    if (width < min_wrap_width)
      standard_format_error("wrapped: width must be at least 4");
    constexpr auto no_precision = std::numeric_limits<std::size_t>::max();
    const auto indent = resolved.precision == no_precision ? 0 : resolved.precision;
    if (indent > width - min_wrap_width)
      standard_format_error("wrapped: width minus indent must be at least 4");
    resolved.precision = no_precision;
    resolved.width = resolved.alignment == '\0' ? 0 : width;
    return render_wrapped(arg.text, width, resolved, ctx.out(), indent);
  }
}; // wrapped_arg_formatter

} // tjg::color::detail

namespace tjg::color {

/**
 * Wraps narrow or wide styled text when formatted or inserted into a stream.
 * Uses the field width or 80 display columns if omitted. Format precision
 * sets the hanging indent. Separates lines with newlines and emits no trailing
 * newline.
 */
[[nodiscard]] inline
auto wrapped(styled_text text) noexcept -> detail::wrapped_arg<char>
{ return {std::move(text)}; }

/// Wraps wide styled text with the same formatting and stream rules.
[[nodiscard]] inline
auto wrapped(wstyled_text text) noexcept -> detail::wrapped_arg<wchar_t>
{ return {std::move(text)}; }

/// Wraps UTF-8 styled text for a narrow format context.
[[nodiscard]] inline
auto wrapped(u8styled_text text) noexcept -> detail::wrapped_arg<char8_t>
{ return {std::move(text)}; }

} // tjg::color

namespace std {

template<tjg::CharType Char>
struct formatter<tjg::color::basic_styled_text<Char>, Char>
  : tjg::color::detail::standard_styled_text_formatter<Char> {};

template<tjg::CharType Char>
struct formatter<tjg::color::detail::wrapped_arg<Char>, Char>
  : tjg::color::detail::wrapped_arg_formatter<Char> {};

template<>
struct formatter<tjg::color::u8styled_text, char>
  : tjg::color::detail::standard_styled_text_formatter<char8_t> {};

template<>
struct formatter<tjg::color::detail::wrapped_arg<char8_t>, char>
  : tjg::color::detail::wrapped_arg_formatter<char8_t> {};

} // std
