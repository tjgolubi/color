/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/bits/color-ostream.hpp>

#include <limits>

namespace tjg::color {
namespace {

template<bool Wrap = false, StyledChar InputChar, CharType Char>
auto insert_styled_text(std::basic_ostream<Char>& os,
                        const basic_styled_text<InputChar>& value)
  -> std::basic_ostream<Char>&
{
  auto sentry = typename std::basic_ostream<Char>::sentry{os};
  if (!sentry)
    return os;

  auto specs = detail::string_format_specs<Char>{};
  const auto width = os.width();
  if (width > static_cast<decltype(width)>(std::numeric_limits<int>::max()))
    detail::standard_format_error("styled text stream width is too large");
  if (width > 0) specs.width = static_cast<std::size_t>(width);
  const auto fill = os.fill();
  specs.set_fill(std::basic_string_view<Char>{&fill, 1});
  const auto alignment = os.flags() & std::ios_base::adjustfield;
  specs.alignment = alignment == std::ios_base::left ? '<' : '>';
  os.width(0);

  auto wrap_width = std::size_t{0};
  if constexpr (Wrap) {
    wrap_width = specs.width == 0 ? detail::default_wrap_width : specs.width;
    if (wrap_width < detail::min_wrap_width)
      detail::standard_format_error("wrapped: width must be at least 4");
    specs.width = alignment == 0 ? 0 : wrap_width;
  }

  auto output = std::ostreambuf_iterator<Char>{os};
  auto guard  = detail::sgr_enable_scope(detail::is_tty(os));

  bool failed;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  try {
#endif
    if constexpr (Wrap) {
      failed = detail::render_wrapped(value, wrap_width, specs, output)
                .failed();
    } else {
      auto renderer = detail::styled_text_renderer<InputChar>{specs};
      failed = renderer.format(value, output).failed();
    }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  } catch (...) {
    const bool rethrow = (os.exceptions() & std::ios_base::badbit) != 0;
    // Keep the stream buffer's exception if setstate() also throws.
    try { os.setstate(std::ios_base::badbit); }
    catch (...) { }
    if (rethrow) throw;
    return os;
  }
#endif

  if (failed)
    os.setstate(std::ios_base::badbit);
  return os;
} // << styled_text

} // local
} // tjg::color
