/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/table-layout.hpp>
#include "word_wrap_impl.hpp"

namespace tjg::color::detail {

// The formatter adds the indent before its alignment padding.
auto wrap_for_formatting(const styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<styled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

auto wrap_for_formatting(const wstyled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<wstyled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

template auto truncate_table_lines(const basic_styled_text<char>&, std::size_t)
  -> std::vector<basic_styled_text<char>>;

template auto truncate_table_lines(
                                const basic_styled_text<wchar_t>&, std::size_t)
  -> std::vector<basic_styled_text<wchar_t>>;

} // tjg::color::detail

namespace tjg {

auto measure_wrap(std::string_view text, std::size_t indent) -> wrap_measurement
{ return color::detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(std::string_view text, std::size_t width, std::size_t indent)
  -> std::vector<std::string>
{ return color::detail::styled_text_word_wrapper::wrap(text, width, indent); }

auto measure_wrap(std::wstring_view text, std::size_t indent) -> wrap_measurement
{ return color::detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(std::wstring_view text, std::size_t width, std::size_t indent)
  -> std::vector<std::wstring>
{ return color::detail::styled_text_word_wrapper::wrap(text, width, indent); }

} // tjg

namespace tjg::color {

auto measure_wrap(const styled_text& text, std::size_t indent) -> wrap_measurement
{ return detail::styled_text_word_wrapper::measure(text, indent); }

auto measure_wrap(const wstyled_text& text, std::size_t indent) -> wrap_measurement
{ return detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(const styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

auto word_wrap(const wstyled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<wstyled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

} // tjg::color
