/// @file
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/styled_text.hpp>
#include <tjg/display_width.hpp>
#include <tjg/strip_ansi.hpp>
#include "WrapData.hpp"
#include "unicode_scalar.hpp"

#include <algorithm>
#include <limits>
#include <span>
#include <stdexcept>

#include <cstdint>

namespace tjg::color::detail {

enum class token_kind {
  text, space, no_break_space, newline, punctuation, hyphen, ideographic,
  numeric_separator
};

constexpr auto is_space(token_kind kind) noexcept -> bool {
  return kind == token_kind::space || kind == token_kind::no_break_space;
}

struct token {
  std::size_t offset, size;
  std::size_t columns;
  token_kind kind;
  bool soft_hyphen_after = false;
  bool digit = false;
};

inline auto trim_line(const std::vector<token>& tokens, std::size_t begin,
                      std::size_t end) noexcept -> std::size_t
{
  while (end > begin && is_space(tokens[end - 1].kind))
    --end;
  return end;
}

inline auto scan_word(const std::vector<token>& tokens, std::size_t begin,
                      std::size_t end, bool break_at_hyphens)
  noexcept -> std::pair<std::size_t, bool>
{
  auto pos = begin;
  bool has_no_break_space = false;
  for ( ; pos < end; ++pos) {
    const auto kind = tokens[pos].kind;
    if (kind == token_kind::space) break;
    if (pos != begin && kind != token_kind::no_break_space) {
      const auto before = tokens[pos - 1].kind;
      const bool numeric_break = before == token_kind::numeric_separator
        && (!tokens[pos].digit || pos < 2 || !tokens[pos - 2].digit);
      if (before == token_kind::punctuation
          || numeric_break
          || (break_at_hyphens && before == token_kind::hyphen))
      { break; }
    }
    has_no_break_space |= kind == token_kind::no_break_space;
  }
  return {pos, has_no_break_space};
} // scan_word

constexpr auto ideographic_break(const token& before, const token& after)
  noexcept -> bool
{
  return before.kind == token_kind::ideographic
      && after.kind == token_kind::ideographic;
}

constexpr auto soft_hyphen_break(const token& before, const token& after)
  noexcept -> bool
{ return before.soft_hyphen_after && after.kind != token_kind::no_break_space; }

inline auto measure_tokens(const std::vector<token>& tokens,
                           std::size_t indent) noexcept
  -> wrap_measurement
{
  auto measured = wrap_measurement{};
  auto explicit_lines = std::size_t{0};
  const auto total = [](std::size_t width, std::size_t prefix) {
    return width + std::min(prefix, std::numeric_limits<std::size_t>::max()
                                  - width);
  };
  for (std::size_t begin = 0; begin < tokens.size();) {
    auto end = begin;
    while (end < tokens.size() && tokens[end].kind != token_kind::newline)
      ++end;
    ++explicit_lines;
    const auto line_end = trim_line(tokens, begin, end);
    if (line_end != begin)
      measured.line_count = explicit_lines;

    auto columns = std::size_t{0};
    auto word_indent = explicit_lines == 1 ? std::size_t{0} : indent;
    for (auto pos = begin; pos < line_end;) {
      if (is_space(tokens[pos].kind)) {
        columns += tokens[pos++].columns;
        continue;
      }
      const auto word_end = scan_word(tokens, pos, line_end, false).first;
      auto segment = std::size_t{0};
      auto piece = std::size_t{0};
      auto widest_piece = std::size_t{0};
      auto piece_indent = word_indent;
      while (pos < word_end) {
        const auto& symbol = tokens[pos++];
        segment += symbol.columns;
        piece += symbol.columns;
        columns += symbol.columns;
        if (pos == word_end || ideographic_break(symbol, tokens[pos])) {
          const auto word_width = total(segment, word_indent);
          measured.longest_word = std::max(measured.longest_word, word_width);
          widest_piece = std::max(widest_piece, total(piece, piece_indent));
          measured.longest_hyphenated = std::max(measured.longest_hyphenated,
                                            std::min(widest_piece, word_width));
          segment = 0;
          piece = 0;
          widest_piece = 0;
          word_indent = piece_indent = indent;
        } else if (tokens[pos].kind != token_kind::no_break_space) {
          if (symbol.kind == token_kind::hyphen) {
            widest_piece = std::max(widest_piece, total(piece, piece_indent));
            piece = 0;
            piece_indent = indent;
          } else if (soft_hyphen_break(symbol, tokens[pos])) {
            widest_piece = std::max(widest_piece, total(piece + 1, piece_indent));
            piece = 0;
            piece_indent = indent;
          }
        }
      }
    }
    if (line_end != begin && explicit_lines > 1)
      columns = total(columns, indent);
    measured.longest_line = std::max(measured.longest_line, columns);
    begin = end < tokens.size() ? end + 1 : end;
  }
  return measured;
} // measure_tokens

struct line_range {
  std::size_t begin, end;
  bool hyphen{false};
};

// Each punctuation-delimited word is inspected once. Prefix sums avoid
// rescanning the remainder of an oversized word after each hyphenation.
inline auto select_lines(const std::vector<token>& tokens, std::size_t width,
                         std::size_t indent) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> std::vector<line_range>
{
  auto sums = std::vector<std::size_t>{0};
  sums.reserve(tokens.size() + 1);
  for (const auto& t : tokens)
    sums.push_back(sums.back() + t.columns);
  auto lines = std::vector<line_range>{};
  auto limit = width;
  const auto continuation_limit = width - indent;

  auto emit = [&](std::size_t begin, std::size_t end, bool hyphen = false) {
    lines.push_back({begin, trim_line(tokens, begin, end), hyphen});
    limit = continuation_limit;
  }; // emit

  for (std::size_t paragraph = 0; paragraph < tokens.size();) {
    auto end = paragraph;
    while (end < tokens.size() && tokens[end].kind != token_kind::newline)
      ++end;
    auto begin = paragraph;
    auto pos = begin;
    auto columns = std::size_t{0};
    auto has_text = false;
    while (pos < end) {
      if (is_space(tokens[pos].kind)) {
        ++columns;
        ++pos;
        continue;
      }
      const auto [word_end, has_no_break_space] =
                                              scan_word(tokens, pos, end, true);

      while (pos < word_end) {
        const auto word_width = sums[word_end] - sums[pos];
        if (columns <= limit && word_width <= limit - columns) {
          columns += word_width;
          pos = word_end;
          has_text = true;
        } else if (word_width <= limit || columns >= limit) {
          // A fitting word moves intact; separating spaces are consumed.
          // Excess leading indentation also ends at this wrap boundary.
          if (has_text)
            emit(begin, pos);
          begin = pos;
          columns = 0;
          has_text = false;
        } else {
          const auto available = limit - columns;
          auto cut       = pos;
          auto preferred = pos;
          auto separator = pos;
          auto hyphen    = true;
          for (auto next = pos + 1; next < word_end; ++next) {
            const auto prefix_width = sums[next] - sums[pos];
            if (prefix_width > available)
              break;
            const auto& before = tokens[next - 1];
            if (tokens[next].kind == token_kind::no_break_space) {
              if (before.kind != token_kind::no_break_space)
                separator = next;
              continue;
            }
            if (prefix_width < available) {
              cut = next;
              if (soft_hyphen_break(before, tokens[next])) {
                preferred = next;
                hyphen = true;
                continue;
              }
            }
            if (ideographic_break(before, tokens[next])) {
              preferred = next;
              hyphen = false;
            }
          }
          auto consume_separator = false;
          if (preferred != pos) {
            cut = preferred;
          } else if (has_text && has_no_break_space) {
            // Use the preceding break before splitting a no-break group.
            cut = pos;
          } else if (separator != pos) {
            cut = separator;
            hyphen = false;
            consume_separator = true;
          }
          if (cut == pos) {
            if (has_text)
              emit(begin, pos);
            begin = pos;
          } else {
            emit(begin, cut, hyphen);
            pos = cut;
            if (consume_separator) {
              while (pos < word_end
                 && tokens[pos].kind == token_kind::no_break_space)
              { ++pos; }
            }
            begin = pos;
          }
          columns = 0;
          has_text = false;
        }
      }
    }
    emit(begin, end);
    paragraph = end < tokens.size() ? end + 1 : end;
  }
  while (!lines.empty() && lines.back().begin == lines.back().end)
    lines.pop_back();
  return lines;
} // select_lines

struct styled_text_word_wrapper {

  template<StyledChar Char>
  struct record {
    const basic_styled_text<Char>* source;
    std::size_t begin, end;
    std::vector<std::size_t> children;
    std::basic_string<Char> text;
  }; // record

  template<StyledChar Char>
  static auto strip_for_wrap(std::basic_string_view<Char> text,
                             std::basic_string<Char>& storage)
    -> std::basic_string_view<Char>
  {
    if (text.find(Char{'\x1b'}) == text.npos) return text;
    storage = tjg::strip_ansi<Char>(text);
    return storage;
  }

  template<StyledChar Char>
  static void tokenize_clean(std::basic_string_view<Char> view,
                             std::vector<token>& tokens,
                             std::basic_string<Char>* normalized)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  {
    using tjg::detail::unicode::wrap_ideographic;
    using tjg::detail::unicode::wrap_punctuation;
    using tjg::detail::unicode::wrap_spaces;

    for (const auto symbol : display_symbols{view}) {
      const auto source = symbol.text;
      const auto cp = [&] {
        if constexpr (CharType<Char>) {
          return static_cast<char32_t>(
            static_cast<std::make_unsigned_t<Char>>(source.front()));
        } else {
          return tjg::detail::unicode::decode(source).value;
        }
      }();
      auto kind = token_kind::text;
      if constexpr (CharType<Char>) {
        if (cp == '\n') {
          kind = token_kind::newline;
        } else if (cp == ' ' || (cp >= '\t' && cp <= '\r')) {
          kind = token_kind::space;
        } else if (cp < 0x20 || cp == 0x7f) {
          continue;
        } else if (cp < 0x80 && std::string_view{"!#%&)*,-./:;?@\\]_}"}
                         .find(static_cast<char>(cp)) != std::string_view::npos)
        { kind = token_kind::punctuation; }
      } else {
        if (cp == 0x00ad) {
          // Record the break on the preceding symbol, even across spans.
          if (!tokens.empty() && !is_space(tokens.back().kind)
                              && tokens.back().kind != token_kind::newline)
            tokens.back().soft_hyphen_after = true;
          continue;
        }
        if (cp == '\n' || (cp == '\r' && source.size() == 2))
          kind = token_kind::newline;
        else if (cp == 0x00a0)
          kind = token_kind::no_break_space;
        else if (tjg::detail::unicode::contains(wrap_spaces, cp))
          kind = token_kind::space;
        else if (cp < 0x20 || (cp >= 0x7f && cp <= 0x9f))
          continue;
        else if (tjg::detail::unicode::contains(wrap_punctuation, cp))
          kind = token_kind::punctuation;
        else if (cp >= wrap_ideographic[0].first
                 && tjg::detail::unicode::contains(wrap_ideographic, cp))
          kind = token_kind::ideographic;
      }
      if (kind == token_kind::punctuation && (cp == '-' || cp == 0x2010))
        kind = token_kind::hyphen;
      else if (cp == '.' || cp == ',')
        kind = token_kind::numeric_separator;
      auto digit = cp >= '0' && cp <= '9';
      if constexpr (!CharType<Char>) {
        if ((kind == token_kind::text || kind == token_kind::ideographic)
            && cp >= 0x80
            && tjg::detail::unicode::contains(
              tjg::detail::unicode::decimal_digits, cp))
          digit = true;
      }
      const auto offset = normalized ? normalized->size()
                        : static_cast<std::size_t>(source.data() - view.data());
      const auto size = normalized && kind == token_kind::space
                      ? 1 : source.size();
      if (normalized) {
        if (kind == token_kind::space)
          normalized->push_back(Char{' '});
        else
          normalized->append(source);
      }
      const auto columns = kind == token_kind::newline ? 0
                         : kind == token_kind::space   ? 1
                         : display_width(symbol);
      tokens.push_back({offset, size, columns, kind, false, digit});
    }
  } // tokenize_clean

  template<StyledChar Char>
  static void tokenize(std::basic_string_view<Char> text,
                       std::vector<token>& tokens,
                       std::basic_string<Char>* normalized)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  {
    auto stripped = std::basic_string<Char>{};
    tokenize_clean(strip_for_wrap(text, stripped), tokens, normalized);
  } // tokenize

  template<StyledChar Char>
  static auto collect(const basic_styled_text<Char>& text,
                      std::vector<token>& tokens) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    -> std::vector<record<Char>>
  {
    auto records = std::vector<record<Char>>{{&text, 0, 0, {}, {}}};
    struct frame { std::size_t node, next; };
    auto stack = std::vector<frame>{{0, 0}};
    while (!stack.empty()) {
      const auto id = stack.back().node;
      const auto& children = records[id].source->_children;
      if (children.empty() && records[id].source->_text) {
        tokenize(std::basic_string_view<Char>{*records[id].source->_text},
                 tokens, &records[id].text);
      }
      if (stack.back().next == children.size()) {
        records[id].end = tokens.size();
        stack.pop_back();
      } else {
        const auto* child = &children[stack.back().next++];
        const auto child_id = records.size();
        records[id].children.push_back(child_id);
        records.push_back({child, tokens.size(), tokens.size(), {}, {}});
        stack.push_back({child_id, 0});
      }
    }
    return records;
  } // collect

  template<StyledChar Char>
  static auto reconstruct(const std::vector<record<Char>>& records,
                          const std::vector<token>& tokens, line_range line,
                          std::size_t indent) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    -> basic_styled_text<Char>
  {
    auto result = basic_styled_text<Char>{};
    if (line.begin == line.end) {
      // Field padding uses the root style even when the line has no text.
      result._style = records.front().source->_style;
      return result;
    }
    struct frame { std::size_t node; basic_styled_text<Char>* output; };
    auto stack = std::vector<frame>{{0, &result}};
    while (!stack.empty()) {
      const auto [id, output] = stack.back();
      stack.pop_back();
      const auto& node = records[id];
      output->_style = node.source->_style;
      const auto prefix = id == 0 ? indent : 0;
      if (node.children.empty()) {
        const auto begin = std::max(line.begin, node.begin);
        const auto end   = std::min(line.end, node.end);
        if (begin == end)
          continue;
        const auto offset = tokens[begin].offset;
        const auto& last  = tokens[end - 1];
        auto text = node.text.substr(offset, last.offset + last.size - offset);
        if (prefix != 0)
          text.insert(0, prefix, Char{' '});
        if (line.hyphen && end == line.end)
          text.push_back(Char{'-'});
        output->_text =
              std::make_shared<const std::basic_string<Char>>(std::move(text));
      } else {
        // Skip unrelated subtrees without rescanning earlier siblings for
        // each line. Output vectors are sized before retaining pointers.
        const auto first = std::lower_bound(
                        node.children.begin(), node.children.end(), line.begin,
                        [&](std::size_t child, std::size_t pos) {
                          return records[child].end <= pos;
                        });
        const auto last = std::lower_bound(
                        first, node.children.end(), line.end,
                        [&](std::size_t child, std::size_t pos) {
                          return records[child].begin < pos;
                        });
        const auto first_child = prefix == 0 ? 0u : 1u;
        const auto count = static_cast<std::size_t>(last - first);
        output->_children.resize(first_child + count);
        if (prefix != 0) {
          output->_children.front() = basic_styled_text<Char>{
            std::basic_string<Char>(prefix, Char{' '})};
        }
        for (auto it = first; it != last; ++it) {
          const auto index = first_child + static_cast<std::size_t>(it - first);
          stack.push_back({*it, &output->_children[index]});
        }
      }
    }
    return result;
  } // reconstruct

  template<StyledChar Char>
  static auto measure(const basic_styled_text<Char>& text, std::size_t indent)
    -> wrap_measurement
  {
    auto tokens  = std::vector<token>{};
    auto pending = std::vector<std::span<const basic_styled_text<Char>>>{};
    auto nodes   = std::span{&text, 1};
    for (;;) {
      if (nodes.empty()) {
        if (pending.empty()) break;
        nodes = pending.back();
        pending.pop_back();
        continue;
      }
      const auto& node = nodes.front();
      nodes = nodes.subspan(1);
      if (node._text) {
        tokenize<Char>(*node._text, tokens, nullptr);
      } else if (!node._children.empty()) {
        if (!nodes.empty()) pending.push_back(nodes);
        nodes = node._children;
      }
    }
    return measure_tokens(tokens, indent);
  } // measure

  static void validate_width(std::size_t width, std::size_t indent) {
    if (width < min_wrap_width) {
      tjg::detail::Throw(std::invalid_argument{
        "word_wrap: width must be at least 4"});
    }
    if (indent > width - min_wrap_width) {
      tjg::detail::Throw(std::invalid_argument{
        "word_wrap: width minus indent must be at least 4"});
    }
  } // validate_width

  template<StyledChar Char>
  static auto measure(std::basic_string_view<Char> text, std::size_t indent)
    -> wrap_measurement
  {
    auto tokens = std::vector<token>{};
    tokenize<Char>(text, tokens, nullptr);
    return measure_tokens(tokens, indent);
  } // measure

  template<StyledChar Char>
  static auto wrap(std::basic_string_view<Char> text, std::size_t width,
                   std::size_t indent) -> std::vector<std::basic_string<Char>>
  {
    validate_width(width, indent);
    auto stripped = std::basic_string<Char>{};
    text = strip_for_wrap(text, stripped);
    auto tokens = std::vector<token>{};
    tokenize_clean<Char>(text, tokens, nullptr);
    const auto lines = select_lines(tokens, width, indent);
    auto result = std::vector<std::basic_string<Char>>{};
    result.reserve(lines.size());
    for (const auto line : lines) {
      const auto prefix = !result.empty() && line.begin != line.end ? indent : 0;
      auto& output = result.emplace_back(prefix, Char{' '});
      for (auto pos = line.begin; pos < line.end; ++pos) {
        const auto& part = tokens[pos];
        if (part.kind == token_kind::space)
          output.push_back(Char{' '});
        else
          output.append(text.substr(part.offset, part.size));
      }
      if (line.hyphen) output.push_back(Char{'-'});
    }
    return result;
  } // wrap

  template<StyledChar Char>
  static auto wrap(const basic_styled_text<Char>& text, std::size_t width,
                   std::size_t indent, bool materialize_indent)
    -> std::vector<basic_styled_text<Char>>
  {
    validate_width(width, indent);
    auto tokens = std::vector<token>{};
    const auto records = collect(text, tokens);
    const auto lines   = select_lines(tokens, width, indent);
    auto result = std::vector<basic_styled_text<Char>>{};
    result.reserve(lines.size());
    for (const auto line : lines) {
      const auto prefix = materialize_indent && !result.empty() ? indent : 0;
      result.push_back(reconstruct(records, tokens, line, prefix));
    }
    return result;
  } // wrap

}; // styled_text_word_wrapper

// Truncated cells keep explicit line breaks. Consume the rest of each line
// after the first symbol that doesn't fit, even if later symbols would.
template<StyledChar Char>
auto truncate_table_lines(const basic_styled_text<Char>& cell, std::size_t width)
  -> std::vector<basic_styled_text<Char>>
{
  using wrapper = styled_text_word_wrapper;
  auto tokens = std::vector<token>{};
  const auto records = wrapper::collect(cell, tokens);
  auto lines = std::vector<basic_styled_text<Char>>{};
  for (std::size_t first = 0; first < tokens.size();) {
    auto last      = first;
    auto remaining = width;
    while (last < tokens.size() && tokens[last].kind != token_kind::newline
           && tokens[last].columns <= remaining)
    { remaining -= tokens[last++].columns; }
    lines.push_back(wrapper::reconstruct(records, tokens, {first, last}, 0));
    while (last < tokens.size() && tokens[last].kind != token_kind::newline)
      ++last;
    first = last + 1;
  }
  return lines;
} // truncate_table_lines

} // tjg::color::detail
