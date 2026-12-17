/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/text_style-format.hpp>

#include <system_error>

#if defined(_WIN32) && !defined(__CYGWIN__) && !defined(__MSYS__)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace tjg::color {

namespace detail {

namespace {

template<CharType Char>
auto default_sgr_writer() noexcept -> sgr_writer<Char>& {
  static sgr_writer<Char> sgr;
  return sgr;
}

template<CharType Char>
auto selected_writer() noexcept -> style_writer<Char>*& {
  static style_writer<Char>* selected = &default_sgr_writer<Char>();
  return selected;
}

auto is_tty(FILE* fp) noexcept -> bool {
  if (!fp) return false;
#if defined(_WIN32) && !defined(__CYGWIN__) && !defined(__MSYS__)
  const int fd = ::_fileno(fp);
  return fd >= 0 && ::_isatty(fd) != 0;
#else
  const int fd = ::fileno(fp);
  return fd >= 0 && ::isatty(fd) == 1;
#endif
}

} // local

auto style_writer_mutex() -> std::recursive_mutex& {
  static std::recursive_mutex mutex;
  return mutex;
}

template<CharType Char>
auto get_style_writer() noexcept -> style_writer<Char>&
{ return *selected_writer<Char>(); }

template<CharType Char>
auto exchange_style_writer(style_writer<Char>& writer) noexcept
  -> style_writer<Char>*
{ return std::exchange(selected_writer<Char>(), &writer); }

template auto get_style_writer<char>() noexcept -> style_writer<char>&;
template auto get_style_writer<wchar_t>() noexcept -> style_writer<wchar_t>&;
template auto exchange_style_writer<char>(style_writer<char>&) noexcept
  -> style_writer<char>*;
template auto exchange_style_writer<wchar_t>(style_writer<wchar_t>&) noexcept
  -> style_writer<wchar_t>*;

print_writer_scope::print_writer_scope(FILE* fp, bool wide) {
  if (&get_style_writer<char>() == &default_sgr_writer<char>() && !is_tty(fp)) {
    static style_writer<char> plain;
    _selection.emplace(plain);
  }
  if (wide && &get_style_writer<wchar_t>() == &default_sgr_writer<wchar_t>()
      && &get_style_writer<char>() != &default_sgr_writer<char>()) {
    _wide_bridge.emplace(get_style_writer<char>());
    _wide_selection.emplace(*_wide_bridge);
  }
}

void write_file(FILE* fp, const char* data, std::size_t size) {
  auto count = std::fwrite(data, 1, size, fp);
  if (count == size)
    return;
  const auto ec = std::make_error_code(std::io_errc::stream);
  const auto x  = std::system_error{ec, "writing SGR"};
  TJG_THROW(x);
}

} // detail

void vprint_nonunicode(FILE* fp, std::string_view fmt, std::format_args args) {
  const auto writer_scope = detail::print_writer_scope{fp};
  const auto scope = detail::reset_style_scope<char>{};
  std::vprint_nonunicode(fp, fmt, args);
}

void vprint_unicode(FILE* fp, std::string_view fmt, std::format_args args) {
  const auto writer_scope = detail::print_writer_scope{fp};
  const auto scope = detail::reset_style_scope<char>{};
  std::vprint_unicode(fp, fmt, args);
}

auto vformat(std::string_view fmt, std::format_args args) -> std::string {
  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  const auto scope = detail::reset_style_scope<char>{};
  return std::vformat(fmt, args);
}

auto vformat(std::wstring_view pattern, std::wformat_args args) -> std::wstring
{
  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  const auto scope = detail::reset_style_scope<wchar_t>{};
  return std::vformat(pattern, args);
}

void vprint_nonunicode(FILE* fp, const text_style& style, std::string_view fmt,
                      std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{fp};
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::vprint_nonunicode(fp, fmt, args);
  scope.finish();
}

void vprint_unicode(FILE* fp, const text_style& style, std::string_view fmt,
                    std::format_args args)
{
  const auto writer_scope = detail::print_writer_scope{fp};
  auto writer = [&](const char* data, std::size_t size)
                { detail::write_file(fp, data, size); };

  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::vprint_unicode(fp, fmt, args);
  scope.finish();
}

auto vformat(const text_style& style, std::string_view fmt, std::format_args args)
  -> std::string
{
  auto result = std::string{};
  auto writer = [&](const char* data, std::size_t size)
                { result.append(data, size); };

  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  const auto reset_scope = detail::reset_style_scope<char>{};
  auto scope = detail::styled_output_scope{writer, style};
  std::vformat_to(std::back_inserter(result), fmt, args);
  scope.finish();
  return result;
}

auto vformat(const text_style& style,
             std::wstring_view pattern, std::wformat_args args)
  -> std::wstring
{
  auto result = std::wstring{};
  auto writer = [&](const wchar_t* data, std::size_t size)
                { result.append(data, size); };

  const auto lock = std::lock_guard{detail::style_writer_mutex()};
  auto& active = detail::get_style_writer<wchar_t>();
  TJG_ASSERT(active.style().empty(), " non-default style state");
  auto scope = detail::styled_output_scope{writer, style, active};
  std::vformat_to(std::back_inserter(result), pattern, args);
  scope.finish();
  return result;
}

} // tjg::color
