#pragma once

#include <tjg/bits/unicode.hpp>
#include <tjg/display_width.hpp>
#include <tjg/utf_transcode.hpp>

#include <format>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>

namespace tjg::detail {

template<TextCodeUnit Char>
using native_format_char = std::conditional_t<
  std::same_as<Char, char> || std::same_as<Char, char8_t>, char, wchar_t>;

template<CharType Native, TextCodeUnit From>
constexpr auto native_format_text(std::basic_string_view<From> text)
  -> std::basic_string<Native>
{
  if constexpr (std::same_as<Native, char>) {
    const auto utf8 = tjg::utf_transcode<char8_t>(text);
    return {utf8.begin(), utf8.end()};
  } else {
    return tjg::utf_transcode<wchar_t>(text);
  }
} // native_format_text

template<TextCodeUnit To, CharType Native>
auto native_format_result(std::basic_string_view<Native> text)
  -> std::basic_string<To>
{
  if constexpr (std::same_as<Native, char>) {
    const std::u8string utf8{text.begin(), text.end()};
    return tjg::utf_transcode<To>(utf8);
  } else {
    return tjg::utf_transcode<To>(text);
  }
} // native_format_result

template<CharType Native>
constexpr auto format_presentation(std::basic_format_parse_context<Native>& ctx)
  -> Native
{
  auto last = Native{};
  unsigned depth = 0;
  for (auto it = ctx.begin(); it != ctx.end(); ++it) {
    if (*it == Native{'}'} && depth == 0)
      break;
    if      (*it == Native{'{'}) ++depth;
    else if (*it == Native{'}'}) --depth;
    last = *it;
  }
  return last;
} // format_presentation

// Standard formatting's narrow context uses UTF-8 internally.
template<CharType Native>
struct text_format_spec {
  std::size_t width = 0;
  std::size_t precision = std::numeric_limits<std::size_t>::max();
  int width_arg     = -1;
  int precision_arg = -1;
  char alignment    = '<';
  bool debug        = false;
  Native _fill[4]   = {Native{' '}};
  std::size_t _fill_size = 1;

  [[noreturn]] static void fail(const char* message)
  { tjg::detail::Throw(std::format_error{message}); }

  constexpr auto fill() const noexcept -> std::basic_string_view<Native>
  { return {_fill, _fill_size}; }

  constexpr void set_fill(std::basic_string_view<Native> value) {
    if (value.size() > 4)
      fail("invalid fill character");
    _fill_size = value.size();
    for (std::size_t i = 0; i < _fill_size; ++i)
      _fill[i] = value[i];
  } // set_fill

  template<bool UnicodeFill = false, bool Character = false>
  constexpr auto parse(std::basic_format_parse_context<Native>& ctx)
    -> decltype(ctx.begin())
  {
    auto it = ctx.begin();
    const auto end = ctx.end();
    if (it == end || *it == Native{'}'})
      return it;

    const auto align = [](Native c) -> bool {
      return c == Native{'<'} || c == Native{'>'} || c == Native{'^'};
    }; // align

    const auto rest = std::basic_string_view<Native>{it, end};

    const auto cp = [&] {
      if constexpr (!UnicodeFill) {
        return unicode::utf8_character{static_cast<char32_t>(
                  static_cast<std::make_unsigned_t<Native>>(rest.front())), 1};
      }
      else if constexpr (std::same_as<Native, char>) {
        return unicode::decode_utf8(rest);
      }
      else {
        return unicode::decode(rest);
      }
    }();

    auto next = it + static_cast<std::ptrdiff_t>(cp.size);
    if (next != end && align(*next)) {
      if (*it == Native{'{'} || *it == Native{'}'}
          || cp.value == unicode::invalid_code_point)
      { fail("invalid fill character"); }
      set_fill({it, next});
      alignment = static_cast<char>(*next);
      it = next + 1;
    } else if (align(*it)) {
      alignment = static_cast<char>(*it++);
    }

    auto number = [&]() constexpr -> int {
      int value = 0;
      if (it == end || *it < Native{'0'} || *it > Native{'9'})
        fail("expected a number");
      while (it != end && *it >= Native{'0'} && *it <= Native{'9'}) {
        const auto digit = static_cast<int>(*it++ - Native{'0'});
        if (value > (std::numeric_limits<int>::max() - digit) / 10)
          fail("format specification is too large");
        value = 10 * value + digit;
      }
      return value;
    }; // number

    auto argument = [&]() constexpr -> int {
      ++it;
      int id;
      if (it != end && *it == Native{'}'}) {
        const auto index = ctx.next_arg_id();
        if (index > static_cast<std::size_t>(std::numeric_limits<int>::max()))
          fail("argument index is too large");
        id = static_cast<int>(index);
      } else {
        if (it == end)
          fail("invalid dynamic specification");
        id = *it == Native{'0'} ? (++it, 0) : number();
        ctx.check_arg_id(static_cast<std::size_t>(id));
      }
      if (it == end || *it != Native{'}'})
        fail("invalid dynamic specification");
      ++it;
      return id;
    }; // argument

    if (it != end && *it == Native{'0'})
      fail("invalid string format flag");

    if (it != end && *it >= Native{'1'} && *it <= Native{'9'})
      width = static_cast<std::size_t>(number());
    else if (it != end && *it == Native{'{'})
      width_arg = argument();

    if (it != end && *it == Native{'.'}) {
      if constexpr (Character) {
        fail("character format does not accept precision");
      } else {
        ++it;
        if (it != end && *it == Native{'{'}) precision_arg = argument();
        else precision = static_cast<std::size_t>(number());
      }
    }
    constexpr auto presentation = Character ? Native{'c'} : Native{'s'};
    if (it != end && (*it == presentation || *it == Native{'?'}))
      debug = *it++ == Native{'?'};
    if (it != end && *it != Native{'}'})
      fail("invalid text format specification");
    return it;
  } // parse

  template<typename Context>
  auto resolve(Context& ctx) const -> text_format_spec {
    auto result = *this;

    auto get = [&](int id) -> std::size_t {

      auto visitor = [](auto value) -> std::size_t {
        using T = decltype(value);
        if constexpr (std::integral<T> && !std::same_as<T, bool>
                      && !TextCodeUnit<T> && !std::same_as<T, signed char>
                      && !std::same_as<T, unsigned char>)
        {
          if (std::cmp_less(value, 0)
              || std::cmp_greater(value, std::numeric_limits<int>::max()))
          { fail("invalid dynamic width or precision"); }
          return static_cast<std::size_t>(value);
        } else {
          fail("dynamic width or precision is not an integer");
        }
      }; // visitor

      auto arg = ctx.arg(static_cast<std::size_t>(id));
      if constexpr (requires { arg.visit(visitor); })
        return arg.visit(visitor);
      else
        return std::visit_format_arg(visitor, arg);
    }; // get

    if (width_arg >= 0)     result.width     = get(width_arg);
    if (precision_arg >= 0) result.precision = get(precision_arg);
    return result;
  } // resolve

  template<typename OutputIt>
  auto pad(OutputIt out, std::size_t count) const -> OutputIt {
    while (count-- != 0)
      for (auto c : fill()) *out++ = c;
    return out;
  } // pad

  template<TextCodeUnit From, typename Context>
  auto write(std::basic_string_view<From> text, Context& ctx) const {
    const auto resolved = resolve(ctx);
    const auto [units, columns] = text_prefix(text, resolved.precision);
    const auto padding = resolved.width > columns ? resolved.width - columns : 0;
    const auto left = resolved.alignment == '>' ? padding
                    : resolved.alignment == '^' ? padding / 2
                    :                             0;
    auto out = resolved.pad(ctx.out(), left);
    const auto native = native_format_text<Native>(text.substr(0, units));
    for (auto c : native) *out++ = c;
    return resolved.pad(std::move(out), padding - left);
  } // write
}; // text_format_spec

// Quote the original code units before any lossy transcoding. Use the
// destination restriction only for debug presentation.
template<TextCodeUnit To, TextCodeUnit From>
auto format_quote(std::basic_string_view<From> text, char delimiter = '"')
  -> std::basic_string<From>
{
  std::basic_string<From> result;

  auto escape = [&](std::uint32_t value, int digits, char prefix) {
    result.push_back(From{'\\'});
    result.push_back(static_cast<From>(prefix));
    for (int shift = 4 * (digits - 1); shift >= 0; shift -= 4) {
      result.push_back(
                static_cast<From>("0123456789abcdef"[(value >> shift) & 0x0f]));
    }
  }; // escape

  result.push_back(static_cast<From>(delimiter));
  while (!text.empty()) {
    const auto [value, size] = unicode::decode(text);

    if (value == unicode::invalid_code_point) {
      const auto unit = static_cast<std::uint32_t>(
                        static_cast<std::make_unsigned_t<From>>(text.front()));
      escape(unit, 2 * sizeof(From), sizeof(From) == 1 ? 'x'
                                   : sizeof(From) == 2 ? 'u'
                                   :                     'U');
    }
    else if (value == '\n' || value == '\r' || value == '\t' || value == '\\'
          || value == static_cast<unsigned char>(delimiter))
    {
      result.push_back(From{'\\'});
      result.push_back(static_cast<From>(value == '\n' ? 'n'
                                       : value == '\r' ? 'r'
                                       : value == '\t' ? 't'
                                       : value));
    } else {
      const bool printable = CharType<From> ? value >= 0x20 && value < 0x7f
                                            : unicode::is_printable(value);
      if (!printable || (std::same_as<To, char> && value > 0xff)) {
        escape(value, value <= 0x00ff ? 2
                    : value <= 0xffff ? 4
                    :                   8, value <= 0x00ff ? 'x'
                                         : value <= 0xffff ? 'u'
                                         :                   'U');
      } else {
        result.append(text.substr(0, size));
      }
    }
    text.remove_prefix(size);
  }
  result.push_back(static_cast<From>(delimiter));
  return result;
} // format_quote

} // tjg::detail
