# `tjg::bs_decode_to`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<TextCodeUnit OChar, BsPolicy Policy = DefaultBsPolicy<OChar>,
         std::output_iterator<OChar> OutIt, TextCodeUnit IChar>
constexpr auto bs_decode_to(OutIt out, std::basic_string_view<IChar> input,
                            std::size_t offset = 0)
  noexcept(/* see Exceptions */) -> std::pair<OutIt, std::size_t>;
```

## Description

Decodes backslash escapes in a borrowed string view, starting at `offset`,
and writes to an output iterator. Specify the output code-unit type and
optionally the [`BsPolicy`](BsPolicy.md) as template arguments. The input
code-unit type is deduced from the view. Both types may be `char`, `wchar_t`,
`char8_t`, `char16_t` or `char32_t` and may differ.

The [`bs_kind`](bs_kind.md) mask determines which escapes are decoded. Each
escape is processed once. Output produced by decoding an escape is never
interpreted as another escape. Ordinary input text and Unicode escapes are
converted using the rules in [`bs_encoding`](bs_encoding.md).

The error behavior depends on [`bs_error`](bs_error.md). The default policy
is `stop`. It returns at the first undecodable backslash, unrepresentable
code point or malformed code unit requiring transcoding. It leaves that
input position unconsumed and writes no portion of the offending escape
or code point. Previously written output remains in the destination.

## Parameters

| Parameter | Description                                                   |
| --------- | ------------------------------------------------------------- |
| `out`     | Output iterator accepting `OChar` values.                    |
| `input`   | Borrowed input text, including any embedded nulls.            |
| `offset`  | Starting code-unit position in `input`. Defaults to zero.    |

## Return value

A pair containing the advanced output iterator and an input position.
The position is `std::basic_string_view<IChar>::npos` after processing all
remaining input. On a stop it is a zero-based code-unit offset relative to
the original input view, including the supplied starting offset.

## Preconditions

`offset` must be at most `input.size()`. The output must preserve unread input.
In particular, appending to the string supplying the input view can
invalidate that view. The selected output encoding's units must fit in
`OChar`.

## Exceptions

Strict mode throws `std::invalid_argument` for unknown, disabled, or
malformed escapes, including Unicode surrogate values, and for malformed
input requiring transcoding. It throws `std::out_of_range` for numeric
overflow, Unicode values above U+10FFFF, and scalars unrepresentable in
Latin-1. When exceptions are disabled, strict mode returns the offending
position as in stop mode.

Exceptions from the iterator propagate. The function is `noexcept` if
strict mode cannot throw and both the operation `*out++ = value` and
moving the iterator into the returned pair are non-throwing.

## Notes

Decoding supports constant evaluation, including Unicode transcoding, when
the chosen output iterator supports it. The decoder is header-only and
requires no intermediate allocation. Any allocation performed by the
output iterator follows its normal behavior.

Use code-point boundaries when choosing a resume position in UTF input.
Starting within an encoded sequence can cause malformed input handling.

## Example

```cpp
#include <tjg/bs_codec.hpp>

using namespace std::string_view_literals;
auto input = R"(one\n\_two)"sv;
auto result = std::string{};
auto [out, pos] = tjg::bs_decode_to<char>(std::back_inserter(result), input);
// result == "one\n", pos == 5 (the backslash before '_').

if (pos != input.npos && input.substr(pos, 2) == R"(\_)") {
  *out++ = '_';
  pos = tjg::bs_decode_to<char>(out, input, pos + 2).second;
}
// result == "one\n_two", pos == input.npos.
```

## See also

[`bs_decode()`](bs_decode.md) returns an owning string using preserve mode.
[`bs_policy`](bs_policy/index.md) combines the compile-time settings.
