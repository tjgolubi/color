/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "word_wrap_impl.hpp"

namespace tjg::color::detail {

auto wrap_for_formatting(const wstyled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<wstyled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

auto wrap_for_formatting(const u8styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<u8styled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

} // tjg::color::detail

namespace tjg::color {

auto word_wrap(const wstyled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<wstyled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

auto word_wrap(const u8styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<u8styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

} // tjg::color
