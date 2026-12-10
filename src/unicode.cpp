/// @copyright 2026 Terry Golubiewski, all rights reserved.
// Unicode algorithms adapted from {fmt}, copyright (c) 2012-present
// Victor Zverovich and {fmt} contributors. See the repository's license.
#include <tjg/color/bits/unicode.hpp>
#include "UnicodeData.hpp"

namespace tjg::color::detail::unicode {

namespace detail {

/// Looks up the low 16 bits of a code point in one plane's compressed table.
auto is_printable(uint16_t x, const singleton* singletons,
                         size_t singletons_size,
                         const unsigned char* singleton_lowers,
                         const unsigned char* normal, size_t normal_size)
  -> bool
{
  auto upper = x >> 8;
  auto lower_start = 0;
  for (size_t i = 0; i < singletons_size; ++i) {
    auto s = singletons[i];
    auto lower_end = lower_start + s.lower_count;
    if (upper < s.upper)
      break;
    if (upper == s.upper) {
      for (auto j = lower_start; j < lower_end; ++j) {
        if (singleton_lowers[j] == (x & 0xff))
          return false;
      }
    }
    lower_start = lower_end;
  }

  auto xsigned = static_cast<int>(x);
  auto current = true;
  for (size_t i = 0; i < normal_size; ++i) {
    auto v = static_cast<int>(normal[i]);
    auto len = ((v & 0x80) != 0) ? ((v & 0x7f) << 8) | normal[++i] : v;
    xsigned -= len;
    if (xsigned < 0)
      break;
    current = !current;
  }
  return current;
} // is_printable

} // detail

/**
 * Tests whether debug quoting treats a code point as printable.
 * The generated table marks ASCII space printable and excludes controls,
 * format characters, surrogates, private-use and unassigned code points, and
 * other separators. Values above U+10FFFF also return false.
 */
auto is_printable(uint32_t cp) -> bool {
  const auto lower = static_cast<uint16_t>(cp);
  if (cp < 0x10000) {
    return detail::is_printable(lower, detail::singletons0,
                                std::size(detail::singletons0),
                                detail::singletons0_lower, detail::normal0,
                                std::size(detail::normal0));
  }
  if (cp < 0x20000) {
    return detail::is_printable(lower, detail::singletons1,
                                std::size(detail::singletons1),
                                detail::singletons1_lower, detail::normal1,
                                std::size(detail::normal1));
  }
  for (const auto& range : detail::nonprintable_ranges) {
    if (range.first <= cp && cp < range.end)
      return false;
  }
  return cp < 0x110000;
} // is_printable(uint32_t)

} // tjg::color::detail::unicode
