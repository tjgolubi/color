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

Class template argument deduction infers the character type from a string,
string view, null-terminated string, or another styled-text value. Use an
explicit specialization or a concrete alias such as `u8styled_text` to
select a destination encoding for mixed-character construction.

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

### Mixed-character construction

A Unicode specialization (`wchar_t`, `char8_t`, `char16_t`, or `char32_t`)
can be constructed from a string, string view, null-terminated string, or
styled-text value of any of the five character types. The text is
transcoded to the destination encoding. Plain text accepts the optional
style, and styled-text input preserves its complete stored style tree.
The converting constructors also support copy initialization.

```cpp
using namespace tjg::color;
u8styled_text a{u"東京", bold()};
u16styled_text b = a;
wstyled_text c = "Caf\xe9";
```

A Latin-1 styled-text destination requires explicit transcoding of
Unicode input.

### Move construction: `basic_styled_text(basic_styled_text&& other)`

Transfers the value and leaves the source empty.
