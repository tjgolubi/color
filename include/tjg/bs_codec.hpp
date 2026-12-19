/// @file
/// Policy-based encoding and decoding of backslash escapes.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/bits/unicode.hpp>
#include <tjg/color/bits/error-support.hpp>
#include <tjg/utility.hpp>

#include <stdexcept>
#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <cstddef>
#include <cstdint>

namespace tjg {

/**
 * Selects the kinds of backslash escape the codec supports.
 *
 * The flags are independent. Combine them with `operator|` and test or
 * clear selected flags with `operator&` and `operator~`.
 * Numeric escapes produce a single output code unit. Unicode escapes
 * produce a scalar value encoded according to the selected output encoding.
 * Control escapes are `\a`, `\b`, `\e`, `\f`, `\n`, `\r`, `\t`, and `\v`.
 */
enum class bs_kind : unsigned {
  none        = 0,      ///< Recognize no escapes.
  control     = 1 << 0, ///< Recognize control escapes, including ESC.
  punctuation = 1 << 1, ///< Recognize quotes, backquotes, and question marks.
  backslash   = 1 << 2, ///< Recognize `\\`.
  numeric     = 1 << 3, ///< Recognize octal and hexadecimal code-unit escapes.
  unicode     = 1 << 4, ///< Recognize `\uNNNN`, `\UNNNNNNNN`, and `\u{N...}`.
};

/// Returns the union of two sets of escape kinds.
constexpr auto operator|(bs_kind lhs, bs_kind rhs) noexcept -> bs_kind
{
  return enum_cast<bs_kind>(std::to_underlying(lhs) | std::to_underlying(rhs));
}

/// Returns the escape kinds common to both masks.
constexpr auto operator&(bs_kind lhs, bs_kind rhs) noexcept -> bs_kind
{
  return enum_cast<bs_kind>(std::to_underlying(lhs) & std::to_underlying(rhs));
}

/// Adds the escape kinds in `rhs` to `lhs` and returns `lhs` by reference.
constexpr auto operator|=(bs_kind& lhs, bs_kind rhs) noexcept -> bs_kind&
{ return lhs = lhs | rhs; }

/// Complements the bits in an escape-kind mask.
constexpr auto operator~(bs_kind value) noexcept -> bs_kind
{ return enum_cast<bs_kind>(~std::to_underlying(value)); }

/// Retains the common escape kinds in `lhs` and returns it by reference.
constexpr auto operator&=(bs_kind& lhs, bs_kind rhs) noexcept -> bs_kind&
{ return lhs = lhs & rhs; }

/**
 * Selects the encoding of ordinary text and decoded Unicode scalars.
 *
 * The encoding is independent of the output character type. Its code units
 * must fit that type: at least 8 bits for Latin-1 or UTF-8, 16 for UTF-16,
 * and 32 for UTF-32.
 */
enum class bs_encoding {
  native, ///< Use the output type's default encoding.
  latin1, ///< Encode U+0000 through U+00FF as single code units.
  utf8,   ///< Encode each Unicode scalar as one to four UTF-8 units.
  utf16,  ///< Encode each Unicode scalar as one or two UTF-16 units.
  utf32,  ///< Encode each Unicode scalar as one UTF-32 unit.
};

/**
 * Selects how the codec handles undecodable or unrepresentable input.
 *
 * In preserve mode, an undecodable backslash is copied and scanning continues
 * at the following input unit. Unrepresentable Latin-1 scalars become `?`.
 * Malformed UTF input requiring transcoding becomes U+FFFD in UTF output or
 * `?` in Latin-1 output. The other modes leave the offending input unconsumed.
 * Encoding in preserve mode writes the original character when no enabled
 * escape can represent it, or substitutes `?` if it cannot be represented.
 * Output already written is retained in every mode.
 */
enum class bs_error {
  preserve, ///< Preserve undecodable escapes and substitute lost text.
  stop,     ///< Return the original input position of the error.
  strict,   ///< Throw, or stop if exceptions are disabled.
};

namespace detail {

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
inline constexpr bool bs_exceptions = true;
#else
inline constexpr bool bs_exceptions = false;
#endif

template<TextCodeUnit Char>
inline constexpr bs_encoding default_bs_encoding =
    std::same_as<Char, char>     ? bs_encoding::latin1
  : std::same_as<Char, char8_t>  ? bs_encoding::utf8
  : std::same_as<Char, char16_t>
    || (std::same_as<Char, wchar_t> && sizeof(wchar_t) == 2)
                                ? bs_encoding::utf16
                                : bs_encoding::utf32;

template<TextCodeUnit Char>
inline constexpr bs_kind default_bs_kinds = bs_kind::control
  | bs_kind::punctuation | bs_kind::backslash | bs_kind::numeric
  | (CharType<Char> ? bs_kind::none : bs_kind::unicode);

} // detail

/**
 * Configures backslash encoding and decoding at compile time.
 *
 * The policy satisfies `BsPolicy`. The string-returning codec functions
 * always use preserve mode. `bs_encode_policy` adds the encoder's predicate.
 * @tparam Kinds Mask of supported escape kinds.
 * @tparam Encoding Encoding of ordinary text and decoded Unicode scalars.
 * @tparam Error Handling of undecodable or unrepresentable input.
 */
template<bs_kind Kinds, bs_encoding Encoding, bs_error Error = bs_error::stop>
struct bs_policy {
  static constexpr auto kinds = Kinds;       ///< Enabled escape kinds.
  static constexpr auto encoding = Encoding; ///< Selected output encoding.
  static constexpr auto on_error = Error;     ///< Selected error handling.

  /// True if the codec's error policy cannot throw.
  /// An output iterator can still throw independently of this value.
  static constexpr bool isnoexcept = Error != bs_error::strict
                                    || !detail::bs_exceptions;
}; // bs_policy

/**
 * Selects the default common policy for an output character type.
 *
 * Enables control, punctuation, backslash, and numeric escapes for all five
 * character types. Unicode escapes are also enabled for `char8_t`,
 * `char16_t`, and `char32_t`.
 *
 * The default output encoding is Latin-1 for `char`, UTF-8 for `char8_t`,
 * UTF-16 for `char16_t`, and UTF-32 for `char32_t`. For `wchar_t`, it is
 * UTF-16 or UTF-32 according to the width of the type. The error mode is
 * `bs_error::stop`.
 * @tparam OChar Output code-unit type.
 */
template<TextCodeUnit OChar>
using DefaultBsPolicy = bs_policy<detail::default_bs_kinds<OChar>,
                                 detail::default_bs_encoding<OChar>>;

/**
 * Recognizes types that supply the codec's three compile-time settings.
 *
 * The required members are `kinds`, `encoding`, and `on_error`. They must be
 * constant expressions usable as template arguments of types `bs_kind`,
 * `bs_encoding`, and `bs_error`, respectively.
 * @tparam Policy Type tested for the required settings.
 */
template<typename Policy>
concept BsPolicy = requires {
  typename std::integral_constant<bs_kind, Policy::kinds>;
  typename std::integral_constant<bs_encoding, Policy::encoding>;
  typename std::integral_constant<bs_error, Policy::on_error>;
};

/// Selects the C0 and C1 control characters, including DEL.
[[nodiscard]] constexpr auto bs_escape_controls(char32_t cp) noexcept -> bool
{ return cp < 0x20 || (cp >= 0x7f && cp <= 0x9f); }

/// Selects control characters, double quotes, and backslashes.
[[nodiscard]] constexpr auto bs_escape_default(char32_t cp) noexcept -> bool
{ return bs_escape_controls(cp) || cp == U'"' || cp == U'\\'; }

/// Selects control characters, apostrophes, and backslashes.
[[nodiscard]] constexpr auto bs_escape_single_quoted(char32_t cp) noexcept
  -> bool
{ return bs_escape_controls(cp) || cp == U'\'' || cp == U'\\'; }

/// Selects control characters, backslashes, and all non-ASCII characters.
[[nodiscard]] constexpr auto bs_escape_ascii(char32_t cp) noexcept -> bool
{ return bs_escape_controls(cp) || cp == U'\\' || cp >= 0x80; }

/**
 * Extends a common policy with a predicate selecting characters to escape.
 * @tparam Base Common policy supplying kinds, encoding, and error mode.
 * @tparam ShouldEscape Non-throwing callable accepting a Unicode code point
 *         and returning bool.
 */
template<BsPolicy Base, auto ShouldEscape = bs_escape_default>
struct bs_encode_policy : Base {
  static constexpr auto should_escape = ShouldEscape;
};

/// Recognizes a common policy with a non-throwing escape predicate.
template<typename Policy>
concept BsEncodePolicy = BsPolicy<Policy> && requires(char32_t cp) {
  { Policy::should_escape(cp) } noexcept -> std::same_as<bool>;
};

/// Selects the default common policy and escape predicate for an output type.
template<TextCodeUnit OChar>
using DefaultBsEncodePolicy = bs_encode_policy<DefaultBsPolicy<OChar>>;

namespace detail {

template<BsPolicy Policy, bs_kind Kind>
inline constexpr bool bs_enabled = (Policy::kinds & Kind) != bs_kind::none;

template<TextCodeUnit Char, BsPolicy Policy>
inline constexpr bs_encoding bs_output_encoding =
  Policy::encoding == bs_encoding::native ? default_bs_encoding<Char>
                                          : Policy::encoding;

template<typename OutIt, typename OChar>
inline constexpr bool bs_nothrow_output =
    noexcept(*std::declval<OutIt&>()++ = std::declval<OChar>())
    && std::is_nothrow_move_constructible_v<OutIt>;

enum class bs_failure { none, invalid, out_of_range, unrepresentable,
                        unavailable_escape };

struct bs_number {
  std::uint32_t value{};
  std::size_t size{};
  bs_failure error{bs_failure::invalid};
};

constexpr auto bs_digit(auto ch) noexcept -> int {
  if (ch >= '0' && ch <= '9') return static_cast<int>(ch - '0');
  if (ch >= 'a' && ch <= 'f') return static_cast<int>(ch - 'a') + 10;
  if (ch >= 'A' && ch <= 'F') return static_cast<int>(ch - 'A') + 10;
  return -1;
}

// Read digits without overflowing. A delimited number must end with '}'.
template<TextCodeUnit Char>
constexpr auto bs_read_number(std::basic_string_view<Char> text,
                              unsigned base, std::size_t min_digits,
                              std::size_t max_digits, std::uint32_t maximum,
                              bool delimited = false) noexcept -> bs_number
{
  auto result = bs_number{};
  auto overflow = false;
  while (result.size < text.size() && result.size < max_digits) {
    const auto digit = bs_digit(text[result.size]);
    if (digit < 0 || static_cast<unsigned>(digit) >= base) break;
    if (!overflow) {
      const auto d = static_cast<std::uint32_t>(digit);
      if (d > maximum || result.value > (maximum - d) / base)
        overflow = true;
      else
        result.value = result.value * base + d;
    }
    ++result.size;
  }
  if (result.size < min_digits) return result;
  if (delimited) {
    if (result.size == text.size() || text[result.size] != '}') return result;
    ++result.size;
  }
  result.error = overflow ? bs_failure::out_of_range : bs_failure::none;
  return result;
}

template<TextCodeUnit OChar>
struct bs_escape {
  std::array<OChar, 4> units{};
  std::size_t count{};
  std::size_t consumed{};
  bs_failure error{bs_failure::invalid};
};

template<TextCodeUnit OChar>
constexpr auto bs_single(OChar value, std::size_t consumed = 2) noexcept
  -> bs_escape<OChar>
{ return {{value}, 1, consumed, bs_failure::none}; }

// Encode a validated Unicode scalar. Latin-1 cannot represent every scalar.
template<TextCodeUnit OChar, bs_encoding Encoding>
constexpr auto bs_scalar(char32_t value) noexcept
  -> bs_escape<OChar>
{
  auto result = bs_escape<OChar>{};
  result.error = bs_failure::none;
  auto out = result.units.data();
  using unsigned_char = std::make_unsigned_t<OChar>;
  constexpr auto bits = std::numeric_limits<unsigned_char>::digits;
  if constexpr (Encoding == bs_encoding::latin1) {
    static_assert(bits >= 8);
    if (value > 255) {
      value = U'?';
      result.error = bs_failure::unrepresentable;
    }
    *out++ = static_cast<OChar>(value);
  }
  else if constexpr (Encoding == bs_encoding::utf8) {
    static_assert(bits >= 8);
    out = unicode::write_utf8_scalar<OChar>(value, out);
  }
  else if constexpr (Encoding == bs_encoding::utf16) {
    static_assert(bits >= 16);
    out = unicode::write_wide_scalar<char16_t>(value, out);
  }
  else if constexpr (Encoding == bs_encoding::utf32) {
    static_assert(bits >= 32);
    out = unicode::write_wide_scalar<char32_t>(value, out);
  }
  result.count = static_cast<std::size_t>(out - result.units.data());
  return result;
}

template<TextCodeUnit OChar, bs_encoding Encoding>
constexpr auto bs_unicode(bs_number number, std::size_t prefix) noexcept
  -> bs_escape<OChar>
{
  if (number.error != bs_failure::none)
    return {{}, 0, 0, number.error};
  if (number.value >= 0xd800 && number.value <= 0xdfff) return {};
  auto result = bs_scalar<OChar, Encoding>(static_cast<char32_t>(number.value));
  result.consumed = prefix + number.size;
  return result;
}

template<TextCodeUnit OChar, BsPolicy Policy, TextCodeUnit IChar>
constexpr auto bs_read_escape(std::basic_string_view<IChar> text) noexcept
  -> bs_escape<OChar>
{
  if (text.size() < 2) return {};
  const auto ch = text[1];
  if constexpr (bs_enabled<Policy, bs_kind::control>) {
    switch (ch) {
      case 'a': return bs_single(OChar{'\a'});
      case 'b': return bs_single(OChar{'\b'});
      case 'e': return bs_single(OChar{'\x1b'});
      case 'f': return bs_single(OChar{'\f'});
      case 'n': return bs_single(OChar{'\n'});
      case 'r': return bs_single(OChar{'\r'});
      case 't': return bs_single(OChar{'\t'});
      case 'v': return bs_single(OChar{'\v'});
    }
  }
  if constexpr (bs_enabled<Policy, bs_kind::punctuation>) {
    if (ch == '\'' || ch == '"' || ch == '`' || ch == '?')
      return bs_single(static_cast<OChar>(ch));
  }
  if constexpr (bs_enabled<Policy, bs_kind::backslash>) {
    if (ch == '\\') return bs_single(OChar{'\\'});
  }

  constexpr auto unlimited = std::numeric_limits<std::size_t>::max();
  if constexpr (bs_enabled<Policy, bs_kind::numeric>) {
    constexpr auto maximum =
      std::numeric_limits<std::make_unsigned_t<OChar>>::max();
    auto number = bs_number{};
    auto prefix = std::size_t{2};
    if (ch >= '0' && ch <= '7') {
      prefix = 1;
      number = bs_read_number(text.substr(prefix), 8, 1, 3, maximum);
    }
    else if (ch == 'x' || ch == 'o') {
      const auto braced = text.size() > 2 && text[2] == '{';
      if (ch == 'o' && !braced) return {};
      if (braced) ++prefix;
      number = bs_read_number(text.substr(prefix), ch == 'x' ? 16 : 8,
                               1, unlimited, maximum, braced);
    }
    else {
      prefix = 0;
    }
    if (prefix != 0) {
      if (number.error != bs_failure::none)
        return {{}, 0, 0, number.error};
      return bs_single(static_cast<OChar>(number.value), prefix + number.size);
    }
  }

  if constexpr (bs_enabled<Policy, bs_kind::unicode>) {
    if (ch == 'u' || ch == 'U') {
      const auto braced = ch == 'u' && text.size() > 2 && text[2] == '{';
      const auto prefix = braced ? std::size_t{3} : std::size_t{2};
      const auto digits = ch == 'u' ? 4u : 8u;
      const auto number = bs_read_number(text.substr(prefix), 16,
                        braced ? 1 : digits, braced ? unlimited : digits,
                        0x10ffffu, braced);
      return bs_unicode<OChar, bs_output_encoding<OChar, Policy>>(number,
                                                                   prefix);
    }
  }
  return {};
}

#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
[[noreturn]] inline void bs_throw(bs_failure error) {
  if (error == bs_failure::unavailable_escape)
    tjg::detail::Throw(std::invalid_argument{"no enabled escape for character"});
  if (error == bs_failure::unrepresentable)
    tjg::detail::Throw(std::out_of_range{"text is not representable in Latin-1"});
  if (error == bs_failure::out_of_range)
    tjg::detail::Throw(std::out_of_range{"backslash escape is out of range"});
  tjg::detail::Throw(std::invalid_argument{
      "unknown or malformed backslash escape or Unicode input"});
}
#endif

template<TextCodeUnit Char>
constexpr auto bs_input_scalar(std::basic_string_view<Char> text) noexcept
  -> unicode::utf8_character
{
  if constexpr (std::same_as<Char, char>)
    return {static_cast<unsigned char>(text.front()), 1};
  else
    return unicode::decode(text);
}

template<TextCodeUnit OChar, std::output_iterator<OChar> OutIt>
constexpr void bs_write(OutIt& out, const bs_escape<OChar>& value)
  noexcept(bs_nothrow_output<OutIt, OChar>)
{
  std::for_each_n(value.units.begin(), value.count,
                  [&out](OChar unit) { *out++ = OChar{unit}; });
}

template<TextCodeUnit OChar, BsPolicy Policy, TextCodeUnit IChar,
         std::output_iterator<OChar> OutIt>
constexpr auto bs_write_literal(OutIt& out, std::basic_string_view<IChar> text,
                                char32_t value)
  noexcept(bs_nothrow_output<OutIt, OChar>) -> bs_failure
{
  constexpr auto encoding = bs_output_encoding<OChar, Policy>;
  if constexpr (std::same_as<OChar, IChar>
                && encoding == default_bs_encoding<IChar>) {
    for (const auto unit : text) *out++ = OChar{unit};
  }
  else {
    if (value == unicode::invalid_code_point) {
      if constexpr (Policy::on_error != bs_error::preserve)
        return bs_failure::invalid;
      else
        value = U'\ufffd';
    }
    const auto encoded = bs_scalar<OChar, encoding>(value);
    if constexpr (Policy::on_error != bs_error::preserve)
      if (encoded.error != bs_failure::none) return encoded.error;
    bs_write(out, encoded);
  }
  return bs_failure::none;
}

// Prefer a short escape when its kind is enabled.
template<BsPolicy Policy>
constexpr auto bs_short_escape(char32_t cp) noexcept -> char {
  if constexpr (bs_enabled<Policy, bs_kind::control>) {
    switch (cp) {
      case '\a':   return 'a';
      case '\b':   return 'b';
      case '\x1b': return 'e';
      case '\f':   return 'f';
      case '\n':   return 'n';
      case '\r':   return 'r';
      case '\t':   return 't';
      case '\v':   return 'v';
    }
  }
  if constexpr (bs_enabled<Policy, bs_kind::punctuation>)
    if (cp == '\'' || cp == '"' || cp == '`' || cp == '?')
      return static_cast<char>(cp);
  if constexpr (bs_enabled<Policy, bs_kind::backslash>)
    if (cp == '\\') return '\\';
  return '\0';
}

template<TextCodeUnit OChar, std::output_iterator<OChar> OutIt>
constexpr void bs_write_hex(OutIt& out, char kind, std::uint32_t value)
  noexcept(bs_nothrow_output<OutIt, OChar>)
{
  constexpr auto digits = "0123456789abcdef";
  auto buffer = std::array<char, 8>{};
  auto count = std::size_t{0};
  do {
    buffer[count++] = digits[value & 0xfu];
    value >>= 4;
  } while (value != 0);
  *out++ = OChar{'\\'};
  *out++ = static_cast<OChar>(kind);
  *out++ = OChar{'{'};
  while (count != 0) *out++ = static_cast<OChar>(buffer[--count]);
  *out++ = OChar{'}'};
}

template<TextCodeUnit OChar, std::output_iterator<OChar> OutIt>
constexpr void bs_write_numeric(OutIt& out, OChar value)
  noexcept(bs_nothrow_output<OutIt, OChar>)
{
  using unsigned_char = std::make_unsigned_t<OChar>;
  bs_write_hex<OChar>(out, 'x', static_cast<unsigned_char>(value));
}

// Numeric escapes describe output code units; Unicode escapes describe scalars.
template<TextCodeUnit OChar, BsEncodePolicy Policy,
         std::output_iterator<OChar> OutIt>
constexpr auto bs_write_escape(OutIt& out, char32_t cp,
                                const bs_escape<OChar>& encoded)
  noexcept(bs_nothrow_output<OutIt, OChar>) -> bs_failure
{
  if (const auto short_code = bs_short_escape<Policy>(cp)) {
    *out++ = OChar{'\\'};
    *out++ = static_cast<OChar>(short_code);
    return bs_failure::none;
  }
  if constexpr (bs_enabled<Policy, bs_kind::numeric>) {
    if (encoded.error == bs_failure::none && encoded.count == 1) {
      bs_write_numeric(out, encoded.units[0]);
      return bs_failure::none;
    }
  }
  if constexpr (bs_enabled<Policy, bs_kind::unicode>) {
    bs_write_hex<OChar>(out, 'u', cp);
    return bs_failure::none;
  }
  else {
    if constexpr (bs_enabled<Policy, bs_kind::numeric>) {
      if (encoded.error == bs_failure::none) {
        for (std::size_t i = 0; i < encoded.count; ++i)
          bs_write_numeric(out, encoded.units[i]);
        return bs_failure::none;
      }
    }
    return encoded.error == bs_failure::none ? bs_failure::unavailable_escape
                                             : encoded.error;
  }
}

template<typename Text>
concept BsText = requires(const Text& text) {
  std::basic_string_view{text};
  requires TextCodeUnit<typename decltype(std::basic_string_view{text})
                                  ::value_type>;
};

} // detail

/**
 * Decodes backslash escapes through an output iterator and reports where
 * decoding stopped.
 *
 * The policy selects escape kinds, output encoding, and error handling.
 * Ordinary `char` input uses Latin-1. Wide and explicitly encoded UTF input
 * is decoded one Unicode code point at a time. The input and output may use
 * different character types and encodings. Strings and views can contain
 * embedded nulls. Each escape is processed once.
 *
 * Numeric escapes accept one to three octal digits, one or more hexadecimal
 * digits after `\x`, and nonempty delimited forms `\o{...}` and `\x{...}`.
 * They produce a single output code unit whose value must fit the unsigned
 * representation of `OChar`. Unicode escapes accept four hex digits after
 * `\u`, eight after `\U`, or one or more in `\u{...}`. They encode valid
 * Unicode scalars according to the output policy.
 *
 * On an error, preserve mode copies undecodable backslashes and continues.
 * It substitutes `?` for unrepresentable Latin-1 scalars and U+FFFD for
 * malformed input requiring UTF transcoding. Stop mode and strict mode with
 * exceptions disabled leave the offending escape or code point unconsumed.
 * Strict mode with exceptions enabled throws. Output already written is
 * retained. Ordinary code units, including malformed UTF, are copied unchanged
 * when both character types match and the output uses the default encoding.
 *
 * Supports constant evaluation with a suitable output iterator. The function
 * is `noexcept` when the error policy cannot throw and writing and moving the
 * output iterator are non-throwing.
 *
 * @tparam OChar Output code-unit type.
 * @tparam Policy Compile-time decoder configuration.
 * @tparam OutIt Output iterator type, deduced from `out`.
 * @tparam IChar Input code-unit type, deduced from `input`.
 * @param out Iterator receiving decoded code units.
 * @param input Borrowed input text.
 * @param offset Starting code-unit position in the original input view.
 * @return The advanced output iterator and the original input code-unit
 *         position of an error, or `std::basic_string_view<IChar>::npos` on
 *         completion.
 * @pre `offset <= input.size()`.
 * @pre Output must preserve unread input.
 * @pre The output type must accommodate the selected encoding's code units.
 * @throws std::invalid_argument In strict mode, for unknown, disabled, or
 *         malformed escapes or malformed input requiring transcoding.
 * @throws std::out_of_range In strict mode, for overflowing numeric or
 *         Unicode escapes and scalars unrepresentable in Latin-1.
 * @see bs_decode(), bs_kind, bs_encoding, bs_error
 */
template<TextCodeUnit OChar, BsPolicy Policy = DefaultBsPolicy<OChar>,
         std::output_iterator<OChar> OutIt, TextCodeUnit IChar>
constexpr auto bs_decode_to(OutIt out, std::basic_string_view<IChar> input,
                            std::size_t offset = 0)
  noexcept((Policy::on_error != bs_error::strict || !detail::bs_exceptions)
           && detail::bs_nothrow_output<OutIt, OChar>)
  -> std::pair<OutIt, std::size_t>
{
  TJG_EXPECTS(offset <= input.size(), "bs_decode_to: offset out of range");
  for (auto pos = offset; pos < input.size();) {
    const auto remaining = input.substr(pos);
    auto error = detail::bs_failure::none;
    if (remaining.front() == IChar{'\\'}) {
      const auto escape = detail::bs_read_escape<OChar, Policy>(remaining);
      error = escape.error;
      if (error == detail::bs_failure::none
          || (Policy::on_error == bs_error::preserve
              && error == detail::bs_failure::unrepresentable)) {
        detail::bs_write(out, escape);
        pos += escape.consumed;
        continue;
      }
      if constexpr (Policy::on_error == bs_error::preserve) {
        *out++ = OChar{'\\'};
        ++pos;
        continue;
      }
    }
    else {
      const auto scalar = detail::bs_input_scalar(remaining);
      error = detail::bs_write_literal<OChar, Policy>(out,
                          remaining.substr(0, scalar.size), scalar.value);
      if (error == detail::bs_failure::none) {
        pos += scalar.size;
        continue;
      }
    }
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
    if constexpr (Policy::on_error == bs_error::strict)
      detail::bs_throw(error);
    else
#endif
      return {std::move(out), pos};
  }
  return {std::move(out), input.npos};
} // bs_decode_to

/**
 * Decodes backslash escapes into an owning string, preserving undecodable
 * escapes.
 *
 * Accepts a string, string view, or null-terminated string of any of the five
 * character types. Sized inputs preserve embedded nulls. The returned string
 * uses the input character type unless `OChar` specifies another type.
 *
 * The function uses the escape kinds and output encoding from `Policy`,
 * defaulting to `DefaultBsPolicy` for the result type. It always uses
 * `bs_error::preserve`. Malformed, unknown, and disabled escapes retain
 * their backslash, and an unrepresentable Latin-1 scalar becomes `?`.
 * See `bs_decode_to()` for the decoding grammar and conversion rules.
 *
 * Supports constant evaluation when the standard library supports constexpr
 * strings and any allocated storage is released within that evaluation.
 * String allocation and growth can throw.
 *
 * @tparam OChar Output code-unit type, or `void` to use the input type.
 * @tparam Policy Decoder policy, or `void` to select the default policy.
 * @tparam Text Text type from which a string view can be deduced.
 * @param text Input text.
 * @return An owning `std::basic_string` of the selected character type.
 * @see bs_decode_to()
 */
template<typename OChar = void, typename Policy = void, typename Text>
  requires (std::same_as<OChar, void> || TextCodeUnit<OChar>)
        && (std::same_as<Policy, void> || BsPolicy<Policy>)
        && detail::BsText<Text>
[[nodiscard]] constexpr auto bs_decode(const Text& text)
{
  const auto input = std::basic_string_view{text};
  using IChar = typename decltype(input)::value_type;
  using Char = std::conditional_t<std::same_as<OChar, void>, IChar, OChar>;
  using selected = std::conditional_t<std::same_as<Policy, void>,
                                      DefaultBsPolicy<Char>, Policy>;
  using preserve_policy = bs_policy<selected::kinds, selected::encoding,
                                     bs_error::preserve>;
  auto result = std::basic_string<Char>{};
  result.reserve(input.size());
  const auto view = std::basic_string_view<IChar>{input.data(), input.size()};
  bs_decode_to<Char, preserve_policy>(std::back_inserter(result), view);
  return result;
}

/**
 * Encodes selected characters as backslash escapes through an output iterator.
 *
 * The input uses Latin-1 for `char` and the corresponding UTF encoding for
 * the other character types. The predicate selects which valid Unicode
 * scalars to escape, including backslashes. Scalars unrepresentable in the
 * selected output encoding must also be escaped if possible.
 *
 * Uses an enabled short escape first, then a delimited numeric escape for a
 * single representable output code unit. Otherwise uses a delimited Unicode
 * escape if enabled, or one numeric escape per encoded output unit. A malformed
 * input unit can be escaped numerically when the input and output types and
 * their default encodings match.
 *
 * When an escape is unavailable, preserve mode writes the ordinary character
 * if representable or `?` otherwise. Malformed units are preserved for
 * identical encodings and replaced during transcoding as in `bs_decode_to()`.
 * Stop mode leaves the offending input unconsumed. Strict mode throws if
 * exceptions are enabled and otherwise stops. Output already written is
 * retained. Supports constant evaluation with a suitable iterator and
 * predicate.
 *
 * @tparam OChar Output code-unit type.
 * @tparam Policy Compile-time encoder configuration.
 * @tparam OutIt Output iterator type.
 * @tparam IChar Input code-unit type.
 * @param out Iterator receiving the encoded text.
 * @param input Borrowed input text.
 * @param offset Starting code-unit position in the original input view.
 * @return The advanced iterator and the input position of an error, or
 *         `std::basic_string_view<IChar>::npos` on completion.
 * @pre `offset <= input.size()`.
 * @pre Output must preserve unread input.
 * @throws std::invalid_argument In strict mode, for unavailable escapes or
 *         malformed input.
 * @throws std::out_of_range In strict mode, for characters unrepresentable
 *         in Latin-1 when no suitable escape is enabled.
 * @see bs_encode(), bs_decode_to()
 */
template<TextCodeUnit OChar,
         BsEncodePolicy Policy = DefaultBsEncodePolicy<OChar>,
         std::output_iterator<OChar> OutIt, TextCodeUnit IChar>
constexpr auto bs_encode_to(OutIt out, std::basic_string_view<IChar> input,
                            std::size_t offset = 0)
  noexcept((Policy::on_error != bs_error::strict || !detail::bs_exceptions)
           && detail::bs_nothrow_output<OutIt, OChar>)
  -> std::pair<OutIt, std::size_t>
{
  TJG_EXPECTS(offset <= input.size(), "bs_encode_to: offset out of range");
  constexpr auto encoding = detail::bs_output_encoding<OChar, Policy>;
  for (auto pos = offset; pos < input.size();) {
    const auto remaining = input.substr(pos);
    const auto scalar = detail::bs_input_scalar(remaining);
    auto error = detail::bs_failure::invalid;
    if (scalar.value != detail::unicode::invalid_code_point) {
      const auto encoded = detail::bs_scalar<OChar, encoding>(scalar.value);
      if (Policy::should_escape(scalar.value)
          || encoded.error != detail::bs_failure::none) {
        error = detail::bs_write_escape<OChar, Policy>(out, scalar.value,
                                                       encoded);
      }
      else {
        detail::bs_write(out, encoded);
        error = detail::bs_failure::none;
      }
    }
    else if constexpr (detail::bs_enabled<Policy, bs_kind::numeric>
                       && std::same_as<OChar, IChar>
                       && encoding == detail::default_bs_encoding<IChar>) {
      detail::bs_write_numeric(out, remaining.front());
      error = detail::bs_failure::none;
    }
    if constexpr (Policy::on_error == bs_error::preserve) {
      if (error != detail::bs_failure::none)
        detail::bs_write_literal<OChar, Policy>(out,
                         remaining.substr(0, scalar.size), scalar.value);
    }
    else if (error != detail::bs_failure::none) {
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
      if constexpr (Policy::on_error == bs_error::strict)
        detail::bs_throw(error);
      else
#endif
        return {std::move(out), pos};
    }
    pos += scalar.size;
  }
  return {std::move(out), input.npos};
} // bs_encode_to

/**
 * Encodes selected characters as backslash escapes into an owning string.
 *
 * Omit `OChar` to use the input character type and `Policy` to use
 * `DefaultBsEncodePolicy` for the output type. The function uses the policy's
 * predicate, kinds, and encoding with `bs_error::preserve`.
 * Accepts strings, string views, and null-terminated strings. Supports
 * constant evaluation when the standard library and predicate allow it.
 * @tparam OChar Output code-unit type or `void` for the input type.
 * @tparam Policy Encoder policy or `void` for the default policy.
 * @tparam Text Input text type.
 * @param text Input text.
 * @return An owning string in the selected code-unit type.
 * @see bs_encode_to(), bs_decode()
 */
template<typename OChar = void, typename Policy = void, typename Text>
  requires (std::same_as<OChar, void> || TextCodeUnit<OChar>)
        && (std::same_as<Policy, void> || BsEncodePolicy<Policy>)
        && detail::BsText<Text>
[[nodiscard]] constexpr auto bs_encode(const Text& text)
{
  const auto input = std::basic_string_view{text};
  using IChar = typename decltype(input)::value_type;
  using Char = std::conditional_t<std::same_as<OChar, void>, IChar, OChar>;
  using selected = std::conditional_t<std::same_as<Policy, void>,
                                      DefaultBsEncodePolicy<Char>, Policy>;
  using base = bs_policy<selected::kinds, selected::encoding,
                         bs_error::preserve>;
  using preserve_policy = bs_encode_policy<base, [](char32_t cp) noexcept {
    return selected::should_escape(cp);
  }>;
  auto result = std::basic_string<Char>{};
  result.reserve(input.size());
  const auto view = std::basic_string_view<IChar>{input.data(), input.size()};
  bs_encode_to<Char, preserve_policy>(std::back_inserter(result), view);
  return result;
}

} // tjg
