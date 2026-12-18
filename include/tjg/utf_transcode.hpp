/// @file
/// Convert text between Latin-1 and UTF encodings.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/bits/unicode.hpp>

#include <iterator>
#include <string>
#include <string_view>

namespace tjg {

/**
 * Converts text to a string with the requested code-unit type.
 *
 * Within this function, char carries Latin-1, char8_t carries UTF-8,
 * char16_t carries UTF-16, and char32_t carries UTF-32. wchar_t carries
 * UTF-16 when 16 bits wide and UTF-32 when 32 bits wide.
 *
 * Copies between identical types preserve all code units. Conversions
 * replace each malformed UTF input code unit with U+FFFD for UTF output.
 * Latin-1 output replaces malformed units and scalars above U+00FF with '?'.
 * String and string-view inputs preserve embedded NULs.
 *
 * @tparam To The result string's code-unit type.
 * @tparam From The input code-unit type.
 * @param text The source text.
 * @return An owning string in the destination encoding.
 */
template<TextCodeUnit To, TextCodeUnit From>
constexpr
auto utf_transcode(std::basic_string_view<From> text) -> std::basic_string<To> {
  if constexpr (std::same_as<To, From>) {
    return std::basic_string<To>{text};
  }
  else {
    auto result = std::basic_string<To>{};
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

/// Appends text in the destination encoding. A mixed-encoding append
/// requires a Unicode destination; same-type appends preserve all units.
template<TextCodeUnit To, typename Traits, typename Allocator,
         TextCodeUnit From, typename FromTraits>
  requires (!std::same_as<To, char> || std::same_as<To, From>)
constexpr auto append(std::basic_string<To, Traits, Allocator>& lhs,
                      std::basic_string_view<From, FromTraits> rhs)
  -> std::basic_string<To, Traits, Allocator>&
{
  if (rhs.empty()) return lhs;
  if constexpr (std::same_as<To, From>) {
    lhs.append(rhs.data(), rhs.size());
  } else {
    const auto converted =
        utf_transcode<To>(std::basic_string_view<From>{rhs.data(), rhs.size()});
    lhs.append(converted.data(), converted.size());
  }
  return lhs;
} // append

template<TextCodeUnit To, typename Traits, typename Allocator,
         TextCodeUnit From, typename FromTraits, typename FromAllocator>
  requires (!std::same_as<To, char> || std::same_as<To, From>)
constexpr auto append(std::basic_string<To, Traits, Allocator>& lhs,
                  const std::basic_string<From, FromTraits, FromAllocator>& rhs)
  -> std::basic_string<To, Traits, Allocator>&
{
  return tjg::append(lhs,
              std::basic_string_view<From, FromTraits>{rhs.data(), rhs.size()});
} // append

template<TextCodeUnit To, typename Traits, typename Allocator, TextCodeUnit From>
  requires (!std::same_as<To, char> || std::same_as<To, From>)
constexpr
auto append(std::basic_string<To, Traits, Allocator>& lhs, const From* rhs)
  -> std::basic_string<To, Traits, Allocator>&
{ return tjg::append(lhs, std::basic_string_view<From>{rhs}); }

} // tjg
