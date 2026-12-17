/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "tagged_impl.hpp"

#include <tjg/color/bits/tagged_writer.hpp>

namespace tjg::color::detail {

void append_tagged_transition(basic_inline_buffer<char>& out,
                              const text_style& before, const text_style& after)
{
  const bool same_colors = before.fg() == after.fg()
                        && before.bg() == after.bg();
  auto old_bits = std::to_underlying(before.emph());
  auto new_bits = std::to_underlying(after.emph());

  // Color is the outer tag. Common attributes in enum order stay nested
  // inside it until the first attribute that needs to change.
  if (same_colors) {
    for (const auto& attribute : attributes) {
      const auto bit = std::to_underlying(attribute.value);
      if ((old_bits & bit) != (new_bits & bit)) break;
      old_bits &= static_cast<decltype(old_bits)>(~bit);
      new_bits &= static_cast<decltype(new_bits)>(~bit);
    }
  }

  for (const auto& attribute : attributes) {
    if (old_bits & std::to_underlying(attribute.value)) out.append("</>");
  }
  if (!same_colors) {
    if (before.has_fg() || before.has_bg()) out.append("</>");
    if (after.has_fg() || after.has_bg()) {
      out.append(after.has_bg() ? "<color=" : "<");
      if (after.has_fg()) append_tag_color(out, after.fg());
      if (after.has_bg()) {
        out.append(after.has_fg() ? " on " : "on ");
        append_tag_color(out, after.bg());
      }
      out.push_back('>');
    }
  }

  for (const auto& attribute : attributes) {
    if ((new_bits & std::to_underlying(attribute.value)) == 0) continue;
    out.push_back('<');
    out.append(attribute.short_name.empty() ? attribute.name
                                            : attribute.short_name);
    out.push_back('>');
  }
} // append_tagged_transition

} // tjg::color::detail

namespace tjg::color {

template auto tagged<char>(std::string_view) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> styled_text<>;
template auto tagged<wchar_t>(std::wstring_view) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> wstyled_text;

auto tagged(std::string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> styled_text<>
{ return tagged<char>(text); }

auto tagged(std::wstring_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> wstyled_text
{ return tagged<wchar_t>(text); }

} // tjg::color
