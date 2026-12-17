# `tjg::bs_encoding`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
enum class bs_encoding { native, latin1, utf8, utf16, utf32 };
```

## Description

Selects the encoding used for ordinary text and decoded Unicode scalars.
The encoding is independent of the output iterator's character type and
the enabled [`bs_kind`](bs_kind.md) flags.

| Encoding | Output representation                                       |
| -------- | ----------------------------------------------------------- |
| `native` | Uses the default encoding of the output type.               |
| `latin1` | One unit for each scalar U+0000 through U+00FF.              |
| `utf8`   | One to four UTF-8 units.                                     |
| `utf16`  | One or two UTF-16 units.                                     |
| `utf32`  | One UTF-32 unit.                                             |

The encoding's units must fit in the output type. Latin-1 and UTF-8 require
at least eight bits, UTF-16 at least 16, and UTF-32 at least 32.

### Input and default output encodings

| Code-unit type | Encoding                          |
| -------------- | --------------------------------- |
| `char`         | Latin-1 (ISO-8859-1)               |
| `wchar_t`      | UTF-16 if 16 bits, UTF-32 if 32   |
| `char8_t`      | UTF-8                             |
| `char16_t`     | UTF-16                            |
| `char32_t`     | UTF-32                            |

Every `char` byte is interpreted as its unsigned Latin-1 code point. The
other types are decoded one Unicode code point at a time. This applies to
ordinary input text regardless of whether Unicode escapes are enabled.

When decoding with matching input and output types and the type's default
encoding, ordinary code units are copied unchanged, including malformed UTF
units. The encoder can also represent malformed units as numeric escapes
under these conditions. When transcoding, malformed units are handled by the
[`bs_error`](bs_error.md) policy. Preserve mode emits U+FFFD when the output
encoding is UTF and `?` when the output encoding is Latin-1.

Valid Unicode scalars above U+00FF are unrepresentable in Latin-1. The
encoder can emit Unicode escapes for those scalars when enabled. Otherwise,
the error policy handles them.

These encoding conventions apply to the backslash codec. The standalone
[`utf_transcode()`](../color/utf_transcode.md) utility interprets `char` input
as UTF-8.

## Example

Use `bs_encoding::utf8` to request UTF-8 bytes in a `std::string`.

```cpp
using namespace tjg;
using policy = bs_policy<DefaultBsPolicy<char>::kinds, bs_encoding::utf8>;
auto text = bs_decode<char, policy>(u8"\u00e9"); // "\xc3\xa9"
```
