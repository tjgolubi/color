# [`tjg::color::reverse`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L267)

Header: [`<tjg/color/styled_text.hpp>`](index.md).

## Synopsis

```cpp
template<typename T>
auto reverse(T&& text) -> basic_styled_text</* character type of T */>;
```

## Description

Enables reversed foreground and background on a relative outermost group in the returned [styled text](basic_styled_text/index.md). An absolute outermost group stays unchanged. Child styles are preserved. See the [text input rules](basic_styled_text/index.md#text-inputs) and the [style overloads](../text_style/reverse.md).
