/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/table-layout.hpp>
#include "word_wrap_impl.hpp"

namespace tjg::color::detail {

auto wrap_for_formatting(const u8styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<u8styled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

auto wrap_for_formatting(const u16styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<u16styled_text>
{ return styled_text_word_wrapper::wrap(text, width, indent, false); }

auto wrap_for_formatting(const u32styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<u32styled_text>
{ return styled_text_word_wrapper::wrap(text, width, indent, false); }

template auto truncate_table_lines(
    const basic_styled_text<char8_t>&, std::size_t)
  -> std::vector<basic_styled_text<char8_t>>;

template auto truncate_table_lines(
    const basic_styled_text<char16_t>&, std::size_t)
  -> std::vector<basic_styled_text<char16_t>>;

template auto truncate_table_lines(
    const basic_styled_text<char32_t>&, std::size_t)
  -> std::vector<basic_styled_text<char32_t>>;

} // tjg::color::detail

namespace tjg {

auto measure_wrap(std::u8string_view text, std::size_t indent) -> wrap_measurement
{ return color::detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(std::u8string_view text, std::size_t width, std::size_t indent)
  -> std::vector<std::u8string>
{ return color::detail::styled_text_word_wrapper::wrap(text, width, indent); }

auto measure_wrap(std::u16string_view text, std::size_t indent) -> wrap_measurement
{ return color::detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(std::u16string_view text, std::size_t width, std::size_t indent)
  -> std::vector<std::u16string>
{ return color::detail::styled_text_word_wrapper::wrap(text, width, indent); }

auto measure_wrap(std::u32string_view text, std::size_t indent) -> wrap_measurement
{ return color::detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(std::u32string_view text, std::size_t width, std::size_t indent)
  -> std::vector<std::u32string>
{ return color::detail::styled_text_word_wrapper::wrap(text, width, indent); }

} // tjg

namespace tjg::color {

auto measure_wrap(const u8styled_text& text, std::size_t indent) -> wrap_measurement
{ return detail::styled_text_word_wrapper::measure(text, indent); }

auto measure_wrap(const u16styled_text& text, std::size_t indent) -> wrap_measurement
{ return detail::styled_text_word_wrapper::measure(text, indent); }

auto measure_wrap(const u32styled_text& text, std::size_t indent) -> wrap_measurement
{ return detail::styled_text_word_wrapper::measure(text, indent); }

auto word_wrap(const u8styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<u8styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

auto word_wrap(const u16styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<u16styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

auto word_wrap(const u32styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<u32styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

} // tjg::color
