# [`tjg::color::wrapped`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/bits/styled_text-format.hpp#L340)

Header: [`<tjg/color.hpp>`](index.md).

## Synopsis

```cpp
// Returns an object of unspecified type.
auto wrapped(styled_text<> text) noexcept;
auto wrapped(wstyled_text text) noexcept;
auto wrapped(u8styled_text text) noexcept;
auto wrapped(u16styled_text text) noexcept;
auto wrapped(u32styled_text text) noexcept;
```

## Description

Formats or inserts `text` as styled lines using [`word_wrap()`](styled_text/word_wrap.md).
Newlines separate the lines, with no trailing newline. Empty or whitespace-only
input produces no output.
Plain strings, string views, and null-terminated strings can also be
passed directly. The wrapper preserves their source character type.
Formatting, printing, and stream insertion use the
[selected writer](print.md#writer-selection).

Use a narrow format string or stream for `styled_text<>` and `u8styled_text`.
Use a wide format string or stream for `wstyled_text`, `u16styled_text`, and
`u32styled_text`. In a format string, the field width sets the wrap width in
display columns and defaults to 80. Precision sets the hanging
indent and defaults
to zero. Both can be dynamic. The first line uses the full width, and each
subsequent nonblank line starts with that many ordinary spaces, including
after an explicit newline. With a positive indent, blank lines remain empty.

An explicit alignment applies fill and padding to each line's text field.
For example, `{:^40.2}` centers the first line across 40 columns and centers
continuation lines in the 38 columns after their two leading spaces.
`{:>40.2}` keeps the right edge at column 40. Width below four, indent that
leaves fewer than four columns, and debug presentation are format errors.

In a `std::ostream` or `std::wostream`, a positive pending width supplies the
wrap width and is reset to zero. A positive width below 4 throws
`std::format_error`. Without a
positive width, wrapping uses 80 columns. An explicit stream alignment applies
the stream fill to each wrapped line. Stream precision is ignored.

## Return value

An object that stores the text and applies wrapping on formatting or insertion.

## Example

```cpp
using namespace tjg::color;
auto notes = styled_text{"Build completed with warnings."};
tjg::println(stdout, "{:{}}", wrapped(notes), 18);
tjg::println(stdout, "{:18.2}", wrapped(notes));
std::cout << std::setw(18) << wrapped(notes) << '\n';
```
