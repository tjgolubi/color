/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/display_width.hpp>
#include "unicode_scalar.hpp"

namespace tjg::color::detail {
namespace {

enum class gcb {
  other, control, cr, extend, l, lf, lv, lvt, prepend, regional_indicator,
  spacingmark, t, v, zwj
};

enum class incb { none, consonant, extend, linker };

template<typename T>
struct property_range {
  std::uint32_t first, last;
  T value;
};

#include "GraphemeData.hpp"

template<typename T, std::size_t N>
auto property(const property_range<T> (&ranges)[N], std::uint32_t cp) noexcept -> T {
  const auto it = std::lower_bound(std::begin(ranges), std::end(ranges), cp,
    [](const auto& range, auto value) { return range.last < value; });
  return it != std::end(ranges) && it->first <= cp ? it->value : T{};
}

struct properties {
  gcb boundary;
  incb conjunct;
  bool pictograph;
};

auto classify(std::uint32_t cp) noexcept -> properties {
  if (cp >= 0x20 && cp < 0x7f)
    return {gcb::other, incb::none, false};
  if (cp == 0xffffffffu)
    return {gcb::control, incb::none, false};
  return {property(grapheme_breaks, cp), property(indic_conjuncts, cp),
          property(extended_pictographs, cp)};
}

auto is_control(gcb value) noexcept -> bool {
  return value == gcb::control || value == gcb::cr || value == gcb::lf;
}

struct break_state {
  gcb previous = gcb::other;
  bool odd_regional_indicators = false;
  bool pictograph_before_extends = false;
  bool zwj_after_pictograph = false;
  bool indic_linker = false;

  void append(properties p) noexcept {
    odd_regional_indicators =
      p.boundary == gcb::regional_indicator && !odd_regional_indicators;
    zwj_after_pictograph =
      p.boundary == gcb::zwj && pictograph_before_extends;
    pictograph_before_extends = p.pictograph
      || (p.boundary == gcb::extend && pictograph_before_extends);
    indic_linker = p.conjunct == incb::linker
                || (p.conjunct == incb::extend && indic_linker);
    previous = p.boundary;
  }

  // UAX #29 GB3–GB13, in rule order.
  auto joins(properties p) const noexcept -> bool {
    const auto next = p.boundary;
    if (previous == gcb::cr && next == gcb::lf)
      return true;
    if (is_control(previous) || is_control(next))
      return false;
    if (previous == gcb::l && (next == gcb::l || next == gcb::v
                          || next == gcb::lv || next == gcb::lvt))
      return true;
    if ((previous == gcb::lv || previous == gcb::v)
        && (next == gcb::v || next == gcb::t))
      return true;
    if ((previous == gcb::lvt || previous == gcb::t) && next == gcb::t)
      return true;
    if (next == gcb::extend || next == gcb::zwj || next == gcb::spacingmark
        || previous == gcb::prepend)
      return true;
    return (indic_linker && p.conjunct == incb::consonant)
        || (zwj_after_pictograph && p.pictograph)
        || (odd_regional_indicators && next == gcb::regional_indicator);
  }
};

template<TextCodeUnit Char>
auto prefix(std::basic_string_view<Char> text) noexcept
  -> std::pair<std::size_t, std::size_t>
{
  const auto first = unicode::decode(text);
  auto size = first.size;
  auto p = classify(first.value);
  break_state state;
  state.append(p);
  // Estimate a cluster using its first code point. Standalone combining
  // marks and controls occupy zero columns. Malformed units occupy one.
  const auto width = first.value != 0xffffffffu
                  && (is_control(p.boundary) || p.boundary == gcb::extend
                      || p.boundary == gcb::zwj) ? 0
                  : p.boundary == gcb::regional_indicator ? 2
                  : unicode::display_width_of(first.value);
  while (size < text.size()) {
    const auto next = unicode::decode(text.substr(size));
    p = classify(next.value);
    if (!state.joins(p))
      break;
    size += next.size;
    state.append(p);
  }
  return {size, width};
}

} // namespace

auto grapheme_prefix(std::u8string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>
{ return prefix(text); }

auto grapheme_prefix(std::u16string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>
{ return prefix(text); }

auto grapheme_prefix(std::u32string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>
{ return prefix(text); }

auto grapheme_prefix(std::wstring_view text) noexcept
  -> std::pair<std::size_t, std::size_t>
{ return prefix(text); }

} // tjg::color::detail
