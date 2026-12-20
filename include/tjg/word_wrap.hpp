/// @file
/// Measure and wrap plain text.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/utility.hpp>

#include <string>
#include <string_view>
#include <vector>

#include <cstddef>

namespace tjg {

/// Widths in display columns and line count before automatic wrapping.
struct wrap_measurement {
  std::size_t longest_word{};       ///< Widest span between ordinary breaks.
  std::size_t longest_hyphenated{}; ///< Widest piece when hyphen breaks count.
  std::size_t longest_line{};       ///< Widest explicit line after trimming.
  std::size_t line_count{};         ///< Explicit lines, excluding trailing blanks.
};

/// Measures narrow text using the normalization and break rules of word_wrap().
/// Widths are counted in code units. Measurements include the optional indent.
[[nodiscard]]
auto measure_wrap(std::string_view text, std::size_t indent = 0)
  -> wrap_measurement;

/**
 * Wraps narrow text into owning strings using code-unit widths.
 *
 * Prepends `indent` spaces to nonblank lines after the first. Lines are
 * otherwise unpadded. Complete ANSI sequences and remaining ASCII controls
 * are removed during normalization. Newlines force breaks.
 * @param text The borrowed input text.
 * @param width The line width in display columns.
 * @param indent The hanging indent in display columns.
 * @throws std::invalid_argument If width is below four or fewer than four
 *     columns remain after subtracting the indent.
 */
[[nodiscard]]
auto word_wrap(std::string_view text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::string>;

/// Measures wide text using the normalization and break rules of word_wrap().
/// Widths are counted in code units.
[[nodiscard]]
auto measure_wrap(std::wstring_view text, std::size_t indent = 0)
  -> wrap_measurement;

/// Wraps wide text into owning wide strings using code-unit widths.
/// Width and hanging indent follow the narrow word_wrap() overload.
[[nodiscard]]
auto word_wrap(std::wstring_view text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::wstring>;

/// Measures UTF-8 text by grapheme display width using the break rules of
/// word_wrap(), before automatic wrapping.
[[nodiscard]]
auto measure_wrap(std::u8string_view text, std::size_t indent = 0)
  -> wrap_measurement;

/// Wraps UTF-8 text into owning strings by grapheme display width.
/// Width and hanging indent follow the narrow word_wrap() overload.
[[nodiscard]]
auto word_wrap(std::u8string_view text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::u8string>;

/// Measures UTF-16 text by grapheme display width using the break rules of
/// word_wrap(), before automatic wrapping.
[[nodiscard]]
auto measure_wrap(std::u16string_view text, std::size_t indent = 0)
  -> wrap_measurement;

/// Wraps UTF-16 text into owning strings by grapheme display width.
/// Width and hanging indent follow the narrow word_wrap() overload.
[[nodiscard]]
auto word_wrap(std::u16string_view text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::u16string>;

/// Measures UTF-32 text by grapheme display width using the break rules of
/// word_wrap(), before automatic wrapping.
[[nodiscard]]
auto measure_wrap(std::u32string_view text, std::size_t indent = 0)
  -> wrap_measurement;

/// Wraps UTF-32 text into owning strings by grapheme display width.
/// Width and hanging indent follow the narrow word_wrap() overload.
[[nodiscard]]
auto word_wrap(std::u32string_view text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::u32string>;

/// Measures the complete string through the matching string-view overload.
template<TextCodeUnit Char>
[[nodiscard]]
auto measure_wrap(const std::basic_string<Char>& text, std::size_t indent = 0)
  -> wrap_measurement
{ return tjg::measure_wrap(std::basic_string_view<Char>{text}, indent); }

/// Measures a null-terminated string through the matching string-view overload.
template<TextCodeUnit Char>
[[nodiscard]] auto measure_wrap(const Char* text, std::size_t indent = 0) -> wrap_measurement
{ return tjg::measure_wrap(std::basic_string_view<Char>{text}, indent); }

/// Wraps the complete string through the matching string-view overload.
template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const std::basic_string<Char>& text, std::size_t width,
               std::size_t indent=0)
  -> std::vector<std::basic_string<Char>>
{ return tjg::word_wrap(std::basic_string_view<Char>{text}, width, indent); }

/// Wraps a null-terminated string through the matching string-view overload.
template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const Char* text, std::size_t width, std::size_t indent=0)
  -> std::vector<std::basic_string<Char>>
{ return tjg::word_wrap(std::basic_string_view<Char>{text}, width, indent); }

} // tjg
