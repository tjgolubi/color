# tjg::color::basic_styled_text::transform

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
template<typename F>
auto transform(F&& function) -> basic_styled_text&;
```

## Description

Replaces text in place and returns `*this`. The function visits the original
text in order. It receives a `char` or `wchar_t` code unit, or a
`std::basic_string_view<Char>` of one grapheme for UTF text. Each cluster
must fit within one styled text span.

The callable can also receive a second argument, `const text_style&`,
giving the effective style of the source span within the styled value. It
includes inherited colors and emphasis and reflects any enclosing absolute
style. The reference is valid for the duration of the call. If both
signatures are valid, the two-argument form is used.

The callable returns a value convertible to the code-unit type or to
`std::basic_string_view<Char>`. The replacement keeps the source span's
style. An empty string result removes that unit. The callable must leave
the styled value untouched and keep any returned view valid until its text is
copied.

If the callback or allocation throws, the original styled value is preserved.
A transformation that changes text invalidates views from
[`text_view()`](text_view.md).

Use [`for_each()`](for-each.md) for a read-only pass. For an algorithm that
needs lookahead or access to the whole original string, take a
[`text_view()`](text_view.md) before editing.
Use [`transform_spans()`](transform-spans.md) to replace entire text spans.

## Example

```cpp
using namespace tjg::color;
auto label = styled_text{"Ready", bold()};
label.transform([](char c) { return tjg::to_upper(c); });
// The text is now "READY", still bold.
```

```cpp
auto message = bold("Ready") + underline("Set");
message.transform([](char c, const text_style& style) {
  return style.is_bold() ? tjg::to_upper(c) : c;
});
// The text is "READYSet", with the same styles.
```
