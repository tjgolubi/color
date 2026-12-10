/// @file
/// Measure and wrap plain text.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/utility.hpp>

#include <string>
#include <string_view>
#include <vector>

#include <cstddef>

namespace tjg::color {

/// Widths in display columns and line count before automatic wrapping.
struct wrap_measurement {
  std::size_t longest_word{};
  std::size_t longest_hyphenated{};
  std::size_t longest_line{};
  std::size_t line_count{};
};

// Plain-text views borrow their input. Wrapping returns owning strings.
// Narrow and wide text use code-unit widths. UTF text uses grapheme widths.
[[nodiscard]] auto measure_wrap(std::string_view text) -> wrap_measurement;
[[nodiscard]]
auto word_wrap(std::string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::string>;

[[nodiscard]] auto measure_wrap(std::wstring_view text) -> wrap_measurement;
[[nodiscard]]
auto word_wrap(std::wstring_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::wstring>;

[[nodiscard]] auto measure_wrap(std::u8string_view text) -> wrap_measurement;
[[nodiscard]]
auto word_wrap(std::u8string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u8string>;

[[nodiscard]] auto measure_wrap(std::u16string_view text) -> wrap_measurement;
[[nodiscard]]
auto word_wrap(std::u16string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u16string>;

[[nodiscard]] auto measure_wrap(std::u32string_view text) -> wrap_measurement;
[[nodiscard]]
auto word_wrap(std::u32string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u32string>;

template<TextCodeUnit Char>
[[nodiscard]]
auto measure_wrap(const std::basic_string<Char>& text) -> wrap_measurement
{ return tjg::color::measure_wrap(std::basic_string_view<Char>{text}); }

template<TextCodeUnit Char>
[[nodiscard]] auto measure_wrap(const Char* text) -> wrap_measurement
{ return tjg::color::measure_wrap(std::basic_string_view<Char>{text}); }

template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const std::basic_string<Char>& text, std::size_t width,
               std::size_t indent = 0) -> std::vector<std::basic_string<Char>>
{
  return tjg::color::word_wrap(std::basic_string_view<Char>{text}, width, indent);
}

template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const Char* text, std::size_t width, std::size_t indent = 0)
  -> std::vector<std::basic_string<Char>>
{
  return tjg::color::word_wrap(std::basic_string_view<Char>{text}, width, indent);
}

} // tjg::color
