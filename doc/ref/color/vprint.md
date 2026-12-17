# `tjg::vprint`

Headers: `<tjg/print.hpp>` and [`<tjg/color.hpp>`](index.md).

## Description

Formats a runtime pattern using an argument store from
[`tjg::make_format_args<Char>()`](../util/runtime-format.md) and writes the
result to a `FILE*`, a narrow `std::ostream`, or stdout when the destination
is omitted. The store's character type determines the format-string
character type and output encoding. A `char` store writes Latin-1, replacing
unrepresentable Unicode characters with `?`. All four Unicode store types
write UTF-8.

```cpp
int result = 42;
auto args = tjg::make_format_args<char8_t>(result);

tjg::vprint(u8"Result: {}\n", args);
tjg::vprint(stderr, u8"Result: {}\n", args);
```

For styled output, include `<tjg/color.hpp>`. An enclosing
`color::text_style` can precede the format string with any destination.
The selected writer applies the style and restores the enclosing style
after the operation.

```cpp
const auto label = tjg::color::bold(u8"Status");
auto args = tjg::make_format_args<char16_t>(label);

tjg::vprint(stdout, tjg::color::underline(), u"{}\n", args);
```

The argument store and the original arguments and referenced text must remain
alive during the call. The runtime pattern is validated when it is formatted.
`vprint()` writes only the newline characters specified in the pattern.

See [Styled output](../../print.md) for writer selection and
[`tjg::print`](print.md) for compile-time-checked format strings.
