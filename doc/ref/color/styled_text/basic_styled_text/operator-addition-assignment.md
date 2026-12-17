# [`tjg::color::basic_styled_text::operator+=`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L139)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
auto operator+=(basic_styled_text rhs) -> basic_styled_text&;
```

## Description

Appends `rhs`, preserving the styles of the original pieces, and returns `*this`. Empty styled text acts as an identity. See also [`operator+`](operator-addition.md).

When the left operand uses a Unicode character type, `rhs` can be plain
or styled text in any of the five character types. It is transcoded to the
left operand's encoding, preserving its style tree if present. A Latin-1
left operand requires explicit transcoding of a Unicode right operand.

[`tjg::append()`](../../../util/append.md) provides the same operation
with an explicit function name.
