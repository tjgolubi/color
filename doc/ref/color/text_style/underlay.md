# [`tjg::color::underlay`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/text_style.hpp#L428)

Header: [`<tjg/color/text_style.hpp>`](index.md).

## Synopsis

```cpp
constexpr auto underlay(text_style base, text_style defaults) noexcept
  -> text_style;
```

## Description

Applies enclosing `defaults` to a copy of a relative `base`. The defaults fill unspecified color channels, contribute their emphasis attributes, and supply the result’s absolute flag. An absolute `base` is returned unchanged. See also the [styled-text overload](../styled_text/underlay.md).

## See also

[`text_style::underlay`](text_style/underlay.md).
