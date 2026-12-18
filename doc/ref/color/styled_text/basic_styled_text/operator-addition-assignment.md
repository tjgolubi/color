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
or styled text in any of the five character types. The converting constructors
accept strings, string views, NUL-terminated strings, and styled text. They
preserve styles and groups when converting styled text. A Latin-1 left
operand requires explicit transcoding of a Unicode right operand.

For other contiguous ranges, pass a string view to `+=`, `+`, or
`tjg::append()`. The view preserves embedded nulls.

```cpp
std::vector<char16_t> units{u'A', u'\0', u'東'};
tjg::color::u8styled_text text;
text += std::u16string_view{units};
```

[`tjg::append()`](../../../util/append.md) provides the same operation
with an explicit function name.
