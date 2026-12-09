/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/color-ostream.hpp>

#include <algorithm>
#include <iostream>
#include <limits>

namespace tjg::color {

namespace {

auto standard_file(std::ostream& os) noexcept -> FILE* {
  if (&os == &std::cout) return stdout;
  if (&os == &std::cerr || &os == &std::clog) return stderr;
  return nullptr;
}

} // local

detail::print_writer_scope::print_writer_scope(std::ostream& os)
  : print_writer_scope{standard_file(os)}
{}

void vprint_nonunicode(std::ostream& os,
                      std::string_view fmt, std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  const auto scope = detail::reset_style_scope<char>{};
  std::vprint_nonunicode(os, fmt, args);
}

void vprint_unicode(std::ostream& os,
                    std::string_view fmt, std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  const auto scope = detail::reset_style_scope<char>{};
  std::vprint_unicode(os, fmt, args);
}

void vprint_nonunicode(std::ostream& os, const text_style& style,
                      std::string_view fmt, std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  auto writer = [&](const char* data, std::size_t size)
    { detail::write_stream(os, data, size); };
  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::vprint_nonunicode(os, fmt, args);
  scope.finish();
}

void vprint_unicode(std::ostream& os, const text_style& style,
                    std::string_view fmt, std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{os};
  auto writer = [&](const char* data, std::size_t size)
    { detail::write_stream(os, data, size); };
  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::vprint_unicode(os, fmt, args);
  scope.finish();
}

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
};

template<bool Wrap = false, CharType Char>
auto insert_styled_text(std::basic_ostream<Char>& os,
                        const basic_styled_text<Char>& value)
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
      auto renderer = detail::styled_text_renderer<Char>{specs};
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

auto operator<<(std::ostream&  os, const styled_text&  value) -> std::ostream&
{ return insert_styled_text(os, value); }

auto operator<<(std::wostream& os, const wstyled_text& value) -> std::wostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::ostream& os, const wrapped_arg<char>& arg)
  -> std::ostream&
{ return insert_styled_text<true>(os, arg.text); }

auto detail::operator<<(std::wostream& os, const wrapped_arg<wchar_t>& arg)
  -> std::wostream&
{ return insert_styled_text<true>(os, arg.text); }

} // tjg::color
