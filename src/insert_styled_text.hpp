/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/bits/color-ostream.hpp>

#include <algorithm>
#include <limits>

namespace tjg::color {

namespace {

struct short_stream_write {};

template<typename Char>
class stream_output final : public detail::render_context<Char> {
  std::basic_streambuf<Char>& _buffer;
  bool _failed = false;

  void fail() {
    _failed = true;
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    throw short_stream_write{};
#endif
  }

public:
  explicit stream_output(std::basic_streambuf<Char>& buffer) : _buffer{buffer} {}

  bool failed() const noexcept { return _failed; }

  void write(std::basic_string_view<Char> text, std::size_t count) override {
    constexpr auto max_size =
      static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max());
    for (std::size_t i = 0; i < count && !_failed; ++i) {
      auto remaining = text;
      while (!remaining.empty()) {
        const auto size = std::min(remaining.size(), max_size);
        const auto length = static_cast<std::streamsize>(size);
        if (_buffer.sputn(remaining.data(), length) != length) {
          fail();
          return;
        }
        remaining.remove_prefix(size);
      }
    }
  }

  void write(Char ch, std::size_t count) override {
    using traits = std::char_traits<Char>;
    for (std::size_t i = 0; i < count && !_failed; ++i) {
      if (traits::eq_int_type(_buffer.sputc(ch), traits::eof()))
        fail();
    }
  }
}; // stream_output

template<bool Wrap = false, StyledChar InputChar, CharType Char>
auto insert_styled_text(std::basic_ostream<Char>& os,
                        const basic_styled_text<InputChar>& value)
  -> std::basic_ostream<Char>&
{
  const auto lock = std::lock_guard{detail::style_writer_mutex()};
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

  auto output = stream_output<Char>{*os.rdbuf()};
  auto& writer = detail::get_style_writer<Char>();

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  const auto initial_style = writer.style();
  try {
#endif
    if constexpr (Wrap) {
      detail::render_wrapped(value, wrap_width, specs, writer, output);
    } else {
      auto renderer = detail::styled_text_renderer<InputChar>{specs};
      renderer.format(value, writer, output);
    }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
  } catch (const short_stream_write&) {
    // Apply the stream's exception mask below, after unwinding the renderer.
  } catch (...) {
    writer.reset(initial_style);
    const bool rethrow = (os.exceptions() & std::ios_base::badbit) != 0;
    // Keep the stream buffer's exception if setstate() also throws.
    try { os.setstate(std::ios_base::badbit); }
    catch (...) { }
    if (rethrow) throw;
    return os;
  }
#endif

  if (output.failed())
    os.setstate(std::ios_base::badbit);
  return os;
} // << styled_text

} // local

} // tjg::color
