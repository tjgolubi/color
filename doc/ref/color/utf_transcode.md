# [`tjg::utf_transcode`](https://github.com/tjgolubi/color/blob/d85616e0d1341050c8a8388817fcd0a11e9d6cdd/include/tjg/utf_transcode.hpp#L31)

Declared in `<tjg/utf_transcode.hpp>` and available through
[`<tjg/color.hpp>`](index.md).

## Synopsis

```cpp
template<TextCodeUnit To, TextCodeUnit From>
constexpr auto utf_transcode(std::basic_string_view<From> text)
  -> std::basic_string<To>;

template<TextCodeUnit To, TextCodeUnit From, typename Traits, typename Allocator>
constexpr auto utf_transcode(const std::basic_string<From, Traits, Allocator>& text)
  -> std::basic_string<To>;

template<TextCodeUnit To, TextCodeUnit From>
constexpr auto utf_transcode(const From* text) -> std::basic_string<To>;
```

## Description

Converts text between Latin-1 and UTF encodings. `To` selects the result string's
code-unit type. The argument supplies the source code-unit type.

| Code-unit type | Encoding used by this function |
| --- | --- |
| `char` | Latin-1 (ISO 8859-1) |
| `char8_t` | UTF-8 |
| `char16_t` | UTF-16 |
| `char32_t` | UTF-32 |
| `wchar_t` | UTF-16 with 16-bit units or UTF-32 with 32-bit units |

Each `char` code unit is interpreted as an unsigned byte representing a
code point in U+0000 through U+00FF. These encoding conventions apply
within `utf_transcode()`. The corresponding styled-text types count `char`
and `wchar_t` code units individually for display width.

Copies between identical code-unit types preserve all code units.
Conversions to a UTF encoding replace each malformed UTF input code unit
with U+FFFD. Latin-1 output replaces each malformed UTF input code unit and
each scalar above U+00FF with `?`. Strings and string views preserve
embedded NULs. The pointer overload takes a NUL-terminated string.

For styled text, use [`tjg::color::utf_transcode()`](styled_text/utf_transcode.md).

## Example

```cpp
using tjg::utf_transcode;

std::u8string utf8 = utf_transcode<char8_t>(L"\u754c");
std::wstring wide = utf_transcode<wchar_t>(u"\u754c");
std::u8string cafe = utf_transcode<char8_t>("Caf\xe9"); // u8"Caf\u00e9"
std::string latin1 = utf_transcode<char>(u8"Caf\u00e9");  // "Caf\xe9"
std::string fallback = utf_transcode<char>(u"\u754c");   // "?"
```

## Styled text

Include `<tjg/color/styled_text.hpp>` for the styled overload.

```cpp
template<StyledChar To, StyledChar From>
auto tjg::color::utf_transcode(const tjg::color::basic_styled_text<From>& text)
  -> tjg::color::basic_styled_text<To>;
```

Each text span is converted independently using the same encoding rules,
preserving styles, nesting, absolute boundaries, and embedded nulls.
The source remains unchanged. Identical character types produce an ordinary
styled-text copy, sharing the immutable strings.

See [`tjg::append()`](../util/append.md) for appending text in the
destination's encoding.
