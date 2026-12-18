/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/strutil.hpp>
#include "unicode_scalar.hpp"
#include "CaseData.hpp"
#include "WrapData.hpp"

#include <span>

namespace tjg::detail {

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto cluster_has(std::basic_string_view<Char> cluster,
                 cluster_property property) noexcept
  -> bool
{
  if (cluster.empty()) return false;
  if (property == cluster_property::punct) {
    const auto first = unicode::decode(cluster).value;
    return unicode::contains(unicode::punctuation, first);
  }

  auto found = false;
  while (!cluster.empty()) {
    const auto [cp, length] = unicode::decode(cluster);
    if (cp == unicode::invalid_code_point) return false;
    cluster.remove_prefix(length);
    const auto space = unicode::contains(unicode::wrap_spaces, cp);
    if (property == cluster_property::whitespace) {
      if (!space) return false;
      continue;
    }
    // Printable spacing excludes whitespace controls and line separators.
    if (space) {
      found |= property == cluster_property::printable &&
               cp >= 0x20 && cp != 0x85 && cp != 0x2028 && cp != 0x2029;
    }
    else if (!found) {
      found = unicode::is_printable(cp);
    }
  }
  return found || property == cluster_property::whitespace;
} // cluster_has

template auto cluster_has(std::u8string_view, cluster_property)  noexcept -> bool;
template auto cluster_has(std::u16string_view, cluster_property) noexcept -> bool;
template auto cluster_has(std::u32string_view, cluster_property) noexcept -> bool;

auto unicode_letter(char32_t cp) noexcept -> bool
{ return unicode::contains(unicode::letters, cp); }

namespace {

auto mapping(std::span<const unicode::case_mapping> table, char32_t cp)
  noexcept -> std::span<const char32_t>
{
  const auto entry = std::ranges::lower_bound(table, cp, {},
                                              &unicode::case_mapping::cp);
  if (entry == table.end() || entry->cp != cp) return {};
  return {unicode::case_units + entry->offset, entry->size};
}

template<TextCodeUnit Char>
void append_scalar(std::basic_string<Char>& output, char32_t cp) {
  auto out = std::back_inserter(output);
  if constexpr (std::same_as<Char, char8_t>)
    unicode::write_utf8_scalar<Char>(cp, out);
  else
    unicode::write_wide_scalar<Char>(cp, out);
}

template<TextCodeUnit Char>
void append_mapping(std::basic_string<Char>& output, char32_t cp,
                    std::span<const char32_t> replacement)
{
  if (replacement.empty()) {
    append_scalar(output, cp);
  }
  else {
    for (const auto unit : replacement)
      append_scalar(output, unit);
  }
}

template<TextCodeUnit Char>
auto cased_ahead(std::basic_string_view<Char> text,
                 std::span<const std::basic_string_view<Char>> later)
  noexcept -> bool
{
  for (;;) {
    while (!text.empty()) {
      const auto [cp, size] = unicode::decode(text);
      if (!unicode::contains(unicode::case_ignorable, cp))
        return unicode::contains(unicode::cased, cp);
      text.remove_prefix(size);
    }
    if (later.empty()) return false;
    text = later.front();
    later = later.subspan(1);
  }
} // cased_ahead

template<TextCodeUnit Char>
auto read_case_unit(std::basic_string_view<Char> text) noexcept
  -> unicode::utf8_character
{
  if constexpr (CharType<Char>) return {unsigned_value(text.front()), 1};
  else return unicode::decode(text);
}

template<TextCodeUnit Char>
void capitalize_spans(std::span<const std::basic_string_view<Char>> spans,
                      std::span<std::basic_string<Char>> output,
                      std::span<const std::basic_string_view<Char>> words)
{
  auto capitalized = false;
  for (auto i = std::size_t{0}; i != spans.size(); ++i) {
    auto text = spans[i];
    auto& result = output[i];
    result.reserve(text.size());
    while (!text.empty()) {
      const auto [cp, size] = read_case_unit(text);
      while (!words.empty()
             && text.data() >= words.front().data() + words.front().size())
      {
        words = words.subspan(1);
        capitalized = false;
      }
      const auto in_word = !words.empty() && text.data() >= words.front().data();
      const auto unit = text.substr(0, size);
      if constexpr (CharType<Char>) {
        if (in_word && !capitalized && ascii_letter(unit.front())) {
          result.push_back(tjg::to_upper(unit.front()));
          capitalized = true;
        }
        else {
          result.append(unit);
        }
      }
      else {
        if (in_word && !capitalized && unicode::contains(unicode::cased, cp)) {
          auto replacement = mapping(unicode::titlecase, cp);
          if (replacement.empty()) replacement = mapping(unicode::uppercase, cp);
          append_mapping(result, cp, replacement);
          capitalized = true;
        }
        else {
          result.append(unit);
        }
      }
      text.remove_prefix(size);
    }
  }
} // capitalize_spans

// Keep malformed code units distinct from every scalar, including U+FFFD.
using comparison_unit = std::uint64_t;
constexpr comparison_unit malformed_base = 0x110000;

auto combining_class(comparison_unit cp) noexcept -> unsigned {
  const auto ranges = std::span{unicode::combining_classes};
  const auto range  = std::ranges::lower_bound(ranges, cp, {},
                                              &unicode::combining_range::last);
  return range != ranges.end() && range->first <= cp ? range->value : 0;
}

void append_decomposition(std::vector<comparison_unit>& output,
                          comparison_unit cp)
{
  // Hangul syllables have an algorithmic canonical decomposition.
  if (cp >= 0xac00 && cp <= 0xd7a3) {
    const auto index = cp - 0xac00;
    output.push_back(0x1100 + index / 588);
    output.push_back(0x1161 + index % 588 / 28);
    if (const auto tail = index % 28; tail != 0)
      output.push_back(0x11a7 + tail);
    return;
  }
  if (cp < malformed_base) {
    const auto parts = mapping(unicode::canonical_decomposition,
                               static_cast<char32_t>(cp));
    if (!parts.empty()) {
      output.insert(output.end(), parts.begin(), parts.end());
      return;
    }
  }
  output.push_back(cp);
} // append_decomposition

void reorder_combining_marks(std::vector<comparison_unit>& text) {
  auto first = text.begin();
  for (auto it = first; it != text.end(); ++it) {
    if (combining_class(*it) == 0) {
      if (it - first > 1)
        std::ranges::stable_sort(first, it, {}, combining_class);
      first = it + 1;
    }
  }
  if (text.end() - first > 1)
    std::ranges::stable_sort(first, text.end(), {}, combining_class);
} // reorder_combining_marks

template<TextCodeUnit Char>
auto canonical_fold(std::basic_string_view<Char> text)
  -> std::vector<comparison_unit>
{
  auto decomposed = std::vector<comparison_unit>{};
  decomposed.reserve(text.size());
  while (!text.empty()) {
    const auto [cp, size] = unicode::decode(text);
    if (cp == unicode::invalid_code_point)
      decomposed.push_back(malformed_base + static_cast<std::uint32_t>(text[0]));
    else
      append_decomposition(decomposed, cp);
    text.remove_prefix(size);
  }
  reorder_combining_marks(decomposed);

  auto folded = std::vector<comparison_unit>{};
  folded.reserve(decomposed.size());
  for (const auto cp : decomposed) {
    const auto replacement = cp < malformed_base
                  ? mapping(unicode::case_fold, static_cast<char32_t>(cp))
                  : std::span<const char32_t>{};
    if (replacement.empty()) {
      folded.push_back(cp);
    }
    else {
      for (const auto unit : replacement)
        append_decomposition(folded, unit);
    }
  }
  reorder_combining_marks(folded);
  return folded;
} // canonical_fold

} // local

template<TextCodeUnit Char>
void convert_case_spans(std::span<const std::basic_string_view<Char>> spans,
                        std::span<std::basic_string<Char>> output,
                        std::span<const std::basic_string_view<Char>> words,
                        case_operation operation)
{
  if (operation == case_operation::capitalize) {
    capitalize_spans(spans, output, words);
    return;
  }
  const auto upper = operation == case_operation::upper;
  auto preceded_by_cased = false;
  const auto table = upper
    ? std::span<const unicode::case_mapping>{unicode::uppercase}
    : std::span<const unicode::case_mapping>{unicode::lowercase};
  for (auto i = std::size_t{0}; i != spans.size(); ++i) {
    auto text = spans[i];
    auto& result = output[i];
    result.reserve(text.size());
    if constexpr (CharType<Char>) {
      for (auto unit : text)
        result.push_back(upper ? tjg::to_upper(unit) : tjg::to_lower(unit));
    }
    else {
      while (!text.empty()) {
        const auto [cp, size] = unicode::decode(text);
        const auto original = text.substr(0, size);
        text.remove_prefix(size);
        if (cp == unicode::invalid_code_point)
          result.append(original);
        else if (!upper && cp == 0x03a3 && preceded_by_cased
                 && !cased_ahead(text, spans.subspan(i + 1)))
          append_scalar(result, 0x03c2);
        else
          append_mapping(result, cp, mapping(table, cp));

        if (!upper && !unicode::contains(unicode::case_ignorable, cp))
          preceded_by_cased = unicode::contains(unicode::cased, cp);
      }
    }
  }
} // convert_case_spans

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto convert_case(std::basic_string_view<Char> text, case_operation operation)
  -> std::basic_string<Char>
{
  auto output = std::basic_string<Char>{};
  const auto words = operation == case_operation::capitalize
              ? split_words(text) : std::vector<std::basic_string_view<Char>>{};
  convert_case_spans<Char>({&text, 1}, {&output, 1}, words, operation);
  return output;
}

template<TextCodeUnit Char>
  requires (!CharType<Char>)
auto compare_folded(std::basic_string_view<Char> lhs,
                    std::basic_string_view<Char> rhs)
  -> std::strong_ordering
{
  const auto left  = canonical_fold(lhs);
  const auto right = canonical_fold(rhs);
  return std::lexicographical_compare_three_way(left.begin(), left.end(),
                                                right.begin(), right.end());
} // compare_folded

template void convert_case_spans<char>(
  std::span<const std::basic_string_view<char>>, std::span<std::basic_string<char>>,
  std::span<const std::basic_string_view<char>>, case_operation);

template void convert_case_spans<wchar_t>(
  std::span<const std::basic_string_view<wchar_t>>, std::span<std::basic_string<wchar_t>>,
  std::span<const std::basic_string_view<wchar_t>>, case_operation);

template void convert_case_spans<char8_t>(
  std::span<const std::basic_string_view<char8_t>>, std::span<std::basic_string<char8_t>>,
  std::span<const std::basic_string_view<char8_t>>, case_operation);

template void convert_case_spans<char16_t>(
  std::span<const std::basic_string_view<char16_t>>, std::span<std::basic_string<char16_t>>,
  std::span<const std::basic_string_view<char16_t>>, case_operation);

template void convert_case_spans<char32_t>(
  std::span<const std::basic_string_view<char32_t>>, std::span<std::basic_string<char32_t>>,
  std::span<const std::basic_string_view<char32_t>>, case_operation);

template auto convert_case(std::u8string_view,  case_operation) -> std::u8string;
template auto convert_case(std::u16string_view, case_operation) -> std::u16string;
template auto convert_case(std::u32string_view, case_operation) -> std::u32string;
template auto compare_folded(std::u8string_view, std::u8string_view)
  -> std::strong_ordering;
template auto compare_folded(std::u16string_view, std::u16string_view)
  -> std::strong_ordering;
template auto compare_folded(std::u32string_view, std::u32string_view)
  -> std::strong_ordering;

} // tjg::detail
