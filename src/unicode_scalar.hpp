/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/bits/unicode.hpp>

#include <algorithm>

namespace tjg::color::detail::unicode {

template<typename Range, std::size_t N>
constexpr auto contains(const Range (&ranges)[N], std::uint32_t value)
  noexcept -> bool
{
  const auto it = std::lower_bound(std::begin(ranges), std::end(ranges), value,
    [](const Range& range, std::uint32_t cp) { return range.last < cp; });
  return it != std::end(ranges) && it->first <= value;
}

} // tjg::color::detail::unicode
