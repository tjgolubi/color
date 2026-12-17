# `tjg::bs_encode_to`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<TextCodeUnit OChar, BsEncodePolicy Policy = DefaultBsEncodePolicy<OChar>,
         std::output_iterator<OChar> OutIt, TextCodeUnit IChar>
constexpr auto bs_encode_to(OutIt out, std::basic_string_view<IChar> input,
                            std::size_t offset = 0)
  noexcept(/* see Exceptions */) -> std::pair<OutIt, std::size_t>;
```

## Description

Reads input from `offset`, converts the text to the selected output encoding,
and emits escapes for characters selected by the policy's predicate.
The predicate receives each valid Unicode scalar, including backslash.
Scalars unrepresentable in the output encoding also require an escape.
Input `char` units are Latin-1. Wide and explicit UTF input is decoded by
code point, using the rules of [`bs_encoding`](bs_encoding.md).

For each character requiring an escape, the encoder chooses in this order:

1. An enabled short control, punctuation, or backslash escape.
2. A delimited hexadecimal numeric escape for one representable output unit.
3. A delimited Unicode escape if the `unicode` kind is enabled.
4. Delimited hexadecimal numeric escapes for the output units, if the
   `numeric` kind is enabled and the character is representable.

The encoder emits hexadecimal digits in lowercase, using `\x{...}` for
numeric escapes and `\u{...}` for Unicode escapes. With numeric escapes
enabled, a malformed code unit is emitted as a numeric escape when the input
and output types match and their encoding is native to that type.

When an escape is unavailable, preserve mode writes the original character
if representable or `?` otherwise. For malformed input, preserve mode
retains matching native code units or substitutes U+FFFD when transcoding to
UTF (`?` for Latin-1). Stop mode and strict mode without exceptions leave
the offending input unconsumed.

## Parameters

| Parameter | Description                                              |
| --------- | -------------------------------------------------------- |
| `out`     | Output iterator accepting `OChar` values.                |
| `input`   | Borrowed input text, including embedded nulls.           |
| `offset`  | Starting code-unit position in `input` (default zero). |

## Return value

The advanced output iterator and the original input code-unit position of
an error, or `std::basic_string_view<IChar>::npos` on completion. Previously
written output remains in the destination.

## Preconditions

`offset` must be at most `input.size()`. The output must preserve unread
input. The selected output encoding's units must fit in `OChar`.

## Exceptions

With exceptions enabled, strict mode throws `std::invalid_argument` for
unavailable escapes or malformed input and `std::out_of_range` for
unrepresentable Latin-1 characters. Exceptions from the iterator propagate.
The function is `noexcept` when its error policy, writing through the
iterator and moving the iterator into the result are non-throwing.

## Notes

The function supports constant evaluation with a suitable iterator and
predicate. Round-trip decoding requires compatible output encodings and
escape kinds and an encoder predicate which protects literal backslashes.
In particular, `char` input is always interpreted as Latin-1. UTF-8 bytes
stored in `char` output should be supplied as UTF-8 input for a decoder
which is intended to interpret those bytes as Unicode.

## See also

[`bs_encode()`](bs_encode.md), [`bs_decode_to()`](bs_decode_to.md), and
[`bs_encode_policy`](bs_encode_policy/index.md).
