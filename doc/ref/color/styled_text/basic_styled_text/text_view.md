# tjg::color::basic_styled_text::text_view

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
[[nodiscard]] auto text_view() const -> view_type;
```

## Description

Returns a `std::basic_string_view<Char>` of the stored text in order. The view
preserves embedded nulls and escape sequences already present in the text.
For grouped text, the first call builds a contiguous buffer and may allocate.
Subsequent calls reuse the buffer.

The view is valid until the styled value is destroyed, moved from, assigned
to, or its text changes. Style changes preserve the view. Use
[`plain_text()`](plain_text.md) for an independent string.
