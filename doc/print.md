# Styled Output

Include `<tjg/color.hpp>` to use these output overloads. See
[Text style rendering](index.md#TextStyleRendering) for the shared styling rules.

Styled values use the installed writer, initially SGR. When the default
SGR writer is active, `tjg::print()` and `tjg::println()` use plain text for
non-terminal destinations. An explicitly installed writer stays selected.

Use a `char` format string for Latin-1 output or any Unicode format-string
type for UTF-8 output to a narrow destination. `tjg::print()` and
`tjg::println()` support styled text, `styled()`, `wrapped()`, and [`table()`](ref/color/table.md)
and an optional enclosing `color::text_style` when the color header is
included.

[`format()`](format.md#format) also uses the installed writer. Escape sequences
already present in a string pass through as text.

## Select an output writer

Use [`sgr_writer_adapter`](ref/color/style-writers.md#sgr_writer_adapter)
to emit SGR explicitly,
[`html_writer_adapter`](ref/color/style-writers.md#html_writer_adapter)
to emit HTML in a pre-wrapped block, or
[`tagged_writer_adapter`](ref/color/style-writers.md#tagged_writer_adapter)
to emit tagged markup. Each borrows a `FILE*` or `std::ostream&` and restores
the previous writer on destruction. For HTML and tagged markup, put text
that needs escaping in a styled-text value.

Use [`scoped_style_writer`](ref/color/style-writers.md#scoped_style_writer)
to select a public `sgr_writer`, `html_writer`, or `tagged_writer`
independently of the destination. For example, use
[`tagged_writer`](ref/color/style-writers.md#tagged_writer) to generate
markup that [`tagged()`](ref/color/styled_text/tagged.md) can parse:

```cpp
#include <tjg/color.hpp>
#include <format>

namespace clr = tjg::color;
auto note = clr::tagged("<cyan>Ready _now_</>");
auto writer = clr::tagged_writer<char>{};
const auto selected = clr::scoped_style_writer{writer};
auto markup = std::format("{}", note);
// "<cyan>Ready <u>now</></>"
```

## Concurrent output

Writer selection and styled output use one process-wide recursive mutex.
The TJG print functions with styled arguments or an enclosing style, and
styled stream insertion, hold it through the
write and style restoration. A writer guard or adapter holds it until
destruction, so another thread using {color} styled output waits for that
scope to end.

When you call `std::format` or `std::print` directly, each styled formatter
takes the lock for its own call. For `std::print`, the standard library writes
the final message after the formatter returns. Use `tjg::print()` or
`tjg::println()` when you want the library's lock to cover that write too.

## print to a stream

Pass a `FILE*` and a format string to style individual arguments without
setting a style for the whole message.

```cpp
using namespace tjg::color;
tjg::print(sgr_writer_adapter(stderr), "Status: {}", bold("failed"));
```

::: tjg::print(FILE*, const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

## print to stdout

::: tjg::print(const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

## println to a stream

::: tjg::println(FILE*, const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

## println to stdout

::: tjg::println(const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

## Runtime print

The runtime `tjg::vprint()` overloads take an argument store created with
[`tjg::make_format_args<Char>()`](ref/util/runtime-format.md). The arguments
and referenced text must remain alive while the store is used.
The format string must use the same character type as the store. The default
`char` store produces Latin-1 output, and a Unicode store produces UTF-8.
The store retains the information needed to select the style writer.
Overloads without a destination write to stdout.

```cpp
int result = 42;
auto args = tjg::make_format_args<char8_t>(result);
tjg::vprint(stdout, tjg::color::fg(tjg::color::rgb::green), u8"Result: {}", args);
```

See [`tjg::vprint()`](ref/color/vprint.md) for the destination and style overloads.

## Styled ostream output

Include `<tjg/color.hpp>` to use the styled `std::ostream` overloads.

```cpp
#include <tjg/color.hpp>
#include <sstream>

namespace clr = tjg::color;
std::ostringstream os;
tjg::print(os, "Result: {}\n", clr::bold("42"));
tjg::println(os, "Status: {}", clr::bold("failed"));
// os.str() contains "Result: 42\nStatus: failed\n".
```

Use `tjg::print()` and `tjg::println()` for these calls. An unqualified call
can be ambiguous because the stream argument also brings the standard
library's overloads into consideration.

To style the whole message, pass a `text_style` after the stream. With SGR,
that style applies through the newline added by `println()`. The function
restores the enclosing style afterward.
The formatted-output functions use the stream's locale for localized format
specifications and preserve settings such as field width and numeric base.

If you write raw SGR directly, use `tjg::color::sgr_reset()` to explicitly
restore terminal defaults.

::: tjg::print(std::ostream&, const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

::: tjg::println(std::ostream&, const color::text_style&, format_string<Args...>, Args&&...)
    options:
      color_reference: true

Runtime printing to a stream uses the same `tjg::vprint(os, fmt, args)`
or `tjg::vprint(os, style, fmt, args)` interface.

For wide streams, use styled stream insertion with the selected wide writer.

## Styled stream insertion

With `<tjg/color.hpp>`, insert the result of `tjg::color::styled(value, style)`
directly into a stream. The operator returns the same stream by reference for
chaining and supports both `std::ostream` and `std::wostream` in C++23 and later.
The value must support insertion into that stream; a standard formatter is not
required.

```cpp
#include <tjg/color.hpp>
#include <iomanip>
#include <sstream>

using namespace tjg::color;
const auto style = text_style{emphasis::bold};
std::ostringstream os;
os << "Result: " << std::hex << std::setfill('0') << std::setw(4)
   << styled(42, style) << '\n';
// "Result: 002a\n"

std::wostringstream wide;
wide << styled(L"message", style) << L'\n';
```

The underlying value uses normal stream formatting, including numeric base,
precision, fill, alignment, and field width. SGR sequences do not consume the
field width; any padding produced by the value's insertion is inside the
styled span. Stream formatting settings follow the value's ordinary insertion
behavior. Strings are inserted literally, without interpreting braces as format
fields.

With the SGR writer selected, a nonempty style emits a transition before the
value and restores the enclosing style afterward. This also applies to an
empty string with a nonempty style. The plain writer inserts just the value.

If inserting the value throws after opening a style, the operator attempts
to write a reset, ignores any exception from that recovery write, and rethrows
the original exception. A failed stream may prevent the reset from being
written. On the normal path, stream failures follow the stream's exception
mask, including failures while writing the opening sequences or final reset.
The operator also supports builds with exceptions disabled.

Use `styled(value, style)` directly in an insertion or print call. If you save
the result, keep both the value and the style alive until the operation is
complete.

To insert a styled-text value directly, see [styled-text stream
insertion](styled.md#stream-insertion).
