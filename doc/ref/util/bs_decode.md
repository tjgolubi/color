# `tjg::bs_decode`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<typename OChar = void, typename Policy = void, typename Text>
[[nodiscard]] constexpr auto bs_decode(const Text& text);
```

`OChar` must be `void` or a supported code-unit type. `Policy` must be
`void` or satisfy [`BsPolicy`](BsPolicy.md). A `std::basic_string_view`
of a supported character type must be deducible from `text`.

## Description

Decodes backslash escapes and returns an owning string. The supported input
and output code-unit types are `char`, `wchar_t`, `char8_t`, `char16_t`, and
`char32_t`. Omit `OChar` to use the input character type. Omit `Policy` to
use the escape kinds and encoding from [`DefaultBsPolicy`](DefaultBsPolicy.md)
for the output type.

The function always uses [`bs_error::preserve`](bs_error.md), including
when an explicitly supplied policy specifies `stop` or `strict`. An unknown,
disabled, malformed, or out-of-range escape retains its backslash and decoding
continues at the following input unit. When converting
Unicode text to Latin-1, scalars above U+00FF become `?`, including scalars
obtained from valid Unicode escapes. The function uses the same
[escape grammar](bs_kind.md) and [encoding rules](bs_encoding.md) as
[`bs_decode_to()`](bs_decode_to.md).

Accepts strings, string views and null-terminated character pointers. A
sized string or view preserves embedded nulls. The result owns its contents
and remains valid after the source changes or is destroyed.

## Template parameters

| Parameter | Description                                                   |
| --------- | ------------------------------------------------------------- |
| `OChar`   | Output code-unit type, or `void` to use the input type.         |
| `Policy`  | Compile-time policy, or `void` for the default policy.         |
| `Text`    | Deduced input text type.                                       |

## Return value

An owning `std::basic_string` of the selected output character type.

## Exceptions

String construction and growth can throw. Escape syntax and representability
errors are handled by the preserve policy.

## Notes

The function supports constant evaluation with a C++23 standard library
providing constexpr strings. Dynamically allocated result storage must be
released within the constant evaluation.

## Example

```cpp
#include <tjg/bs_codec.hpp>

auto text = tjg::bs_decode(R"(one\n\_two)"); // "one\n\\_two"
auto wide = tjg::bs_decode<char16_t>(u8"\u00e9\\n"); // u"\u00e9\n"

static_assert(tjg::bs_decode(u8R"(\u{1f600})") == u8"\U0001f600");
```

See the [user guide](../../styled.md#decoding-backslash-escapes-with-a-policy).
