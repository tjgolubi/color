# tjg::color::basic_styled_text::transform_spans

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
template<typename F>
auto transform_spans(F&& function) -> basic_styled_text&;
```

## Description

Replaces text in place and returns `*this`. Calls `function` once for each
nonempty text span in text order. The argument is a
`std::basic_string_view<Char>` of that span, including for narrow and wide
text.

The callable can also receive a second argument, `const text_style&`,
giving the effective style of the span within the styled value. This includes
inherited colors and emphasis and reflects any enclosing absolute style.
The reference is valid for the duration of the call. If both signatures
are valid, the two-argument form is used.

The callable returns a value convertible to the code-unit type or to
`std::basic_string_view<Char>`. The replacement retains the span's style and
enclosing styles. An empty string result removes the span. Identical
replacement text retains its original shared storage.

The callable must leave the styled value untouched and keep any returned
view valid until its text is copied. If the callback or allocation throws,
the original styled value is preserved. A transformation that changes text
invalidates views from [`text_view()`](text_view.md).

Use [`transform()`](transform.md) to replace individual text units and
[`for_each_span()`](for-each-span.md) for a read-only pass over spans.

## Example

```cpp
using namespace tjg::color;
auto label = bold("Ready") + underline("Set");
label.transform_spans([](std::string_view span) {
  return "[" + std::string{span} + "]";
});
// "[Ready][Set]", with "[Ready]" bold and "[Set]" underlined.
```

```cpp
label.transform_spans([](std::string_view span, const text_style& style) {
  return style.is_bold() ? tjg::to_upper(span) : std::string{span};
});
// "[READY][Set]", with the same styles.
```
