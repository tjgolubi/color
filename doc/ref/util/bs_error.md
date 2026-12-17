# `tjg::bs_error`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
enum class bs_error { preserve, stop, strict };
```

## Description

Selects how [`bs_decode_to()`](bs_decode_to.md) and [`bs_encode_to()`](bs_encode_to.md)
handle errors. Both string-returning functions always use `preserve`.

| Policy     | Behavior                                                        |
| ---------- | --------------------------------------------------------------- |
| `preserve` | Keeps undecodable backslashes and continues. Replaces unrepresentable Latin-1 scalars with `?`. |
| `stop`     | Stops at the offending backslash or input code point and returns its code-unit position. |
| `strict`   | Throws when exceptions are enabled. Otherwise behaves as `stop`. |

Unknown, disabled, malformed and out-of-range escapes are undecodable.
In preserve mode, the backslash is copied and scanning continues at the
following input unit. A valid Unicode escape whose scalar is unrepresentable
in Latin-1 produces `?` and consumes the entire escape.

If the encoder cannot produce a selected escape, preserve mode writes the
original character if representable in the output encoding or `?` otherwise.

Malformed input requiring transcoding is replaced with U+FFFD in UTF output
or `?` in Latin-1 output under preserve mode. In stop and strict modes,
no portion of the offending code point is written.

An output iterator can itself throw in any mode. The codec propagates
such exceptions and retains output already written. See the
[`bs_decode_to()` exceptions](bs_decode_to.md#exceptions) for strict-mode
exception types.

## Example

```cpp
using namespace tjg;
using strict = bs_policy<DefaultBsPolicy<char>::kinds,
                         bs_encoding::latin1, bs_error::strict>;
```
