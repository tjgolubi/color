/// @file
/// Plain-text classification, splitting, trimming, matching, and alignment.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/display_width.hpp>
#include <tjg/utf_transcode.hpp>
#include <tjg/bits/unicode.hpp>
#include <tjg/color/bits/error-support.hpp>

#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <iterator>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <cstddef>
#include <cstdint>

namespace tjg {

namespace detail {

template<typename Text>
using strutil_view =
                  decltype(std::basic_string_view{std::declval<const Text&>()});

template<typename Text>
concept StringInput = requires(const Text& text) {
  std::basic_string_view{text};
  requires TextCodeUnit<typename strutil_view<Text>::value_type>;
};

template<typename Text>
concept BorrowableString = StringInput<Text>
      && (std::is_lvalue_reference_v<Text> || std::ranges::borrowed_range<Text>
                                           || std::is_pointer_v<Text>);

template<StringInput Text>
using strutil_char = typename strutil_view<Text>::value_type;

template<typename Text>
concept UtfString = StringInput<Text> && !CharType<strutil_char<Text>>;

template<TextCodeUnit Char>
using strutil_unit =
        std::conditional_t<CharType<Char>, Char, std::basic_string_view<Char>>;

enum class cluster_property { printable, graph, whitespace, punct };

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto cluster_has(std::basic_string_view<Char> cluster,
                 cluster_property property) noexcept -> bool;

auto unicode_letter(char32_t cp) noexcept -> bool;

template<CharType Char>
constexpr auto unsigned_value(Char c) noexcept
{ return static_cast<std::make_unsigned_t<Char>>(c); }

template<CharType Char>
constexpr auto ascii_letter(Char c) noexcept -> bool {
  return (c >= Char{'a'} && c <= Char{'z'})
      || (c >= Char{'A'} && c <= Char{'Z'});
}

template<UtfString Text>
auto classify(const Text& text, cluster_property property) noexcept -> bool {
  const auto view = std::basic_string_view{text};
  return !view.empty() && grapheme_prefix(view).first == view.size()
                       && cluster_has(view, property);
}

template<TextCodeUnit Char>
constexpr auto predicate_unit(display_symbol<Char> symbol) noexcept
  -> strutil_unit<Char>
{
  if constexpr (CharType<Char>) return symbol.text.front();
  else return symbol.text;
}

template<TextCodeUnit Char>
constexpr auto first_scalar(display_symbol<Char> symbol) noexcept -> char32_t {
  if constexpr (CharType<Char>) return unsigned_value(symbol.text.front());
  else return unicode::decode(symbol.text).value;
}

template<TextCodeUnit Char>
constexpr auto letter(display_symbol<Char> symbol) noexcept -> bool {
  if constexpr (CharType<Char>) return ascii_letter(symbol.text.front());
  else return unicode_letter(first_scalar(symbol));
}

} // detail

/// Tests for ASCII space, ASCII graphic characters, or a non-ASCII code unit.
template<CharType Char>
[[nodiscard]] constexpr auto is_printable(Char c) noexcept -> bool {
  const auto value = detail::unsigned_value(c);
  return value >= 0x20 && value != 0x7f;
}

/// Tests whether a narrow or wide code unit is printable and other than space.
template<CharType Char>
[[nodiscard]] constexpr auto is_graph(Char c) noexcept -> bool
{ return is_printable(c) && c != Char{' '}; }

/// Tests for space, tab, newline, vertical tab, form feed, or carriage return.
template<CharType Char>
[[nodiscard]] constexpr auto is_whitespace(Char c) noexcept -> bool
{ return c == Char{' '} || (c >= Char{'\t'} && c <= Char{'\r'}); }

/// Tests for ASCII punctuation, including the ASCII symbols used by ispunct.
template<CharType Char>
[[nodiscard]] constexpr auto is_punct(Char c) noexcept -> bool {
  return (c >= Char{'!'} && c <= Char{'/'})
      || (c >= Char{':'} && c <= Char{'@'})
      || (c >= Char{'['} && c <= Char{'`'})
      || (c >= Char{'{'} && c <= Char{'~'});
}

/// Tests whether one well-formed UTF grapheme contains a printable scalar.
/// Printable spacing counts, including an ordinary space or U+00A0.
template<detail::UtfString Text>
[[nodiscard]] auto is_printable(const Text& cluster) noexcept -> bool
{ return detail::classify(cluster, detail::cluster_property::printable); }

/// Tests whether one well-formed UTF grapheme contains graphical text.
/// Printable spacing alone does not count. A combining mark can count.
template<detail::UtfString Text>
[[nodiscard]] auto is_graph(const Text& cluster) noexcept -> bool
{ return detail::classify(cluster, detail::cluster_property::graph); }

/// Tests whether every scalar in one well-formed UTF grapheme has the
/// Unicode White_Space property. CRLF and U+00A0 qualify.
template<detail::UtfString Text>
[[nodiscard]] auto is_whitespace(const Text& cluster) noexcept -> bool
{ return detail::classify(cluster, detail::cluster_property::whitespace); }

/// Tests whether one well-formed UTF grapheme starts with Unicode punctuation.
template<detail::UtfString Text>
[[nodiscard]] auto is_punct(const Text& cluster) noexcept -> bool
{ return detail::classify(cluster, detail::cluster_property::punct); }

namespace detail {

template<TextCodeUnit Char>
constexpr auto whitespace(display_symbol<Char> symbol) noexcept -> bool {
  if constexpr (CharType<Char>) return is_whitespace(symbol.text.front());
  else return cluster_has(symbol.text, cluster_property::whitespace);
}

template<TextCodeUnit Char>
constexpr auto punctuation(display_symbol<Char> symbol) noexcept -> bool {
  if constexpr (CharType<Char>) return is_punct(symbol.text.front());
  else return cluster_has(symbol.text, cluster_property::punct);
}

template<TextCodeUnit Char>
constexpr auto breakable_space(display_symbol<Char> symbol) noexcept -> bool {
  if constexpr (CharType<Char>) return whitespace(symbol);
  else return first_scalar(symbol) != 0x00a0 && whitespace(symbol);
}

template<TextCodeUnit Char, typename Symbols, typename Delimiter>
constexpr auto split_at(std::basic_string_view<Char> text,
                        const Symbols& symbols, Delimiter delimiter,
                        bool keep_empty)
  -> std::vector<std::basic_string_view<Char>>
{
  auto result = std::vector<std::basic_string_view<Char>>{};
  auto start  = std::size_t{0};
  const auto end = symbols.end();
  for (auto it = symbols.begin(); it != end; ++it) {
    const auto unit = *it;
    if (!delimiter(it, end)) continue;
    const auto offset = static_cast<std::size_t>(unit.text.data() - text.data());
    if (keep_empty || offset != start)
      result.push_back(text.substr(start, offset - start));
    start = offset + unit.text.size();
  }
  if (keep_empty || start != text.size())
    result.push_back(text.substr(start));
  return result;
} // split_at

template<TextCodeUnit Char, typename Delimiter>
constexpr auto split_at(std::basic_string_view<Char> text, Delimiter delimiter,
                        bool keep_empty)
{
  return split_at(text, make_display_symbols(text),
                  std::move(delimiter), keep_empty);
}

template<TextCodeUnit Char>
struct trim_space {
  constexpr auto operator()(strutil_unit<Char> unit) const noexcept -> bool {
    if constexpr (CharType<Char>) return is_whitespace(unit);
    else return cluster_has(unit, cluster_property::whitespace);
  }
};

template<TextCodeUnit Char, typename Symbols>
constexpr auto word_views(std::basic_string_view<Char> text,
                          const Symbols& symbols)
{
  auto previous_letter = false;
  return split_at(text, symbols,
    [&](auto it, auto end) {
      const auto symbol = *it;
      const auto cp = detail::first_scalar(symbol);
      const auto left = previous_letter;
      previous_letter = detail::letter(symbol);
      const auto apostrophe = cp == '\'' || (!CharType<Char> && cp == 0x2019);
      const auto hyphen = cp == '-'
                       || (!CharType<Char> && (cp == 0x2010 || cp == 0x2011));
      if (apostrophe || hyphen) {
        const auto next  = std::next(it);
        const auto right = next != end && detail::letter(*next);
        return apostrophe ? !(left || right) : !(left && right);
      }
      const auto control = cp < 0x20 || cp == 0x7f
                        || (!CharType<Char> && cp >= 0x80 && cp <= 0x9f);
      if constexpr (!CharType<Char>)
        if (cp == 0x00a0) return false;
      return control || detail::breakable_space(symbol)
                     || detail::punctuation(symbol);
    }, false);
} // word_views

} // detail

/**
 * Splits on whitespace and omits empty fields.
 *
 * U+00A0 stays in the field for UTF input. Returned views borrow `text`.
 * Keep its storage valid while using the views.
 */
template<detail::BorrowableString Text>
[[nodiscard]] constexpr auto split(Text&& text) {
  return detail::split_at(std::basic_string_view{text},
    [](auto it, auto) { return detail::breakable_space(*it); }, false);
}

/**
 * Splits where `predicate` returns true and omits empty fields.
 *
 * The predicate receives a code unit for char and wchar_t, or a view of one
 * UTF grapheme. Returned views borrow `text`.
 */
template<detail::BorrowableString Text, typename Predicate>
  requires std::predicate<Predicate&,
                          detail::strutil_unit<detail::strutil_char<Text>>>
[[nodiscard]] constexpr auto split(Text&& text, Predicate predicate) {
  return detail::split_at(std::basic_string_view{text},
    [&](auto it, auto) { return predicate(detail::predicate_unit(*it)); },
    false);
}

/**
 * Splits on an exact code-unit or UTF grapheme delimiter.
 *
 * Empty fields are retained, including a trailing field. Returned views
 * borrow `text`.
 */
template<detail::BorrowableString Text>
[[nodiscard]] constexpr
auto split(Text&& text,
           detail::strutil_unit<detail::strutil_char<Text>> delimiter)
{
  return detail::split_at(std::basic_string_view{text},
        [=](auto it, auto) { return detail::predicate_unit(*it) == delimiter; },
        true);
}

/**
 * Splits into borrowed word views, omitting empty fields.
 *
 * Breaks at whitespace, punctuation, and controls. An apostrophe next to a
 * letter and a hyphen between letters stay with the word. U+00A0 stays in
 * the word for UTF input.
 */
template<detail::BorrowableString Text>
[[nodiscard]] constexpr auto split_words(Text&& text) {
  using Char = detail::strutil_char<Text>;
  const auto view = std::basic_string_view{text};
  return detail::word_views<Char>(view, make_display_symbols(view));
} // split_words

/// Returns a borrowed view with the leading units selected by `predicate`
/// removed. The default predicate selects whitespace.
template<detail::BorrowableString Text,
         typename Predicate = detail::trim_space<detail::strutil_char<Text>>>
  requires std::predicate<Predicate&,
                          detail::strutil_unit<detail::strutil_char<Text>>>
[[nodiscard]] constexpr auto ltrim(Text&& text, Predicate predicate = {}) {
  auto view   = std::basic_string_view{text};
  auto length = std::size_t{0};
  for (const auto symbol : make_display_symbols(view)) {
    if (!predicate(detail::predicate_unit(symbol))) break;
    length += symbol.text.size();
  }
  return view.substr(length);
} // ltrim

/// Returns a borrowed view with the trailing units selected by `predicate`
/// removed. The default predicate selects whitespace.
template<detail::BorrowableString Text,
         typename Predicate = detail::trim_space<detail::strutil_char<Text>>>
  requires std::predicate<Predicate&,
                          detail::strutil_unit<detail::strutil_char<Text>>>
[[nodiscard]] constexpr auto rtrim(Text&& text, Predicate predicate = {}) {
  const auto view = std::basic_string_view{text};
  auto length   = std::size_t{0};
  auto retained = std::size_t{0};
  for (const auto symbol : make_display_symbols(view)) {
    length += symbol.text.size();
    if (!predicate(detail::predicate_unit(symbol))) retained = length;
  }
  return view.substr(0, retained);
} // rtrim

/**
 * Returns a borrowed view with units selected by `predicate` removed from
 * both ends.
 *
 * The predicate receives one code unit or a view of one UTF grapheme. The
 * default selects whitespace, including U+00A0 for UTF input.
 */
template<detail::BorrowableString Text,
         typename Predicate = detail::trim_space<detail::strutil_char<Text>>>
  requires std::predicate<Predicate&,
                          detail::strutil_unit<detail::strutil_char<Text>>>
[[nodiscard]] constexpr auto trim(Text&& text, Predicate predicate = {})
{ return rtrim(ltrim(text, std::ref(predicate)), std::ref(predicate)); }

/// The matching prefix length and code-unit boundaries of the two inputs.
struct match_length_result {
  std::size_t count{};      ///< Matched code units or UTF grapheme clusters.
  std::size_t lhs_offset{}; ///< Left input's code units in the matched prefix.
  std::size_t rhs_offset{}; ///< Right input's code units in the matched prefix.
};

namespace detail {

template<typename Left, typename Right, typename Equal>
constexpr auto match_symbols(const Left& left, const Right& right, Equal& equal)
  -> match_length_result
{
  const auto left_end  = left.end();
  const auto right_end = right.end();
  auto result = match_length_result{};
  auto r = right.begin();
  for (auto l = left.begin(); l != left_end && r != right_end; ++l, ++r) {
    const auto lhs_symbol = *l;
    const auto rhs_symbol = *r;
    if (!equal(detail::predicate_unit(lhs_symbol),
               detail::predicate_unit(rhs_symbol)))
    { break; }
    ++result.count;
    result.lhs_offset += lhs_symbol.text.size();
    result.rhs_offset += rhs_symbol.text.size();
  }
  return result;
} // match_symbols

} // detail

/**
 * Counts matching prefix units and returns both code-unit offsets.
 *
 * The comparator receives two code units or two UTF grapheme views and
 * returns true on a match. It defaults to exact equality. With a custom
 * comparator, matching graphemes can consume different numbers of code units.
 */
template<detail::StringInput Text, typename Equal = std::equal_to<>>
  requires std::predicate<Equal&,
                          detail::strutil_unit<detail::strutil_char<Text>>,
                          detail::strutil_unit<detail::strutil_char<Text>>>
[[nodiscard]] constexpr
auto match_length(const Text& lhs,
                  std::type_identity_t<detail::strutil_view<Text>> rhs,
                  Equal equal = {})
  -> match_length_result
{
  return detail::match_symbols(make_display_symbols(std::basic_string_view{lhs}),
                               make_display_symbols(rhs), equal);
} // match_length

/// Uppercases one ASCII letter and leaves every other code unit unchanged.
template<CharType Char>
[[nodiscard]] constexpr auto to_upper(Char c) noexcept -> Char {
  return c >= Char{'a'} && c <= Char{'z'}
         ? static_cast<Char>(c - Char{'a'} + Char{'A'}) : c;
}

/// Lowercases one ASCII letter and leaves every other code unit unchanged.
template<CharType Char>
[[nodiscard]] constexpr auto to_lower(Char c) noexcept -> Char {
  return c >= Char{'A'} && c <= Char{'Z'}
         ? static_cast<Char>(c - Char{'A'} + Char{'a'}) : c;
}

namespace detail {

enum class case_operation { upper, lower, capitalize };

template<TextCodeUnit Char>
void convert_case_spans(std::span<const std::basic_string_view<Char>> spans,
                        std::span<std::basic_string<Char>> output,
                        std::span<const std::basic_string_view<Char>> words,
                        case_operation operation);

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto convert_case(std::basic_string_view<Char> text, case_operation operation)
  -> std::basic_string<Char>;

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto compare_folded(std::basic_string_view<Char> lhs,
                    std::basic_string_view<Char> rhs) -> std::strong_ordering;

template<case_operation Operation, TextCodeUnit Char>
constexpr auto string_case(std::basic_string_view<Char> text)
  -> std::basic_string<Char>
{
  if constexpr (!CharType<Char>) {
    return convert_case(text, Operation);
  }
  else {
    auto result = std::basic_string<Char>{text};
    if constexpr (Operation == case_operation::capitalize) {
      for (const auto word : split_words(text)) {
        const auto first = std::ranges::find_if(word, ascii_letter<Char>);
        if (first != word.end()) {
          result[static_cast<std::size_t>(&*first - text.data())]
                                                        = tjg::to_upper(*first);
        }
      }
    }
    else {
      for (auto& unit : result) {
        if constexpr (Operation == case_operation::upper)
          unit = tjg::to_upper(unit);
        else
          unit = tjg::to_lower(unit);
      }
    }
    return result;
  }
} // string_case

} // detail

/// Returns an owning uppercase string in the input encoding.
/// UTF input uses default Unicode mappings, which may expand a character.
/// Narrow and wide inputs use ASCII mappings. Malformed UTF units are copied.
template<detail::StringInput Text>
[[nodiscard]] constexpr auto to_upper(const Text& text) {
  return detail::string_case<detail::case_operation::upper>(
                                                 std::basic_string_view{text});
}

/// Returns an owning lowercase string in the input encoding.
/// UTF input uses default Unicode mappings, including Greek final sigma.
/// Narrow and wide inputs use ASCII mappings. Malformed UTF units are copied.
template<detail::StringInput Text>
[[nodiscard]] constexpr auto to_lower(const Text& text) {
  return detail::string_case<detail::case_operation::lower>(
                                                 std::basic_string_view{text});
}

/// Returns an owning string that titlecases the first cased character of each
/// word and preserves the remainder. Word boundaries follow split_words().
template<detail::StringInput Text>
[[nodiscard]] constexpr auto capitalize(const Text& text) {
  return detail::string_case<detail::case_operation::capitalize>(
                                                 std::basic_string_view{text});
}

/// Orders two code units after lowercasing their ASCII letters.
template<CharType Char>
[[nodiscard]] constexpr
auto compare_caseless(Char lhs, Char rhs) noexcept -> std::strong_ordering {
  using traits = std::char_traits<Char>;
  const auto l = tjg::to_lower(lhs);
  const auto r = tjg::to_lower(rhs);
  if (traits::lt(l, r)) return std::strong_ordering::less;
  if (traits::lt(r, l)) return std::strong_ordering::greater;
  return std::strong_ordering::equal;
} // compare_caseless

/**
 * Orders two strings lexicographically after case folding.
 *
 * Narrow and wide inputs fold ASCII letters. UTF inputs use canonical
 * decomposition, full default case folding, and canonical decomposition
 * again. Malformed units sort after Unicode scalars by original unit value.
 */
template<detail::StringInput Text>
[[nodiscard]] constexpr
auto compare_caseless(const Text& left,
                      std::type_identity_t<detail::strutil_view<Text>> rhs)
  -> std::strong_ordering
{
  using Char = detail::strutil_char<Text>;
  const auto lhs = std::basic_string_view{left};
  if constexpr (!CharType<Char>) {
    return detail::compare_folded(lhs, rhs);
  }
  else {
    const auto count = std::min(lhs.size(), rhs.size());
    for (auto i = std::size_t{0}; i < count; ++i) {
      const auto order = tjg::compare_caseless(lhs[i], rhs[i]);
      if (order != 0) return order;
    }
    return lhs.size() <=> rhs.size();
  }
} // compare_caseless

namespace detail {

template<TextCodeUnit Char>
inline constexpr Char space_pad[] = {Char{' '}};

template<TextCodeUnit Char>
constexpr auto default_pad() noexcept -> strutil_unit<Char> {
  if constexpr (CharType<Char>) return Char{' '};
  else return {space_pad<Char>, 1};
}

template<TextCodeUnit Char>
constexpr auto pad_is_valid(std::basic_string_view<Char> pad) noexcept -> bool {
  if (pad.size() == 1 && pad.front() == Char{' '}) return true;
  if (pad.empty()) return false;
  const auto [units, columns] = grapheme_prefix(pad);
  if (units != pad.size() || columns != 1) return false;
  while (!pad.empty()) {
    const auto scalar = unicode::decode(pad);
    if (scalar.value == unicode::invalid_code_point) return false;
    pad.remove_prefix(scalar.size);
  }
  return true;
} // pad_is_valid

enum class justification { left, right, center };

template<TextCodeUnit Char>
constexpr void validate_pad(strutil_unit<Char> pad) {
  if constexpr (!CharType<Char>) {
    if (!pad_is_valid(pad))
      tjg::detail::Throw(std::invalid_argument{
        "padding must be one grapheme of width 1"});
  }
}

constexpr auto left_padding(justification align, std::size_t padding) noexcept
  -> std::size_t
{
  return align == justification::right  ? padding
       : align == justification::center ? padding / 2 : 0;
}

template<TextCodeUnit Char>
auto padding_text(std::size_t count, strutil_unit<Char> pad)
  -> std::basic_string<Char>
{
  if constexpr (CharType<Char>) {
    return std::basic_string<Char>(count, pad);
  }
  else {
    auto result = std::basic_string<Char>{};
    if (count > result.max_size() / pad.size())
      tjg::detail::Throw(std::length_error{"padding exceeds string capacity"});
    result.reserve(count * pad.size());
    for (auto i = std::size_t{0}; i < count; ++i) result.append(pad);
    return result;
  }
}

template<justification Align, TextCodeUnit Char>
constexpr auto justify(std::basic_string_view<Char> text, std::size_t width,
                       strutil_unit<Char> pad) -> std::basic_string<Char>
{
  validate_pad<Char>(pad);
  const auto columns = display_width(text);
  if (columns >= width) return std::basic_string<Char>{text};
  const auto padding = width - columns;
  const auto left = left_padding(Align, padding);
  auto result = std::basic_string<Char>{};
  if constexpr (CharType<Char>) {
    result.reserve(width);
    result.append(left, pad);
    result.append(text);
    result.append(padding - left, pad);
  } else {
    if (padding > (result.max_size() - text.size()) / pad.size())
      tjg::detail::Throw(std::length_error{"padding exceeds string capacity"});
    result.reserve(text.size() + padding * pad.size());
    for (auto i = std::size_t{0}; i < left; ++i) result.append(pad);
    result.append(text);
    for (auto i = left; i < padding; ++i) result.append(pad);
  }
  return result;
} // justify

} // detail

/**
 * Returns an owning string padded on the right to at least `width` columns.
 *
 * `pad` defaults to space. For UTF input it must be one well-formed
 * grapheme that occupies one column on its own. A pad can join adjacent
 * text when the result is remeasured.
 * @throws std::invalid_argument If the UTF pad is invalid, even when the
 *     input already fills the requested width.
 */
template<detail::StringInput Text>
[[nodiscard]] constexpr
auto left_justify(const Text& text, std::size_t width,
                  detail::strutil_unit<detail::strutil_char<Text>> pad
                            = detail::default_pad<detail::strutil_char<Text>>())
{
  return detail::justify<detail::justification::left>(
                                      std::basic_string_view{text}, width, pad);
}

/// Returns an owning string padded on the left to at least `width` columns.
/// Uses the same pad validation and width rules as left_justify().
template<detail::StringInput Text>
[[nodiscard]] constexpr
auto right_justify(const Text& text, std::size_t width,
                   detail::strutil_unit<detail::strutil_char<Text>> pad
                            = detail::default_pad<detail::strutil_char<Text>>())
{
  return detail::justify<detail::justification::right>(
                                      std::basic_string_view{text}, width, pad);
}

/// Centers text in an owning string of at least `width` columns.
/// Uses the same pad rules as left_justify(). An odd extra pad goes on the
/// right.
template<detail::StringInput Text>
[[nodiscard]] constexpr
auto center(const Text& text, std::size_t width,
            detail::strutil_unit<detail::strutil_char<Text>> pad
                            = detail::default_pad<detail::strutil_char<Text>>())
{
  return detail::justify<detail::justification::center>(
                                      std::basic_string_view{text}, width, pad);
}

} // tjg
