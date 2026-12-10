/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "insert_styled_text.hpp"

namespace tjg::color {

auto operator<<(std::ostream& os, const u8styled_text& value) -> std::ostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::ostream& os, const wrapped_arg<char8_t>& arg)
  -> std::ostream&
{ return insert_styled_text<true>(os, arg.text); }

auto operator<<(std::wostream& os, const u16styled_text& value) -> std::wostream&
{ return insert_styled_text(os, value); }

auto operator<<(std::wostream& os, const u32styled_text& value) -> std::wostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::wostream& os, const wrapped_arg<char16_t>& arg)
  -> std::wostream&
{ return insert_styled_text<true>(os, arg.text); }

auto detail::operator<<(std::wostream& os, const wrapped_arg<char32_t>& arg)
  -> std::wostream&
{ return insert_styled_text<true>(os, arg.text); }

} // tjg::color
