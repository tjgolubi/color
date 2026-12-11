# tjg::color::basic_styled_text::for_each

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
template<typename F>
void for_each(F&& function) const;
```

## Description

Calls `function` once per text unit in order. The callback returns `void`.
Its argument is a `char` or `wchar_t` code unit, or a read-only
`std::basic_string_view<Char>` of one UTF grapheme. Each cluster must fit
within one styled text span. Any supplied view borrows the text in
that span.

Use captured state to accumulate a result. The callback must leave the
styled value untouched. An exception from the callback propagates to the
caller. For searching, lookahead, or custom traversal, take a contiguous
[`text_view()`](text_view.md). To replace text in place, use
[`transform()`](transform.md).

## Example

```cpp
using namespace tjg::color;
const auto label = u8styled_text{u8"e\u0301!", bold()};
auto count = std::size_t{0};
label.for_each([&](std::u8string_view) { ++count; });
// count == 2
```
