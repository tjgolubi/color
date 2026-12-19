# [`operator+` for `tjg::color::basic_styled_text`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L167)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
auto operator+(basic_styled_text lhs, basic_styled_text rhs)
  -> basic_styled_text;
```

## Description

Returns the concatenated value, preserving the styles of both operands. An empty operand acts as an identity. See also [`operator+=`](operator-addition-assignment.md).

For a Unicode left operand, the right operand may be plain or styled text
of any of the five character types. The result retains the left operand's
character type. A plain Unicode left operand and a styled right operand
also produce a styled value in the left operand's encoding.

A Latin-1 left operand requires explicit transcoding of a Unicode right
operand before concatenation.
