# tjg::color::utf_transcode

Header: [`<tjg/color/styled_text.hpp>`](index.md), also available through
[`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
template<StyledChar To, StyledChar From>
auto utf_transcode(const basic_styled_text<From>& text) -> basic_styled_text<To>;
```

## Description

Returns an owning `basic_styled_text<To>` with the same nesting and stored
styles, including absolute styles. Each text span is transcoded independently
using the encoding and malformed-input rules of
[`tjg::utf_transcode()`](../utf_transcode.md). All five standard character types
are supported. Embedded NULs are preserved. The source value is unchanged.
Converting between identical character types copies the styled value and
shares its immutable text storage. Keep each UTF grapheme cluster within
a single text span.

## Example

```cpp
auto text = tjg::color::bold("Hello");
auto utf8 = tjg::color::utf_transcode<char8_t>(text);
// u8styled_text containing bold u8"Hello".
```
