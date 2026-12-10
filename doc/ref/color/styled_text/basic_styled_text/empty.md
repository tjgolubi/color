# [`tjg::color::basic_styled_text::empty`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L126)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
[[nodiscard]] auto empty() const noexcept -> bool;
```

## Description

Returns true if the value contains no text. A style alone does not make it nonempty.
