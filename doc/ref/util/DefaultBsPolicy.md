# `tjg::DefaultBsPolicy`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<TextCodeUnit OChar>
using DefaultBsPolicy = bs_policy</* default kinds and encoding for OChar */>;
```

## Description

An alias for [`bs_policy`](bs_policy/index.md) with defaults selected by
the output character type. It enables control, punctuation, backslash, and
numeric escapes for all five supported character types. It additionally
enables Unicode escapes for the three explicitly encoded UTF types.

| Output type | Output encoding               | Unicode escapes |
| ----------- | ----------------------------- | --------------- |
| `char`      | Latin-1                       | Disabled        |
| `wchar_t`   | UTF-16 or UTF-32, by width    | Disabled        |
| `char8_t`   | UTF-8                         | Enabled         |
| `char16_t`  | UTF-16                        | Enabled         |
| `char32_t`  | UTF-32                        | Enabled         |

The default error mode is `bs_error::stop`. The string-returning codec
functions select preserve mode automatically. The encoder adds its default
predicate through [`DefaultBsEncodePolicy`](DefaultBsEncodePolicy.md).

## Template parameters

| Parameter | Description                                                   |
| --------- | ------------------------------------------------------------- |
| `OChar`   | Output code-unit type, one of the five standard types above. |
