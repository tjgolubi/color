/// @file
/// Convert text between UTF encodings.

#pragma once

#include <tjg/bits/unicode.hpp>

#include <iterator>
#include <string>
#include <string_view>

namespace tjg {

/**
 * Converts UTF text to a string with the requested code-unit type.
 *
 * Within this function, char and char8_t carry UTF-8, char16_t carries
 * UTF-16, and char32_t carries UTF-32. wchar_t carries UTF-16 when 16 bits
 * wide and UTF-32 when 32 bits wide.
 *
 * Copies between identical types and between char and char8_t preserve
 * all code units. Other conversions replace each malformed input code
 * unit with U+FFFD. String and string-view inputs preserve embedded NULs.
 *
 * @tparam To The result string's code-unit type.
 * @tparam From The input code-unit type.
 * @param text The source text.
 * @return An owning string in the destination encoding.
 */
template<TextCodeUnit To, TextCodeUnit From>
constexpr auto utf_transcode(std::basic_string_view<From> text)
  -> std::basic_string<To>
{
  if constexpr (std::same_as<To, From>) {
    return std::basic_string<To>{text};
  }
  else if constexpr ((std::same_as<To, char> && std::same_as<From, char8_t>)
                    || (std::same_as<To, char8_t> && std::same_as<From, char>))
  {
    return std::basic_string<To>(text.begin(), text.end());
  }
  else {
    std::basic_string<To> result;
    result.reserve(text.size());
    detail::unicode::transcode<To>(text, std::back_inserter(result));
    return result;
  }
} // utf_transcode

/// Converts a string, including any embedded NULs.
template<TextCodeUnit To, TextCodeUnit From, typename Traits, typename Allocator>
constexpr
auto utf_transcode(const std::basic_string<From, Traits, Allocator>& text)
  -> std::basic_string<To>
{
  return utf_transcode<To>(
                        std::basic_string_view<From>{text.data(), text.size()});
}

/// Converts a NUL-terminated string.
template<TextCodeUnit To, TextCodeUnit From>
constexpr auto utf_transcode(const From* text) -> std::basic_string<To>
{ return utf_transcode<To>(std::basic_string_view<From>{text}); }

} // tjg
