# TJG utilities

[API reference](../index.md) · [`<tjg/color.hpp>`](../color/index.md)

Use the headers listed below for the shared utilities.

## `<tjg/bs_codec.hpp>`

| Name                                         | Description                                      |
| -------------------------------------------- | ------------------------------------------------ |
| [`tjg::bs_decode`](bs_decode.md)              | Returns an owning decoded string.                |
| [`tjg::bs_decode_to`](bs_decode_to.md)        | Decodes through a resumable output iterator.     |
| [`tjg::bs_encode`](bs_encode.md)              | Returns an owning encoded string.                |
| [`tjg::bs_encode_to`](bs_encode_to.md)        | Encodes through a resumable output iterator.     |
| [`tjg::bs_kind`](bs_kind.md)                  | Selects supported escape kinds.                  |
| [`tjg::bs_encoding`](bs_encoding.md)          | Selects the output encoding.                     |
| [`tjg::bs_error`](bs_error.md)                | Selects error handling.                          |
| [`tjg::bs_policy`](bs_policy/index.md)        | Combines compile-time policy settings.           |
| [`tjg::DefaultBsPolicy`](DefaultBsPolicy.md)  | Supplies the default settings for an output type. |
| [`tjg::BsPolicy`](BsPolicy.md)                | Constrains the decoder's policy type.             |
| [`tjg::bs_encode_policy`](bs_encode_policy/index.md) | Adds an escape predicate to a common policy. |
| [`tjg::DefaultBsEncodePolicy`](DefaultBsEncodePolicy.md) | Supplies the default encoder policy. |
| [`tjg::BsEncodePolicy`](BsEncodePolicy.md)    | Constrains the encoder's policy type.             |
| [Escape predicates](bs-escape-predicates.md) | Select which characters to escape.              |

## `<tjg/display_width.hpp>`

- [`tjg::display_width` and display-symbol iteration](../color/display_width.md)

## `<tjg/format.hpp>`

- [`tjg::make_format_args` and `tjg::vformat`](runtime-format.md)

## `<tjg/utf_transcode.hpp>`

- [`tjg::utf_transcode`](../color/utf_transcode.md)
- [`tjg::append`](append.md)

## `<tjg/word_wrap.hpp>`

- [`tjg::measure_wrap`](../color/styled_text/measure_wrap.md)
- [`tjg::word_wrap`](../color/styled_text/word_wrap.md)

## Hash helpers

`<tjg/hash-support.hpp>` provides internal utilities used by the library's
hash implementations. Hash values are suitable for in-process lookup and
should not be serialized.

| Name                                   | Description                               |
| -------------------------------------- | ----------------------------------------- |
| [`tjg::hash_t`](hash_t.md)              | Result and seed type.                     |
| [`tjg::hash_value`](hash_value.md)      | Hashes one value using `std::hash`.       |
| [`tjg::hash_combine`](hash_combine.md)  | Mixes a value's hash into an existing seed. |
| [`tjg::hash_values`](hash_values.md)    | Hashes an ordered sequence from seed zero. |

## `<tjg/inline_buffer.hpp>`

- [`tjg::basic_inline_buffer`](basic_inline_buffer/index.md)
- [`tjg::inline_buffer`](inline_buffer.md)

## `<tjg/strutil.hpp>`

- [Plain-text string utilities](strutil.md)

## `<tjg/strip_ansi.hpp>`

- [`tjg::strip_ansi`](strip_ansi.md)

## `<tjg/utility.hpp>`

- [`tjg::CharType`](CharType.md)
- [`tjg::narrow_cast`](narrow_cast.md)
- [`tjg::enum_cast`](enum_cast.md)
