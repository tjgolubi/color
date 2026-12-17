# `tjg::bs_kind`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
enum class bs_kind : unsigned {
  none        = 0,
  control     = 1 << 0,
  punctuation = 1 << 1,
  backslash   = 1 << 2,
  numeric     = 1 << 3,
  unicode     = 1 << 4,
};
constexpr auto operator|(bs_kind lhs, bs_kind rhs) noexcept -> bs_kind;
constexpr auto operator&(bs_kind lhs, bs_kind rhs) noexcept -> bs_kind;
constexpr auto operator~(bs_kind value) noexcept -> bs_kind;
constexpr auto operator|=(bs_kind& lhs, bs_kind rhs) noexcept -> bs_kind&;
constexpr auto operator&=(bs_kind& lhs, bs_kind rhs) noexcept -> bs_kind&;
```

## Description

An independent bit mask selecting the escape kinds recognized by
[`bs_decode()`](bs_decode.md) and [`bs_decode_to()`](bs_decode_to.md),
or available to [`bs_encode()`](bs_encode.md) and [`bs_encode_to()`](bs_encode_to.md).

| Kind          | Recognized escape spellings                                 |
| ------------- | ----------------------------------------------------------- |
| `none`        | None.                                                       |
| `control`     | `\a`, `\b`, `\e`, `\f`, `\n`, `\r`, `\t`, `\v`           |
| `punctuation` | `\'`, `\"`, `` \` ``, `\?`                               |
| `backslash`   | `\\`                                                        |
| `numeric`     | `\nnn`, `\xN...`, `\o{N...}`, `\x{N...}`                   |
| `unicode`     | `\uNNNN`, `\UNNNNNNNN`, `\u{N...}`                         |

Combine and query kinds using bitwise OR and AND. Use complement with AND
to disable selected kinds. All mask operations are `constexpr` and
`noexcept`. Assignment operations return a reference to their left operand.

The backquote escape and `\e` for ESC (U+001B) are library extensions.
Named Unicode escapes (`\N{NAME}`) are currently unsupported.

### Numeric escapes

Numeric escapes produce exactly one output code unit. The numeric value
must fit in the unsigned representation of the output character type.

| Syntax        | Digits                                                     |
| ------------- | ---------------------------------------------------------- |
| `\nnn`        | One to three octal digits.                                 |
| `\xN...`      | One or more consecutive hexadecimal digits.                |
| `\o{N...}`    | One or more octal digits terminated by `}`.                 |
| `\x{N...}`    | One or more hexadecimal digits terminated by `}`.           |

Hexadecimal digits may use either case. For an undelimited escape, the first
non-digit ends the escape, or the third digit ends an octal escape. The
delimited forms allow an adjacent digit to remain ordinary text. For example,
`\x{41}B` decodes to `AB`.

A numeric escape can produce an arbitrary code unit, including a value that
would be invalid as a Unicode scalar or part of an ill-formed UTF sequence.

### Unicode escapes

`\uNNNN` requires four hexadecimal digits, `\UNNNNNNNN` requires eight,
and `\u{N...}` accepts one or more hexadecimal digits followed by `}`.
An escape must denote a Unicode scalar in U+0000 through U+10FFFF, excluding
surrogates U+D800 through U+DFFF. The scalar is encoded according to
[`bs_encoding`](bs_encoding.md), which can produce several output code units.

## Example

```cpp
using namespace tjg;
constexpr auto kinds = DefaultBsPolicy<char>::kinds & ~bs_kind::backslash;
using policy = bs_policy<kinds, bs_encoding::latin1>;
auto text = bs_decode<char, policy>(R"(\n\\)"); // newline and two backslashes
```
