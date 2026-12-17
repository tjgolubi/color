# tjg::color::basic_styled_text::for_each_span

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
template<typename F>
void for_each_span(F&& function) const;
```

## Description

Calls `function` once per nonempty text span in text order. The callback
returns `void` and receives a read-only `std::basic_string_view<Char>` of
the complete span for each of the five character types. The view borrows
the text in that span.

The callable can also receive `const text_style&` as a second argument.
It gives the effective style of the span within the styled value, including
inherited colors and emphasis and any enclosing absolute style. The style
reference is valid for the duration of the call. If both signatures are
valid, the two-argument form is used.

The callback can accumulate results in captured state and must leave the
styled value untouched. An exception from the callback propagates to the
caller.

Use [`for_each()`](for-each.md) to visit individual text units and
[`transform_spans()`](transform-spans.md) to replace spans.

## Example

```cpp
using namespace tjg::color;
const auto label = bold("Ready") + underline("Set");
auto count = std::size_t{0};
label.for_each_span([&](std::string_view) { ++count; });
// count == 2
```

```cpp
auto bold_columns = std::size_t{0};
label.for_each_span([&](std::string_view span, const text_style& style) {
  if (style.is_bold()) bold_columns += tjg::display_width(span);
});
// bold_columns == 5
```
