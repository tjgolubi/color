# [`tjg::color::basic_styled_text::size`](https://github.com/tjgolubi/color/blob/d85616e0d1341050c8a8388817fcd0a11e9d6cdd/include/tjg/color/styled_text.hpp#L153)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
[[nodiscard]] auto size() const noexcept -> std::size_t;
```

## Description

Returns the total number of stored `Char` code units, including embedded nulls
and any stored escape sequences. The count matches
[`text_view().size()`](text_view.md). The function visits each text fragment
without allocating a contiguous buffer. Use
[`display_width()`](../../display_width.md) to measure output columns.
