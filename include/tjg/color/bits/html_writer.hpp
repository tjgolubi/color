/// @file
/// HTML style writer.
/// @copyright 2026 Terry Golubiewski, all rights reserved.

#pragma once

#include "style_writer.hpp"
#include "error-support.hpp"
#include <tjg/inline_buffer.hpp>

#include <ostream>
#include <string>
#include <string_view>
#include <variant>
#include <concepts>
#include <utility>

#include <cstdio>
#include <cstddef>

namespace tjg::color {

/**
 * Writes styled text as HTML fragments using inline CSS spans. Terminal
 * palette colors use their fixed Xterm RGB values. Reverse video swaps the
 * colors and uses the page's system colors for unspecified components.
 * Faint text uses reduced opacity and blinking text renders steadily.
 *
 * Text escapes HTML metacharacters and emits line breaks as `<br>` by default.
 * The adapter preserves literal newlines inside its pre-wrapped block.
 * Restore the entry style through flush() to close the final span.
 * Standalone style values produce no HTML.
 */
template<CharType Char>
class html_writer : public detail::style_writer<Char> {
  using buffer = basic_inline_buffer<Char>;
  bool _preserve_newlines;

  static void append_color(buffer& html, const char* property,
                           const color_t& value, const char* fallback = "")
  {
    const auto converted = to_rgb(value);
    if (const auto* color = std::get_if<rgb>(&converted)) {
      constexpr auto digits = std::string_view{"0123456789abcdef"};
      html.append(property);
      html.push_back(Char{'#'});
      for (const auto channel : {color->r, color->g, color->b}) {
        html.push_back(static_cast<Char>(digits[channel >> 4]));
        html.push_back(static_cast<Char>(digits[channel & 0xf]));
      }
      html.push_back(Char{';'});
    } else if (*fallback != '\0') {
      html.append(property);
      html.append(fallback);
      html.push_back(Char{';'});
    }
  } // append_color

  static void append_style(buffer& html, const text_style& style) {
    const auto has = [attributes = std::to_underlying(style.emph())]
                     (emphasis flag)
    {
      return (attributes & std::to_underlying(flag)) != 0;
    }; // has

    const bool reverse = has(emphasis::reverse);
    if (has(emphasis::conceal)) {
      html.append("color:transparent;");
    } else {
      append_color(html, "color:", reverse ? style.bg() : style.fg(),
                                   reverse ? "Canvas"   : "");
    }
    append_color(html, "background-color:", reverse ? style.fg()   : style.bg(),
                                            reverse ? "CanvasText" : "");
    if (has(emphasis::bold  )) html.append("font-weight:bold;");
    if (has(emphasis::faint )) html.append("opacity:0.65;");
    if (has(emphasis::italic)) html.append("font-style:italic;");
    if (has(emphasis::underline) || has(emphasis::strike)) {
      html.append("text-decoration:");
      if (has(emphasis::underline)) html.append("underline");
      if (has(emphasis::underline) && has(emphasis::strike))
        html.push_back(Char{' '});
      if (has(emphasis::strike)) html.append("line-through");
      html.push_back(Char{';'});
    }
  } // append

  void transition_style(detail::render_context<Char>& out,
                        const text_style& style) const override
  {
    auto html = buffer{};
    if (!this->style().empty()) html.append("</span>");
    if (!text_style{style}.absolute(false).empty()) {
      html.append("<span style=\"");
      append_style(html, style);
      html.append("\">");
    }
    if (!html.empty()) out.write(html.view());
  } // transition_style

  auto escaped(Char ch) const noexcept -> std::string_view {
    switch (ch) {
      case Char{'&'}:  return "&amp;";
      case Char{'<'}:  return "&lt;";
      case Char{'>'}:  return "&gt;";
      case Char{'\n'}: return _preserve_newlines ? std::string_view{} : "<br>";
      default:         return {};
    }
  } // escaped

  void write_text(detail::render_context<Char>& out,
                  std::basic_string_view<Char> text,
                  std::size_t count) const override
  {
    auto html  = std::basic_string<Char>{};
    auto start = std::size_t{0};
    for (std::size_t i = 0; i < text.size(); ++i) {
      const auto entity = escaped(text[i]);
      if (entity.empty()) continue;
      html.append(text.substr(start, i - start));
      for (const char ch : entity) html.push_back(static_cast<Char>(ch));
      start = i + 1;
    }
    if (start != 0) {
      html.append(text.substr(start));
      text = html;
    }
    out.write(text, count);
  } // write_text

public:
  /// Preserves literal newlines when the destination uses pre-wrapped layout.
  explicit html_writer(bool preserve_newlines = false) noexcept
    : _preserve_newlines{preserve_newlines} {}
}; // html_writer

/**
 * Wraps output to a borrowed stream or file in a monospace HTML block that
 * preserves spaces and newlines. Installs an HTML writer for the adapter's
 * lifetime. Format-string literals and ordinary arguments are written as
 * provided. Use `styled_text` for content that needs HTML escaping.
 */
template<typename Destination>
  requires (std::same_as<Destination, std::ostream&>
         || std::same_as<Destination, std::FILE*>)
class html_writer_adapter {
  Destination               _destination;
  html_writer<char>         _writer{true};
  scoped_style_writer<char> _scope;

  auto write_markup(std::string_view html) const -> bool {
    if constexpr (std::same_as<Destination, std::FILE*>) {
      return std::fwrite(html.data(), 1, html.size(), _destination)
             == html.size();
    } else {
      return static_cast<bool>(_destination.write(
          html.data(), static_cast<std::streamsize>(html.size())));
    }
  } // write_markup

public:
  /// Opens the HTML block and borrows `destination`, which must outlive it.
  explicit html_writer_adapter(Destination destination)
    : _destination{destination}, _scope{_writer}
  {
    if (!write_markup("<div style=\"white-space:pre-wrap;"
                      "font-family:monospace\">"))
    { tjg::detail::Throw(std::ios_base::failure{"opening HTML output block"}); }
  } // ctor

  /// Attempts to close the block, then restores the previous writer.
  ~html_writer_adapter() {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    try {
#endif
      (void) write_markup("</div>");
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    } catch (...) {
      // Leave any write failure recorded on the destination.
    }
#endif
  } // dtor

  /// Returns the borrowed stream or file to the output function.
  operator Destination() const noexcept { return _destination; }
}; // html_writer_adapter

html_writer_adapter(std::ostream&) -> html_writer_adapter<std::ostream&>;
html_writer_adapter(std::FILE*)    -> html_writer_adapter<std::FILE*>;

} // tjg::color
