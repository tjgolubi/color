/**
 * @file
 * Unicode lookup, UTF-8 decoding, text measurement, and debug quoting.
 *
 * Adapted from {fmt}, copyright (c) 2012-present Victor Zverovich and {fmt}
 * contributors. Distributed under the repository's license.
 */

#pragma once

#include "EastAsianWidth.hpp"

#include <tjg/bits/error-support.hpp>
#include <tjg/utility.hpp>

#include <string_view>
#include <iterator>
#include <type_traits>
#include <utility>

#include <cstdint>
#include <cstddef>

namespace tjg::detail::unicode {

using std::size_t;
using std::uint16_t;
using std::uint32_t;

inline constexpr char32_t invalid_code_point = static_cast<char32_t>(-1);

/**
 * Returns the estimated display width of a code point.
 * @return Two columns for code points in the generated wide ranges and one
 *         column for every other value.
 */
constexpr inline auto display_width_of(char32_t cp) noexcept -> size_t {
  if (cp < 0x1100)
    return 1;
  size_t lo = 0;
  const auto& ranges = detail::wide_ranges;
  auto hi = std::size(ranges);
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    if (cp < ranges[mid].first)
      hi = mid;
    else if (cp > ranges[mid].last)
      lo = mid + 1;
    else
      return 2;
  }
  return 1;
} // display_width_of

auto is_printable(char32_t cp) -> bool;

/// The result of decoding one Unicode scalar.
struct utf8_character {
  char32_t value; ///< Unicode scalar or `invalid_code_point` on error.
  size_t size;    ///< Number of input code units consumed.
};

/**
 * Decodes the first UTF-8 sequence in a string view.
 * @pre The input is nonempty.
 * @return The decoded scalar value and its byte count. A malformed or
 *         truncated input returns `invalid_code_point` and consumes one byte.
 */
template<typename Char>
  requires std::same_as<Char, char> || std::same_as<Char, char8_t>
constexpr auto decode_utf8(std::basic_string_view<Char> input) noexcept
  -> utf8_character
{
  TJG_EXPECTS(!input.empty(), "unicode::decode_utf8: empty input");
  const auto first = static_cast<unsigned char>(input[0]);
  if (first < 0x80)
    return {first, 1};
  const size_t count = first >= 0xc2 && first <= 0xdf ? 2
                     : first >= 0xe0 && first <= 0xef ? 3
                     : first >= 0xf0 && first <= 0xf4 ? 4
                                                      : 0;
  if (count == 0 || input.size() < count)
    return {invalid_code_point, 1};
  char32_t value = first & (0x7fu >> count);
  for (size_t i = 1; i < count; ++i) {
    const auto byte = static_cast<unsigned char>(input[i]);
    if ((byte & 0xc0u) != 0x80u)
      return {invalid_code_point, 1};
    value = (value << 6) | (byte & 0x3fu);
  }
  if ((count == 2 && value <    0x80) || (count == 3 && value < 0x800)
   || (count == 4 && value < 0x10000) || value > 0x10ffff
   || (value >= 0xd800 && value <= 0xdfff))
    return {invalid_code_point, 1};
  return {value, count};
} // decode_utf8

template<typename Char>
  requires std::same_as<Char, char> || std::same_as<Char, char8_t>
constexpr auto decode(std::basic_string_view<Char> text) noexcept
  -> utf8_character
{
  if constexpr (std::same_as<Char, char>) {
    TJG_EXPECTS(!text.empty(), "unicode::decode: empty input");
    return {static_cast<unsigned char>(text.front()), 1};
  } else {
    return decode_utf8(text);
  }
}

template<TextCodeUnit Char>
  requires std::same_as<Char, wchar_t> || std::same_as<Char, char16_t>
        || std::same_as<Char, char32_t>
constexpr auto decode(std::basic_string_view<Char> text) noexcept
  -> utf8_character
{
  static_assert(!std::same_as<Char, wchar_t>
                || sizeof(wchar_t) == 2 || sizeof(wchar_t) == 4);
  using unsigned_unit = std::make_unsigned_t<Char>;
  auto cp = static_cast<char32_t>(static_cast<unsigned_unit>(text.front()));
  if constexpr (std::same_as<Char, char16_t>
                || (std::same_as<Char, wchar_t> && sizeof(wchar_t) == 2)) {
    if (cp >= 0xd800 && cp <= 0xdbff && text.size() > 1) {
      const auto low = static_cast<unsigned_unit>(text[1]);
      if (low >= 0xdc00 && low <= 0xdfff)
        return {0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00, 2};
    }
  }
  if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
    cp = invalid_code_point;
  return {cp, 1};
}

template<typename Char, typename OutputIt>
constexpr auto write_utf8_scalar(char32_t cp, OutputIt out) -> OutputIt {
  if (cp < 0x80) {
    *out++ = static_cast<Char>(cp);
    return out;
  }
  const auto count = cp < 0x800 ? 1 : cp < 0x10000 ? 2 : 3;
  constexpr uint32_t lead[] = {0, 0xc0, 0xe0, 0xf0};
  *out++ = static_cast<Char>(lead[count] | (cp >> (6 * count)));
  for (auto shift = 6 * (count - 1); shift >= 0; shift -= 6)
    *out++ = static_cast<Char>(0x80 | ((cp >> shift) & 0x3f));
  return out;
} // write_utf8_scalar

// The caller selects the output code units independently of input decoding.
template<typename Char, typename OutputIt>
constexpr auto write_wide_scalar(char32_t cp, OutputIt out) -> OutputIt {
  static_assert(!std::same_as<Char, wchar_t>
                || sizeof(wchar_t) == 2 || sizeof(wchar_t) == 4);
  if constexpr (std::same_as<Char, char16_t>
                || (std::same_as<Char, wchar_t> && sizeof(wchar_t) == 2)) {
    if (cp >= 0x10000) {
      cp -= 0x10000;
      *out++ = static_cast<Char>(0xd800 + (cp >> 10));
      cp = 0xdc00 + (cp & 0x3ff);
    }
  }
  *out++ = static_cast<Char>(cp);
  return out;
} // write_wide_scalar

template<TextCodeUnit To, TextCodeUnit From, typename OutputIt>
constexpr auto transcode(std::basic_string_view<From> text, OutputIt out)
  -> OutputIt
{
  while (!text.empty()) {
    const auto cp = decode(text);
    const auto scalar = cp.value == invalid_code_point ? U'\ufffd' : cp.value;
    if constexpr (std::same_as<To, char>)
      *out++ = scalar <= 0xffu ? static_cast<char>(scalar) : '?';
    else if constexpr (std::same_as<To, char8_t>)
      out = write_utf8_scalar<To>(scalar, std::move(out));
    else
      out = write_wide_scalar<To>(scalar, std::move(out));
    text.remove_prefix(cp.size);
  }
  return out;
} // transcode

/**
 * Writes a double-quoted debug representation of text.
 * Escapes newlines, carriage returns, tabs, double quotes, and backslashes.
 * Other nonprintable code points use `\x`, `\u`, or `\U` with 2, 4, or 8
 * lowercase hexadecimal digits, respectively. For char and wchar_t, only
 * ASCII printable units are emitted directly. Other units use a hexadecimal
 * escape. UTF-8 text escapes malformed bytes individually.
 * @pre Writing to the output preserves unread input.
 * @return The advanced output iterator.
 */
template<StyledChar Char, typename OutputIt>
auto quote_text(std::basic_string_view<Char> text, OutputIt out) -> OutputIt {
  *out++ = Char{'"'};
  for (size_t pos = 0; pos < text.size(); ) {
    auto cp = utf8_character{
      static_cast<char32_t>(static_cast<std::make_unsigned_t<Char>>(text[pos])),
      1};
    if constexpr (!CharType<Char>) cp = decode(text.substr(pos));
    const auto value = cp.value;
    const auto printable = [](char32_t code_point) {
      if constexpr (CharType<Char>)
        return code_point >= 0x20 && code_point < 0x7f;
      else
        return is_printable(code_point);
    };
    if (value == '\n' || value == '\r' || value == '\t' || value == '"'
     || value == '\\')
    {
      *out++ = Char{'\\'};
      *out++ = Char(value == '\n' ? 'n'
                  : value == '\r' ? 'r'
                  : value == '\t' ? 't'
                                  : static_cast<char>(value));
    } else if (value < 0x20 || value == 0x7f || !printable(value)) {

      auto hex = [&](char32_t number, int digits, char prefix) {
        *out++ = Char{'\\'};
        *out++ = Char(prefix);
        for (int shift = (digits - 1) * 4; shift >= 0; shift -= 4)
          *out++ = Char("0123456789abcdef"[(number >> shift) & 15]);
      }; // hex

      if constexpr (std::same_as<Char, char>)
        hex(value, 2, 'x');
      else if (value < 0x100)
        hex(value, 2, 'x');
      else if (value < 0x10000)
        hex(value, 4, 'u');
      else if constexpr (std::same_as<Char, wchar_t>)
        hex(value, 8, 'U');
      else if (value < 0x110000)
        hex(value, 8, 'U');
      else if constexpr (std::same_as<Char, char8_t>) {
        for (size_t i = 0; i < cp.size; ++i)
          hex(text[pos + i] & 255u, 2, 'x');
      } else if constexpr (std::same_as<Char, char16_t>) {
        hex(text[pos], 4, 'u');
      } else {
        hex(text[pos], 8, 'U');
      }
    } else {
      if constexpr (std::same_as<Char, char16_t>
                 || std::same_as<Char, char32_t>)
      {
        out = write_wide_scalar<wchar_t>(value, std::move(out));
      }
      else {
        for (std::size_t i = 0; i < cp.size; ++i)
          *out++ = text[pos + i];
      }
    }
    pos += cp.size;
  }
  *out++ = Char{'"'};
  return out;
} // quote_text

} // tjg::detail::unicode
