/// @file
/// Formatting borrowed rectangular or ragged ranges of styled cells.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include "table-layout.hpp"
#include "color-ostream.hpp"

#include <format>
#include <ostream>
#include <ranges>
#include <array>
#include <algorithm>
#include <iterator>
#include <limits>
#include <string_view>
#include <type_traits>

namespace tjg::color {

namespace detail {

template<typename Rows>
using table_cell = std::ranges::range_value_t<
                                    std::ranges::range_reference_t<const Rows>>;

template<typename Rows>
concept TableRows = std::ranges::forward_range<const Rows>
  && std::ranges::forward_range<std::ranges::range_reference_t<const Rows>>
  && std::same_as<table_cell<Rows>,
                  basic_styled_text<typename table_cell<Rows>::char_type>>;

template<TableRows Rows, typename To = void>
struct table_view {
  const Rows& rows;
};

enum class table_border { none, single, heading };

inline constexpr auto default_table_width  = default_wrap_width;
inline constexpr auto default_table_border = table_border::none;
inline constexpr std::size_t default_table_indent  = 0;
inline constexpr std::size_t column_cache_capacity = 8;

// The string spec supplies automatic width (0), left alignment, space
// fill and the same dynamic argument checks as wrapped().
template<CharType Out>
constexpr auto default_column_spec() noexcept {
  auto spec = string_format_specs<Out>{};
  spec.precision = default_table_indent;
  return spec;
}

template<CharType Out, bool UnicodeFill>
struct table_specs {
  using view = std::basic_string_view<Out>;
  using spec = string_format_specs<Out>;
  using context = std::basic_format_parse_context<Out>;

  struct column_spec {
    spec field = default_column_spec<Out>();
    std::size_t maximum{};
    int maximum_arg = -1;
    bool range      = false;
    bool natural    = false;
    bool truncate   = false;
  };

  table_border border = default_table_border;
  spec overall = [] {
    auto result = spec{};
    result.width = default_table_width;
    result.precision = 2;
    return result;
  }();
  std::array<column_spec, column_cache_capacity> columns{};
  std::size_t count{};
  view overflow{};
  int first_auto = -1;

  // During validation use the original parse context. During replay only
  // the first automatic index is needed, since subsequent IDs are consecutive.
  struct reader {
    view text;
    context* ctx;
    int next_auto;

    constexpr bool take(Out ch) noexcept {
      if (text.empty() || text.front() != ch) return false;
      text.remove_prefix(1);
      return true;
    }

    constexpr bool digit() const noexcept
    { return !text.empty() && text.front() >= '0' && text.front() <= '9'; }

    constexpr auto number() -> int {
      if (!digit()) standard_format_error("expected table dimension");
      int n = 0;
      do {
        const auto d = static_cast<int>(text.front() - '0');
        if (n > (std::numeric_limits<int>::max() - d) / 10)
          standard_format_error("table specification is too large");
        n = n * 10 + d;
        text.remove_prefix(1);
      } while (digit());
      return n;
    } // number

    constexpr void dimension(std::size_t& value, int& arg) {
      if (!take('{')) {
        value = static_cast<std::size_t>(number());
      } else if (take('}')) {
        if (ctx) {
          const auto id = ctx->next_arg_id();
          if (id >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
            standard_format_error("table argument index is too large");
          arg = static_cast<int>(id);
          if (next_auto < 0) next_auto = arg;
        } else {
          arg = next_auto++;
        }
      } else {
        arg = take('0') ? 0 : number();
        if (!take('}')) standard_format_error("invalid table argument ID");
        if (ctx) ctx->check_arg_id(static_cast<std::size_t>(arg));
      }
    } // dimension

    constexpr auto column() -> column_spec {
      auto result = column_spec{};
      auto& field = result.field;
      if (text.empty() || text.front() == '|' || text.front() == '}')
        return result;
      const auto align = [](Out ch) {
        return ch == '<' || ch == '^' || ch == '>';
      };
      if (text.front() != '{') {
        const auto size = [&]() -> std::size_t {
          if constexpr (!UnicodeFill) {
            return 1;
          } else {
            const auto cp = [&] {
              if constexpr (std::same_as<Out, char>)
                return tjg::detail::unicode::decode_utf8(text);
              else
                return tjg::detail::unicode::decode(text);
            }();
            if (cp.value == tjg::detail::unicode::invalid_code_point)
              standard_format_error("invalid table fill");
            return cp.size;
          }
        }();
        if (size < text.size() && align(text[size])) {
          field.set_fill(text.substr(0, size));
          text.remove_prefix(size);
        }
        if (align(text.front())) {
          field.alignment = static_cast<char>(text.front());
          text.remove_prefix(1);
        }
      }
      if (take('*')) {
        result.natural = true;
      } else {
        const auto has_dimension = [&] {
          return digit() || (!text.empty() && text.front() == '{');
        };
        const bool has_lower = has_dimension();
        if (has_lower) dimension(field.width, field.width_arg);
        if (take('-')) {
          result.range = true;
          if (!has_lower || has_dimension())
            dimension(result.maximum, result.maximum_arg);
          if (field.width_arg < 0 && result.maximum_arg < 0
              && result.maximum && field.width > result.maximum)
            standard_format_error("table minimum exceeds maximum");
        }
      }
      if (take('!')) result.truncate = true;
      else if (take('.')) dimension(field.precision, field.precision_arg);
      return result;
    }
  }; // reader

  constexpr auto parse(context& ctx) -> decltype(ctx.begin()) {
    *this = {};
    reader input{{ctx.begin(), ctx.end()}, &ctx, -1};
    if (input.take('#')) border = table_border::single;
    else if (input.take('=')) border = table_border::heading;
    if (border != table_border::none) overall.precision = 1;
    if (input.digit() || (!input.text.empty() && input.text.front() == '{'))
      input.dimension(overall.width, overall.width_arg);
    if (input.take('.')) {
      input.dimension(overall.precision, overall.precision_arg);
      if (border != table_border::none && overall.precision == 0)
        standard_format_error("table border requires positive spacing");
    }
    while (input.take('|')) {
      if (count == columns.size()) {
        overflow = input.text;
        input.next_auto = -1;
      }
      auto col = input.column();
      if (count < columns.size()) columns[count] = col;
      ++count;
    }
    if (!input.text.empty() && input.text.front() != '}')
      standard_format_error("invalid table format specification");
    if (count > columns.size()) {
      overflow.remove_suffix(input.text.size());
      first_auto = input.next_auto;
    }
    return ctx.end() - static_cast<std::ptrdiff_t>(input.text.size());
  } // parse
}; // table_specs

template<TableRows Rows, typename To>
struct table_formatter {
  using cell = table_cell<Rows>;
  using Char = typename cell::char_type;
  using encoding = std::conditional_t<std::same_as<To, void>, Char, To>;
  using Out = render_output_char<Char, To>;
  using spec = string_format_specs<Out>;
  using options = table_specs<Out, !std::same_as<To, void>
                                || !std::same_as<Char, char>>;
  options specs{};

  constexpr auto parse(std::basic_format_parse_context<Out>& ctx)
    -> decltype(ctx.begin())
  { return specs.parse(ctx); }

  template<typename Context>
  auto format(table_view<Rows, To> value, Context& ctx) const {
    return render(value.rows, ctx.out(),
                  [&](const spec& s) { return s.resolve(ctx); });
  }

  template<typename OutputIt, typename Resolve>
  auto render(const Rows& rows, OutputIt out, Resolve resolve) const
    -> OutputIt
  {
    const auto overall  = resolve(specs.overall);
    const bool bordered = specs.border != table_border::none;
    const auto gap      = overall.precision;
    if (bordered && gap == 0)
      standard_format_error("table border requires positive spacing");
    // The border takes one column. Give any extra space to the left.
    const auto left  = bordered ? gap / 2 : 0;
    const auto right = bordered ? gap - 1 - left : 0;
    std::size_t count = 0;
    for (auto&& row : rows) {
      count = std::max(count,
                       static_cast<std::size_t>(std::ranges::distance(row)));
    }
    if (!count) return out;

    // Layout storage belongs to this rendering, never to the formatter.
    struct column {
      spec field;
      std::size_t maximum{};
      bool natural  = false;
      bool fixed    = false;
      bool truncate = false;
      std::vector<cell> lines;
      cell blank;
    };
    auto cols   = std::vector<column>(count);
    auto widths = std::vector<table_width>(count);
    typename options::reader extra{specs.overflow, nullptr, specs.first_auto};
    for (std::size_t i = 0; i < count; ++i) {
      auto column_spec = typename options::column_spec{};
      if (i < specs.count) {
        if (i < specs.columns.size()) {
          column_spec = specs.columns[i];
        } else {
          if (i > specs.columns.size()) extra.take('|');
          column_spec = extra.column();
        }
      }
      const auto& field = column_spec.field;
      if constexpr (!CharType<encoding>) {
        if (field.fill().front() != Out{' '}) {
          const auto cp = [&] {
            if constexpr (std::same_as<Out, char>)
              return tjg::detail::unicode::decode_utf8(field.fill());
            else
              return tjg::detail::unicode::decode(field.fill());
          }();
          if (tjg::display_width(std::u32string_view{&cp.value, 1}) != 1)
            standard_format_error("table fill must occupy one column");
        }
      }
      auto& col  = cols[i];
      col.field  = resolve(field);
      auto upper = spec{};
      upper.width = column_spec.maximum;
      upper.width_arg = column_spec.maximum_arg;
      col.maximum  = resolve(upper).width;
      col.natural  = column_spec.natural;
      col.fixed    = !column_spec.range && !col.natural && col.field.width != 0;
      col.truncate = column_spec.truncate;
      if (col.maximum && col.field.width > col.maximum)
        standard_format_error("table minimum exceeds maximum");
    }
    for (auto&& row : rows) {
      std::size_t i = 0;
      for (const auto& value : row) {
        const auto& col = cols[i];
        auto& width = widths[i++];
        if (!col.fixed) {
          const auto measured = measure_wrap(value, col.field.precision);
          width.width = std::max(width.width, measured.longest_line);
          width.minimum = std::max(width.minimum, measured.longest_hyphenated);
        }
      }
    }
    for (std::size_t i = 0; i < count; ++i) {
      const auto& col = cols[i];
      auto& width = widths[i];
      if (col.fixed) {
        width = {col.field.width, col.field.width};
      } else if (col.natural) {
        width.minimum = width.width;
      } else {
        const auto natural = width.width;
        const auto lower   = col.field.width;
        const auto minimum = lower ? lower
                           : std::min(natural, std::max(min_wrap_width,
                                                        width.minimum));
        width.width = std::max(lower, natural);
        if (col.maximum)
          width.width = std::min(width.width, col.maximum);
        width.minimum = std::min(minimum, width.width);
      }
    }
    fit_table(widths, overall.width, gap, bordered);
    for (std::size_t i = 0; i < count; ++i) {
      auto& field = cols[i].field;
      field.width = widths[i].width;
      if (field.width < min_wrap_width
          || field.precision > field.width - min_wrap_width)
      { field.precision = 0; }
    }

    const auto lock = std::lock_guard{style_writer_mutex()};
    auto output = iterator_output<Out, OutputIt>{std::move(out)};
    auto& writer = get_style_writer<Out>();
    const auto style = writer.style();

    const auto spaces = [&](std::size_t n) {
      writer.write(output, style, n, Out{' '});
    }; // spaces

    const auto newline = [&] { writer.write(output, style, 1, Out{'\n'}); };

    // Each rule supplies its left edge, crossing, right edge and stroke.
    constexpr bool ascii = std::same_as<encoding, char>;
    constexpr auto top      = ascii ? U"+++-" : U"\u250c\u252c\u2510\u2500";
    constexpr auto middle   = ascii ? U"+++-" : U"\u251c\u253c\u2524\u2500";
    constexpr auto bottom   = ascii ? U"+++-" : U"\u2514\u2534\u2518\u2500";
    constexpr auto heading  = ascii ? U"+++=" : U"\u255e\u256a\u2561\u2550";
    constexpr auto vertical = ascii ? U'|' : U'\u2502';

    const auto glyph = [&](char32_t cp, std::size_t n = 1) {
      if constexpr (std::same_as<Out, char> && !ascii) {
        char bytes[4];
        const auto end =
            tjg::detail::unicode::write_utf8_scalar<char>(cp, bytes);
        writer.write(output, style, std::string_view{bytes, end}, n);
      } else {
        writer.write(output, style, n, static_cast<Out>(cp));
      }
    }; // glyph

    const auto rule = [&](const char32_t* chars) {
      glyph(chars[0]);
      for (std::size_t i = 0; i < count; ++i) {
        glyph(chars[3], widths[i].width + left + right);
        glyph(i + 1 == count ? chars[2] : chars[1]);
      }
    }; // rule

    std::size_t row_index = 0;
    for (auto&& row : rows) {
      if (row_index) newline();
      if (bordered) {
        const bool header = specs.border == table_border::heading;
        rule(!row_index ? top : header && row_index == 1 ? heading : middle);
        newline();
      }
      ++row_index;
      std::size_t height = 1;
      auto it = std::ranges::begin(row);
      for (auto& col : cols) {
        col.lines.clear();
        col.blank = cell{};
        if (it == std::ranges::end(row)) continue;
        const auto& value = *it;
        col.blank.style(value.style());
        const auto width = col.field.width;
        col.lines = col.truncate || width < min_wrap_width
                  ? truncate_table_lines(value, width)
                  : wrap_for_formatting(value, width, col.field.precision);
        height = std::max(height, col.lines.size());
        ++it;
      }
      for (std::size_t line = 0; line < height; ++line) {
        if (line) newline();
        for (std::size_t i = 0; i < count; ++i) {
          if (bordered) {
            glyph(vertical);
            if (left) spaces(left);
          } else if (i && gap) {
            spaces(gap);
          }
          const auto& col = cols[i];
          const auto& part = line < col.lines.size()
                           ? col.lines[line] : col.blank;
          auto field = col.field;
          const auto indent = line && !part.empty() ? field.precision : 0;
          field.width -= indent;
          field.precision = field.width;
          styled_text_renderer<Char, To>{field}.format(part, writer, output,
                                                       indent);
          if (right) spaces(right);
        }
        if (bordered) glyph(vertical);
      }
    }
    if (bordered) {
      newline();
      rule(bottom);
    }
    return std::move(output).take_iterator();
  } // render
}; // table_formatter

template<TableRows Rows>
auto operator<<(std::basic_ostream<styled_output_char<
                    typename table_cell<Rows>::char_type>>& os,
                table_view<Rows> value) -> decltype(os)
{
  auto formatter = table_formatter<Rows, void>{};
  const auto width = os.width(0);
  if (width > 0)
    formatter.specs.overall.width = static_cast<std::size_t>(width);
  using Out = typename decltype(formatter)::Out;
  typename std::basic_ostream<Out>::sentry sentry{os};
  if (!sentry) return os;
  auto end = formatter.render(value.rows, std::ostreambuf_iterator<Out>{os},
                              [](auto s) { return s; });
  if (end.failed()) os.setstate(std::ios_base::badbit);
  return os;
} // << table

} // detail

/// Borrows rows of styled cells. Keep the rows alive through formatting.
template<detail::TableRows Rows>
[[nodiscard]] constexpr auto table(const Rows& rows) noexcept
  -> detail::table_view<Rows>
{ return {rows}; }

} // tjg::color

namespace tjg::detail {

template<StyledChar To, typename Rows>
struct format_arg_adapter<To, color::detail::table_view<Rows>> {
  static auto adapt(color::detail::table_view<Rows> value)
  { return color::detail::table_view<Rows, To>{value.rows}; }
};

template<StyledChar To, typename Rows>
struct print_scope_for<To, color::detail::table_view<Rows>> {
  using type = color::detail::encoded_print_scope<To>;
};

} // tjg::detail

namespace std {

template<typename Rows, typename To>
struct formatter<tjg::color::detail::table_view<Rows, To>,
                 typename tjg::color::detail::table_formatter<Rows, To>::Out>
  : tjg::color::detail::table_formatter<Rows, To> {};

} // std
