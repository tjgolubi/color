# [`operator==` for `tjg::color::basic_styled_text`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L156)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
bool operator==(const basic_styled_text&, const basic_styled_text&);
```

## Description

Returns true when both values contain the same text with the same effective
style at every position. Grouping and the boundaries between runs with equal
styles do not affect the result.

Effective styles preserve whether they inherit from an enclosing style or
start from terminal defaults. Colors compare by their stored representation.
Values with no text compare equal. Comparing nested values may allocate
temporary traversal state.
