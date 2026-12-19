/// @file
/// Common formatting failure handling for the TJG extension.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include "error-support.hpp"
#include <tjg/inline_buffer.hpp>
#include <tjg/bits/format_specs.hpp>
#include <tjg/utility.hpp>

#include <format>
#include <iterator>
#include <concepts>
#include <utility>

namespace tjg::color::detail {

[[noreturn]] inline void standard_format_error(const char* message)
{ tjg::detail::Throw(std::format_error(message)); }

template<std::output_iterator<char> OutputIt>
[[nodiscard]] constexpr
auto write_ascii(OutputIt out, const char* text) -> OutputIt {
  while (*text) *out++ = *text++;
  return out;
}

template<std::output_iterator<char> OutputIt>
[[nodiscard]] constexpr
auto write_ascii(OutputIt out, std::string_view text) -> OutputIt {
  for (auto ch : text) *out++ = ch;
  return out;
}

template<CharType Char>
using string_format_specs = tjg::detail::text_format_spec<Char>;

// Parse the original context so argument IDs and its implementation-provided
// checking information are preserved.
template<CharType Char>
class standard_value_specs {
  string_format_specs<Char> _specs{};

 public:
  constexpr auto parse(std::basic_format_parse_context<Char>& ctx)
    -> decltype(ctx.begin())
  { return _specs.parse(ctx); }

 protected:
  [[nodiscard]] constexpr auto debug_format() const noexcept -> bool
  { return _specs.debug; }

  template<typename FormatContext>
  auto write(std::basic_string_view<Char> text, FormatContext& ctx) const
    -> decltype(ctx.out())
  {
    const auto specs = _specs.resolve(ctx);
    // Color/style notations contain only ASCII, so code units equal columns.
    const auto count   = std::min(text.size(), specs.precision);
    const auto padding = (specs.width > count) ? specs.width - count : 0;
    const auto left    = (specs.alignment == '>') ? padding
                       : (specs.alignment == '^') ? padding / 2 : 0;
    auto out = specs.pad(ctx.out(), left);
    for (std::size_t i = 0; i < count; ++i) *out++ = text[i];
    return specs.pad(std::move(out), padding - left);
  }
}; // standard_value_specs

template<std::output_iterator<char> OutputIt, typename T>
[[nodiscard]] constexpr
auto write_formatted_value(OutputIt out, const T& value, bool debug) -> OutputIt
{
  if constexpr (requires { write_debug_value(std::move(out), value); }) {
    if (debug) return write_debug_value(std::move(out), value);
  }
  return write_value(std::move(out), value);
} // write_formatted_value

/// Formats short fields whose full representation fits in the default inline
/// buffer (256 code units), even when precision truncates the output.
template<typename T, CharType Char>
struct standard_value_formatter : standard_value_specs<Char> {
  template<typename FormatContext>
  auto format(const T& value, FormatContext& ctx) const -> decltype(ctx.out()) {
    auto buffer = basic_inline_buffer<Char>{};
    (void) write_formatted_value(
                      std::back_inserter(buffer), value, this->debug_format());
    return this->write(buffer.view(), ctx);
  }
}; // standard_value_formatter

} // tjg::color::detail
