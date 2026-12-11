# [`tjg::color::overlay`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/text_style.hpp#L418)

Header: [`<tjg/color/text_style.hpp>`](index.md).

## Synopsis

```cpp
constexpr auto overlay(text_style base, text_style overrides) noexcept
  -> text_style;
```

## Description

Applies enclosing `overrides` to a copy of a relative `base`. Specified colors replace matching channels, emphasis attributes combine, and the result takes the absolute flag from `overrides`. An absolute `base` is returned unchanged. See also the [styled-text overload](../styled_text/overlay.md).

## See also

[`text_style::overlay`](text_style/overlay.md).
