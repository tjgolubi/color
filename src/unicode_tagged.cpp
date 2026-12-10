/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "tagged_impl.hpp"

namespace tjg::color {

template auto tagged<char8_t>(std::u8string_view) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u8styled_text;
template auto tagged<char16_t>(std::u16string_view) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u16styled_text;
template auto tagged<char32_t>(std::u32string_view) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u32styled_text;

auto tagged(std::u8string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u8styled_text
{
  return tagged<char8_t>(text);
}

auto tagged(std::u16string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u16styled_text
{ return tagged<char16_t>(text); }

auto tagged(std::u32string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u32styled_text
{ return tagged<char32_t>(text); }

} // tjg::color
