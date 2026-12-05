/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "insert_styled_text.hpp"

#include <iostream>

namespace tjg::color {

namespace detail {

// Assumes the standard streams use their usual buffers.
[[nodiscard]] auto is_tty(std::ostream& os) noexcept -> bool {
  if (&os == &std::cout)
    return is_tty(stdout);
  if (&os == &std::cerr || &os == &std::clog)
    return is_tty(stderr);
  return false;
} // is_tty

// Assumes the standard streams use their usual buffers.
[[nodiscard]] auto is_tty(std::wostream& os) noexcept -> bool {
  if (&os == &std::wcout)
    return is_tty(stdout);
  if (&os == &std::wcerr || &os == &std::wclog)
    return is_tty(stderr);
  return false;
} // is_tty

} // detail

void vprint_nonunicode(std::ostream& os,
                      std::string_view fmt, std::format_args args)
{
  auto guard = detail::sgr_enable_scope{detail::is_tty(os)};
  auto scope = detail::style_scope{};
  std::vprint_nonunicode(os, fmt, args);
}

void vprint_unicode(std::ostream& os,
                    std::string_view fmt, std::format_args args)
{
  auto guard = detail::sgr_enable_scope{detail::is_tty(os)};
  auto scope = detail::style_scope{};
  std::vprint_unicode(os, fmt, args);
}

void vprint_nonunicode(std::ostream& os, const text_style& style,
                      std::string_view fmt, std::format_args args)
{
  auto writer = [&](const char* data, std::size_t size)
    { os.write(data, static_cast<std::streamsize>(size)); };
  auto guard = detail::sgr_enable_scope{detail::is_tty(os)};
  TJG_SGR_SCOPE(writer, style);
  std::vprint_nonunicode(os, fmt, args);
}

void vprint_unicode(std::ostream& os, const text_style& style,
                    std::string_view fmt, std::format_args args)
{
  auto writer = [&](const char* data, std::size_t size)
    { os.write(data, static_cast<std::streamsize>(size)); };
  auto guard = detail::sgr_enable_scope{detail::is_tty(os)};
  TJG_SGR_SCOPE(writer, style);
  std::vprint_unicode(os, fmt, args);
}

auto operator<<(std::ostream&  os, const styled_text&  value) -> std::ostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::ostream& os, const wrapped_arg<char>& arg)
  -> std::ostream&
{ return insert_styled_text<true>(os, arg.text); }

} // tjg::color
