/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include "insert_styled_text.hpp"

#include <algorithm>
#include <iostream>

namespace tjg::color {

namespace {

auto standard_file(std::ostream& os) noexcept -> FILE* {
  if (&os == &std::cout) return stdout;
  if (&os == &std::cerr || &os == &std::clog) return stderr;
  return nullptr;
}

} // local

detail::print_writer_scope::print_writer_scope(std::ostream& os, bool wide)
  : print_writer_scope{standard_file(os), wide}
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

auto operator<<(std::ostream&  os, const styled_text&  value) -> std::ostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::ostream& os, const wrapped_arg<char>& arg)
  -> std::ostream&
{ return insert_styled_text<true>(os, arg.text); }

auto operator<<(std::wostream& os, const wstyled_text& value) -> std::wostream&
{ return insert_styled_text(os, value); }

auto detail::operator<<(std::wostream& os, const wrapped_arg<wchar_t>& arg)
  -> std::wostream&
{ return insert_styled_text<true>(os, arg.text); }

} // tjg::color
