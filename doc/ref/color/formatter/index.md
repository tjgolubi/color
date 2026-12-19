# [`std::formatter` specializations](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color.hpp)

Header: [`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
// Representative specialization for matching character types.
template<tjg::CharType Char>
struct std::formatter<tjg::color::rgb, Char>;
// See the supported-type table below for the other specializations.
```

## Description

| Formatted type                                                                                                                                                                                                                   | Default representation                                                                                     | Debug representation (`?`)                 |
| ---                                                                                                                                                                                                                              | ---                                                                                                        | ---                                        |
| [`rgb`](../colors/rgb/index.md), [`term_color`](../colors/term_color.md), [`gray`](../colors/gray/index.md), [`cube`](../colors/cube/index.md), [`color_t`](../colors/color_t.md), [`no_color_t`](../colors/no_color_t/index.md) | Readable color notation                                                                                    | Same notation                              |
| [`emphasis`](../text_style/emphasis.md)                                                                                                                                                                                          | Attribute names in braces                                                                                  | Compact attribute codes                    |
| [`text_style`](../text_style/text_style/index.md) | Standalone style through the [selected writer](../style-writers.md) | Readable style notation |
| [`basic_styled_text<Char>`](../styled_text/basic_styled_text/index.md)                                                                                                                                                           | Rendered styled text                                                                                       | Structural representation with quoted text |
| [`styled`](../styled.md) result                                                                                                                                                                                                  | Styled wrapped value                                                                                       | Determined by the wrapped formatter        |

The styled-text specializations use the following format contexts. The same
mapping applies to [`wrapped()`](../wrapped.md) and [`table()`](../table.md).

| Source type | Format string | Output code units |
| --- | --- | --- |
| `styled_text` | `char` | Source Latin-1 bytes |
| `u8styled_text` | `char` | UTF-8 bytes |
| `wstyled_text` | `wchar_t` | Source wide code units |
| `u16styled_text`, `u32styled_text` | `wchar_t` | UTF-16 for 16-bit `wchar_t` or UTF-32 for 32-bit `wchar_t` |

Narrow formatted output is a sequence of the bytes emitted by the writer.
Use `u8styled_text` for UTF-8 text input and `styled_text` for Latin-1.

The encoding-aware `tjg::format()` and `tjg::color::format()` APIs accept
any of the five format-string character types with any styled-text source
type. The result uses the format string's character type. The corresponding
print functions write Latin-1 for `char` format strings and UTF-8 for Unicode
format strings to narrow destinations, using the selected style writer.
The same rules apply to `styled()`, `wrapped()`, and `table()` arguments.

For detailed format specifications and examples, see
[Standard formatting](../../../index.md#standard-formatting),
[Readable style output](../../../text-style.md#readable-style-output), and
[Formatting and plain text](../../../styled.md#formatting-and-plain-text).

## Member functions

| Name                  | Description                                                                                        |
| ---                   | ---                                                                                                |
| [`parse`](parse.md)   | Parses the format specification and returns the iterator marking where parsing stopped.            |
| [`format`](format.md) | Writes the selected representation to the format context and returns the advanced output iterator. |
