# `tjg::bs_encode`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<typename OChar = void, typename Policy = void, typename Text>
[[nodiscard]] constexpr auto bs_encode(const Text& text);
```

`OChar` must be a supported code-unit type or `void`. `Policy` must satisfy
[`BsEncodePolicy`](BsEncodePolicy.md) or be `void`. A string view of a
supported character type must be deducible from `text`.

## Description

Returns an owning string with selected characters encoded as backslash
escapes. Omit `OChar` to use the input character type. Omit `Policy` to use
[`DefaultBsEncodePolicy`](DefaultBsEncodePolicy.md) for the output type.

The function uses the supplied policy's kinds, encoding and predicate with
`bs_error::preserve`. When no enabled escape can represent a selected
character, it writes the character directly if representable in the output
encoding, or `?` otherwise. See [`bs_encode_to()`](bs_encode_to.md) for
the selection order and malformed-input behavior.

Accepts strings, string views and null-terminated strings in all five
standard character types. Sized inputs preserve embedded nulls. Supports
constant evaluation with a constexpr-capable string implementation and
predicate.

## Return value

An owning `std::basic_string` of the selected output character type.

## Exceptions

String allocation and growth can throw.

## Example

```cpp
auto text = tjg::bs_encode("Ready\n\x01" "a"); // R"(Ready\n\x{1}a)"
```

## See also

[`bs_decode()`](bs_decode.md), [`bs_encode_to()`](bs_encode_to.md), and
[escape predicates](bs-escape-predicates.md).
