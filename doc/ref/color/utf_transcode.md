# [`tjg::color::utf_transcode`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/utf_transcode.hpp#L29)

Declared in `<tjg/color/utf_transcode.hpp>` and available through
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

Converts text between UTF encodings. `To` selects the result string's
code-unit type. The argument supplies the source code-unit type.

| Code-unit type | Encoding used by this function |
| --- | --- |
| `char`, `char8_t` | UTF-8 |
| `char16_t` | UTF-16 |
| `char32_t` | UTF-32 |
| `wchar_t` | UTF-16 with 16-bit units or UTF-32 with 32-bit units |

Use `char` input when the bytes carry UTF-8 and `wchar_t` input when the
wide units carry the encoding shown above. These conventions apply within
`utf_transcode()`. The corresponding styled-text types still count
`char` and `wchar_t` code units individually for display width.

Copies between identical code-unit types and between `char` and `char8_t`
preserve all code units. Other conversions replace each malformed input
code unit with U+FFFD. Strings and string views preserve embedded NULs.
The pointer overload takes a NUL-terminated string.

## Example

```cpp
using tjg::color::utf_transcode;

std::u8string utf8 = utf_transcode<char8_t>(L"\u754c");
std::wstring wide = utf_transcode<wchar_t>(u"\u754c");
```
