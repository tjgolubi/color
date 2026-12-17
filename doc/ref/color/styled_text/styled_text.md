# [`tjg::color::styled_text`](https://github.com/tjgolubi/color/blob/dev/include/tjg/color/styled_text.hpp)

Header: [`<tjg/color/styled_text.hpp>`](index.md).

## Synopsis

```cpp
template<StyledChar Char = char>
using styled_text = basic_styled_text<Char>;
```

## Description

An alias template for [`basic_styled_text`](basic_styled_text/index.md)
with `char` as the default character type. Construction can deduce the
character type from a string, string view, literal, or styled-text value.

```cpp
using tjg::color::styled_text;

styled_text empty;          // styled_text<char>
styled_text narrow{"text"}; // styled_text<char>
styled_text utf8{u8"東京"}; // styled_text<char8_t>
styled_text utf16{u"東京"};  // styled_text<char16_t>
styled_text utf32{U"東京"};  // styled_text<char32_t>
styled_text wide{L"東京"};   // styled_text<wchar_t>
```

MSVC (including version 19.44) reports C2641 when deducing the alias type
in a declaration without an initializer, such as `styled_text empty;`.
Use `styled_text<> empty;` to work around this compiler limitation.
Deduction from text initializers is supported.

Use `styled_text<>` where an explicit Latin-1 type is required, such as a
function signature or template argument. Use `styled_text<char8_t>` for
an explicit UTF-8 type.
The convenience aliases `wstyled_text`, `u8styled_text`, `u16styled_text`,
and `u32styled_text` remain available.

Latin-1 styled text measures one column per code unit. The standard narrow
formatter passes its stored bytes through to the writer.
`tjg::format()` and the TJG print functions transcode the text according to
their format-string character type.
Use [`tagged`](tagged.md) to create styled text from inline markup.
