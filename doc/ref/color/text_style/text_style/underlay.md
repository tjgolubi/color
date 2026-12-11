# [`tjg::color::text_style::underlay`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/text_style.hpp#L131)

Type: [`tjg::color::text_style`](index.md).

Header: [`<tjg/color/text_style.hpp>`](../index.md).

## Synopsis

```cpp
constexpr auto underlay(const text_style& other) noexcept -> text_style&;
```

## Description

Applies the enclosing style `other` as defaults for a relative receiver. The defaults fill unspecified channels, contribute their emphasis attributes, and supply the receiver’s absolute flag. An absolute receiver stays unchanged. Returns `*this`. See also the [free function](../underlay.md).
