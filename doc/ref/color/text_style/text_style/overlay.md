# [`tjg::color::text_style::overlay`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/text_style.hpp#L116)

Type: [`tjg::color::text_style`](index.md).

Header: [`<tjg/color/text_style.hpp>`](../index.md).

## Synopsis

```cpp
constexpr auto overlay(const text_style& other) noexcept -> text_style&;
```

## Description

Applies the enclosing style `other` to a relative receiver. Specified colors replace matching channels, emphasis attributes combine, and the receiver takes the absolute flag from `other`. An absolute receiver stays unchanged. Returns `*this`. See also the [free function](../overlay.md).
