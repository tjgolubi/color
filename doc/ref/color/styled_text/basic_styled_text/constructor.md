# [`tjg::color::basic_styled_text::basic_styled_text`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L54)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
basic_styled_text();

basic_styled_text(string_type text, const text_style& style = {});

basic_styled_text(const Char* text, const text_style& style = {});

basic_styled_text(view_type sv, const text_style& style = {});

basic_styled_text(const basic_styled_text& other);

basic_styled_text(basic_styled_text&& other) noexcept;
```

## Description

Constructs styled text.

### Default construction: `basic_styled_text()`

Produces empty styled text.

### String input: `basic_styled_text(string_type text, const text_style& style)`

Owns the supplied string, preserving embedded nulls. The optional `style` applies to this text.

### Null-terminated input: `basic_styled_text(const Char* text, const text_style& style)`

Copies the characters from a non-null pointer to a null-terminated string,
excluding the terminator. The optional `style` applies to this text. Use the
string or view overload to preserve embedded nulls.

### String view input: `basic_styled_text(view_type sv, const text_style& style)`

Copies the characters in `sv`, including embedded nulls, and applies the
optional `style`. `view_type` is `std::basic_string_view<Char>`. The result
owns the copy, so the source storage only needs to remain valid during
construction.

### Copy construction: `basic_styled_text(const basic_styled_text& other)`

Preserves the source text, grouping, and styles.

### Move construction: `basic_styled_text(basic_styled_text&& other)`

Transfers the value and leaves the source empty.
