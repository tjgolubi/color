/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "word_wrap_impl.hpp"

namespace tjg::color::detail {

// The formatter adds the indent before its alignment padding.
auto wrap_for_formatting(const styled_text& text, std::size_t width,
                         std::size_t indent) -> std::vector<styled_text>
{
  return styled_text_word_wrapper::wrap(text, width, indent, false);
}

} // tjg::color::detail

namespace tjg::color {

auto word_wrap(const styled_text& text, std::size_t width, std::size_t indent)
  -> std::vector<styled_text>
{ return detail::styled_text_word_wrapper::wrap(text, width, indent, true); }

} // tjg::color
