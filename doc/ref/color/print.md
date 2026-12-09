# [`tjg::color::print`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color.hpp)

Header: [`<tjg/color.hpp>`](index.md).

## Synopsis

```cpp
template<typename... T>
void print(FILE* f, std::format_string<T...> fmt, T&&... args);
template<typename... T>
void print(FILE* f, const text_style& style, std::format_string<T...> fmt, T&&... args);
template<typename... T>
void print(std::format_string<T...> fmt, T&&... args);
template<typename... T>
void print(const text_style& style, std::format_string<T...> fmt, T&&... args);
template<typename... T>
void print(std::ostream& os, std::format_string<T...> fmt, T&&... args);
template<typename... T>
void print(std::ostream& os, const text_style& style, std::format_string<T...> fmt, T&&... args);
```

## Description

Formats arguments and writes to the supplied `FILE*` or narrow
`std::ostream`. With no destination, writes to `stdout`. The format string
supplies any desired trailing newline. The overloads with
`style` apply it to the message and restore the enclosing style afterward.
The overloads without `style` still honor styles on individual arguments.

### File output: `FILE* f`

Writes the formatted result to the supplied C file stream `f`.

### Standard output: no destination argument

Writes the formatted result to `stdout`.

### Stream output: `std::ostream& os`

Writes the formatted result to the supplied narrow C++ output stream `os`.
Use a qualified call such as `clr::print(os, fmt, args...)` with
`namespace clr = tjg::color;` to avoid ambiguity with `std::print`.

### Writer selection

Printing, formatting, and styled insertion use the
[installed writer](style-writers.md). The initial writer emits SGR. Escape
sequences already present in a string are written as supplied.

When printing with the default SGR writer, {color} temporarily selects plain
text for non-terminal destinations. For C++ streams, it checks the underlying
C stream for `std::cout`, `std::cerr`, and `std::clog` and treats other
C++ streams as non-terminal. Formatting and stream insertion use the
installed writer directly.

See [Concurrent output](../../print.md#concurrent-output) for the lock scope.

## Parameters

| Parameter | Description                                            |
| ---       | ---                                                    |
| `f`       | Destination C file stream.                             |
| `os`      | Destination narrow C++ output stream.                  |
| `style`   | Style applied to the formatted result.                 |
| `fmt`     | Compile-time-checked format string.                    |
| `args`    | Arguments used to replace fields in the format string. |

## See also

For runtime formatting, see [`vprint_unicode`](vprint_unicode.md) and [`vprint_nonunicode`](vprint_nonunicode.md). See the [styled output guide](../../print.md) for stream examples.

[`std::print`](https://en.cppreference.com/w/cpp/io/print.html).
