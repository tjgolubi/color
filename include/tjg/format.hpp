/// @file
/// Encoding-aware formatting for Latin-1 and Unicode text.
#pragma once

#include <tjg/bits/format_specs.hpp>

#include <format>
#include <locale>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace tjg::detail {

template<TextCodeUnit From, TextCodeUnit To>
struct format_text_arg {
  std::basic_string_view<From> text;
};

template<TextCodeUnit From, TextCodeUnit To>
struct format_character_arg {
  From value;
};

// Additional argument families can specialize this adapter without making
// the plain formatting layer depend on their headers.
template<TextCodeUnit To, typename T>
struct format_arg_adapter {};

template<TextCodeUnit Char, typename Traits, typename Allocator>
constexpr auto format_text_view(const std::basic_string<Char, Traits, Allocator>& text) {
  return std::basic_string_view<Char>{text.data(), text.size()};
}

template<TextCodeUnit Char, typename Traits>
constexpr auto format_text_view(std::basic_string_view<Char, Traits> text) {
  return std::basic_string_view<Char>{text.data(), text.size()};
}

template<TextCodeUnit Char>
constexpr auto format_text_view(const Char* text) {
  if (!text) text_format_spec<char>::fail("null string argument");
  return std::basic_string_view<Char>{text};
}

template<TextCodeUnit To, typename T>
constexpr decltype(auto) format_arg(T&& arg) {
  using From = std::remove_cvref_t<T>;
  if constexpr (requires { format_arg_adapter<To, From>::adapt(arg); }) {
    return format_arg_adapter<To, From>::adapt(arg);
  } else if constexpr (TextCodeUnit<From>) {
    return format_character_arg<From, To>{arg};
  } else if constexpr (requires { format_text_view(arg); }) {
    const auto view = format_text_view(arg);
    return format_text_arg<typename decltype(view)::value_type, To>{view};
  } else {
    return std::forward<T>(arg);
  }
}

template<TextCodeUnit To, typename T>
using adapted_format_arg = decltype(format_arg<To>(std::declval<T>()));

} // tjg::detail

namespace std {

template<tjg::TextCodeUnit From, tjg::TextCodeUnit To, tjg::CharType Native>
struct formatter<tjg::detail::format_text_arg<From, To>, Native> {
  tjg::detail::text_format_spec<Native> specs;

  constexpr auto parse(basic_format_parse_context<Native>& ctx) {
    return specs.template parse<true>(ctx);
  }

  constexpr void set_debug_format() noexcept { specs.debug = true; }

  template<typename Context>
  auto format(tjg::detail::format_text_arg<From, To> arg, Context& ctx) const {
    if (specs.debug) {
      const auto text = tjg::detail::format_quote<To>(arg.text);
      return specs.write(basic_string_view<From>{text}, ctx);
    }
    return specs.write(arg.text, ctx);
  }
};

template<tjg::TextCodeUnit From, tjg::TextCodeUnit To, tjg::CharType Native>
struct formatter<tjg::detail::format_character_arg<From, To>, Native> {
  tjg::detail::text_format_spec<Native> text_specs;
  formatter<uint32_t, Native> integer_specs;
  bool numeric = false;

  constexpr auto parse(basic_format_parse_context<Native>& ctx) {
    switch (tjg::detail::format_presentation(ctx)) {
      case Native{'b'}: case Native{'B'}: case Native{'d'}:
      case Native{'o'}: case Native{'x'}: case Native{'X'}:
        numeric = true;
        return integer_specs.parse(ctx);
      default:
        return text_specs.template parse<true, true>(ctx);
    }
  }

  constexpr void set_debug_format() noexcept {
    numeric = false;
    text_specs.debug = true;
  }

  template<typename Context>
  auto format(tjg::detail::format_character_arg<From, To> arg, Context& ctx) const {
    if (numeric)
      return integer_specs.format(
        static_cast<uint32_t>(static_cast<make_unsigned_t<From>>(arg.value)), ctx);
    const basic_string_view<From> text{&arg.value, 1};
    if (text_specs.debug) {
      const auto quoted = tjg::detail::format_quote<To>(text, '\'');
      return text_specs.write(basic_string_view<From>{quoted}, ctx);
    }
    return text_specs.write(text, ctx);
  }
};

} // std

namespace tjg {

/// A format string validated against its adapted arguments at compile time.
template<TextCodeUnit Char, typename... Args>
class basic_format_string {
  std::basic_string_view<Char> _text;

public:
  using char_type = Char;

  template<typename Text>
    requires std::convertible_to<const Text&, std::basic_string_view<Char>>
  consteval basic_format_string(const Text& text) : _text{text} {
    using Native = detail::native_format_char<Char>;
    const auto native = detail::native_format_text<Native>(_text);
    (void) std::basic_format_string<Native, detail::adapted_format_arg<Char, Args>...>{
      std::basic_string_view<Native>{native}};
  }

  constexpr auto get() const noexcept -> std::basic_string_view<Char> { return _text; }
};

template<typename... Args>
using format_string = basic_format_string<char, std::type_identity_t<Args>...>;
template<typename... Args>
using wformat_string = basic_format_string<wchar_t, std::type_identity_t<Args>...>;
template<typename... Args>
using u8format_string = basic_format_string<char8_t, std::type_identity_t<Args>...>;
template<typename... Args>
using u16format_string = basic_format_string<char16_t, std::type_identity_t<Args>...>;
template<typename... Args>
using u32format_string = basic_format_string<char32_t, std::type_identity_t<Args>...>;

namespace detail {

template<TextCodeUnit Char, typename... Args>
auto format_impl(basic_format_string<Char, std::type_identity_t<Args>...> fmt,
                 const std::locale* locale, Args&&... args) -> std::basic_string<Char>
{
  using Native = native_format_char<Char>;
  const auto pattern = native_format_text<Native>(fmt.get());
  const auto native = [&](auto&&... adapted) {
    if constexpr (std::same_as<Native, char>) {
      const auto store = std::make_format_args(adapted...);
      return locale ? std::vformat(*locale, pattern, store)
                    : std::vformat(pattern, store);
    } else {
      const auto store = std::make_wformat_args(adapted...);
      return locale ? std::vformat(*locale, pattern, store)
                    : std::vformat(pattern, store);
    }
  }(format_arg<Char>(std::forward<Args>(args))...);
  return native_format_result<Char>(std::basic_string_view<Native>{native});
}

} // detail

// As with std::format, the argument types are deduced from the values.
// Separate overloads allow deduction from literals of each character type.
#define TJG_FORMAT_OVERLOADS(Char, FormatString) \
  template<typename... Args> \
  auto format(FormatString<Args...> fmt, Args&&... args) -> std::basic_string<Char> { \
    return detail::format_impl(fmt, nullptr, std::forward<Args>(args)...); \
  } \
  template<typename... Args> \
  auto format(const std::locale& locale, FormatString<Args...> fmt, Args&&... args) \
    -> std::basic_string<Char> { \
    return detail::format_impl(fmt, &locale, std::forward<Args>(args)...); \
  }

TJG_FORMAT_OVERLOADS(char    ,    format_string)
TJG_FORMAT_OVERLOADS(wchar_t ,   wformat_string)
TJG_FORMAT_OVERLOADS(char8_t ,  u8format_string)
TJG_FORMAT_OVERLOADS(char16_t, u16format_string)
TJG_FORMAT_OVERLOADS(char32_t, u32format_string)

#undef TJG_FORMAT_OVERLOADS

} // tjg
