# `tjg::bs_policy`

Header: [`<tjg/bs_codec.hpp>`](../index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<bs_kind Kinds, bs_encoding Encoding, bs_error Error = bs_error::stop>
struct bs_policy {
  static constexpr auto kinds = Kinds;
  static constexpr auto encoding = Encoding;
  static constexpr auto on_error = Error;
  static constexpr bool isnoexcept = /* see Description */;
};
```

## Description

Combines the compile-time configuration shared by the encoder and decoder.
The specialization satisfies
[`BsPolicy`](../BsPolicy.md).

The flag mask controls available escapes, the encoding controls output
conversion, and the error mode controls how the resumable codec functions
handle errors. The string-returning codec functions use preserve mode.
[`bs_encode_policy`](../bs_encode_policy/index.md) adds an escape predicate.

## Template parameters

| Parameter  | Description                                             |
| ---------- | ------------------------------------------------------- |
| `Kinds`    | [`bs_kind`](../bs_kind.md) bit mask of enabled escapes. |
| `Encoding` | [`bs_encoding`](../bs_encoding.md) output encoding.     |
| `Error`    | [`bs_error`](../bs_error.md) handling mode (default `stop`). |

## Data members

| Name         | Description                                              |
| ------------ | -------------------------------------------------------- |
| `kinds`      | Enabled escape kinds.                                    |
| `encoding`   | Selected output encoding.                                |
| `on_error`   | Selected error mode.                                     |
| `isnoexcept` | True unless strict mode is used with exceptions enabled. |

`isnoexcept` describes codec errors. An output iterator may still throw.

## Example

```cpp
using namespace tjg;
using utf8 = bs_policy<DefaultBsPolicy<char>::kinds | bs_kind::unicode,
                       bs_encoding::utf8>;
```

## See also

[`DefaultBsPolicy`](../DefaultBsPolicy.md) supplies default settings for
an output character type.
