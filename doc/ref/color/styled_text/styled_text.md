# [`tjg::color::styled_text`](https://github.com/tjgolubi/color/blob/dev/include/tjg/color/styled_text.hpp)

Header: [`<tjg/color/styled_text.hpp>`](index.md).

## Synopsis

```cpp
using styled_text = basic_styled_text<char>;
```

## Description

An alias for the Latin-1 specialization of
[`basic_styled_text`](basic_styled_text/index.md).
The `wstyled_text`, `u8styled_text`, `u16styled_text`, and `u32styled_text`
aliases name the corresponding wide and Unicode specializations.

Use `basic_styled_text` with class template argument deduction to infer the
character type from a string, string view, literal, or styled-text value.

```cpp
using namespace tjg::color;

styled_text empty;
styled_text narrow{"text"};
basic_styled_text utf8{u8"東京"}; // u8styled_text
basic_styled_text utf16{u"東京"};  // u16styled_text
basic_styled_text utf32{U"東京"};  // u32styled_text
basic_styled_text wide{L"東京"};   // wstyled_text
```

Latin-1 styled text measures one column per code unit. The standard narrow
formatter passes its stored bytes through to the writer.
`tjg::format()` and the TJG print functions transcode the text according to
their format-string character type.
Use [`tagged`](tagged.md) to create styled text from inline markup.
