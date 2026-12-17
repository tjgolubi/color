/// @file
/// Encoding-aware printing to byte-oriented output destinations.
#pragma once

#include <tjg/format.hpp>

#include <cstdio>
#include <ios>
#include <ostream>
#include <print>
#include <system_error>

namespace tjg::detail {

// An argument family can provide a destination-specific scope. The plain
// print API remains independent of any extensions.
template<TextCodeUnit Char, typename T>
struct print_scope_for {};

struct empty_print_scope {};

template<TextCodeUnit Char, typename Destination>
auto make_print_scope(Destination&) { return empty_print_scope{}; }

template<TextCodeUnit Char, typename Destination, typename First, typename... Rest>
auto make_print_scope(Destination& dest) {
  using Scope = print_scope_for<Char, std::remove_cvref_t<First>>;
  if constexpr (requires { typename Scope::type; })
    return typename Scope::type{dest};
  else
    return make_print_scope<Char, Destination, Rest...>(dest);
}

inline void print_latin1(FILE* file, std::string_view text) {
  if (std::fwrite(text.data(), 1, text.size(), file) != text.size())
    TJG_THROW(std::system_error(std::make_error_code(std::io_errc::stream),
                                "writing Latin-1"));
}

inline void print_latin1(std::ostream& out, std::string_view text) {
  std::vprint_nonunicode(out, "{}", std::make_format_args(text));
}

template<typename Destination, TextCodeUnit Char, typename... Args>
void print_impl(Destination&& dest, bool newline,
                basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                Args&&... args)
{
  [[maybe_unused]] const auto scope =
    make_print_scope<Char, std::remove_reference_t<Destination>, Args...>(dest);
  auto text = [&] {
    if constexpr (std::derived_from<std::remove_reference_t<Destination>, std::ostream>)
      return tjg::format(dest.getloc(), fmt, std::forward<Args>(args)...);
    else
      return tjg::format(fmt, std::forward<Args>(args)...);
  }();
  if (newline) text.push_back(Char{'\n'});
  if constexpr (std::same_as<Char, char>) {
    print_latin1(dest, text);
  } else {
    std::u8string utf8;
    utf8.reserve(text.size());
    unicode::transcode<char8_t>(std::basic_string_view<Char>{text},
                               std::back_inserter(utf8));
    const std::string_view bytes{
      reinterpret_cast<const char*>(utf8.data()), utf8.size()};
    std::print(dest, "{}", bytes);
  }
}

} // tjg::detail

namespace tjg {

/// Prints Latin-1 for a char format string and UTF-8 for Unicode formats.
#define TJG_PRINT_OVERLOADS(FormatString) \
  template<typename... Args> \
  void print(FILE* fp, FormatString<Args...> fmt, Args&&... args) { \
    detail::print_impl(fp, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(FormatString<Args...> fmt, Args&&... args) { \
    tjg::print(stdout, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void print(std::ostream& os, FormatString<Args...> fmt, Args&&... args) { \
    detail::print_impl(os, false, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(FILE* fp, FormatString<Args...> fmt, Args&&... args) { \
    detail::print_impl(fp, true, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(FormatString<Args...> fmt, Args&&... args) { \
    tjg::println(stdout, fmt, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  void println(std::ostream& os, FormatString<Args...> fmt, Args&&... args) { \
    detail::print_impl(os, true, fmt, std::forward<Args>(args)...); \
  }

TJG_PRINT_OVERLOADS(   format_string)
TJG_PRINT_OVERLOADS(  wformat_string)
TJG_PRINT_OVERLOADS( u8format_string)
TJG_PRINT_OVERLOADS(u16format_string)
TJG_PRINT_OVERLOADS(u32format_string)

#undef TJG_PRINT_OVERLOADS

inline void println(FILE* fp = stdout) { detail::print_latin1(fp, "\n"); }
inline void println(std::ostream& os)  { detail::print_latin1(os, "\n"); }

} // tjg
