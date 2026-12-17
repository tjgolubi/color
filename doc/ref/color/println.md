# [`tjg::println`](https://github.com/tjgolubi/color/blob/dev/include/tjg/print.hpp)

Headers: `<tjg/print.hpp>` and [`<tjg/color.hpp>`](index.md).

## Synopsis

```cpp
template<typename... T>
void println(FILE* f, tjg::format_string<T...> fmt, T&&... args);
template<typename... T>
void println(FILE* f, const color::text_style& style, tjg::format_string<T...> fmt, T&&... args);
template<typename... T>
void println(tjg::format_string<T...> fmt, T&&... args);
template<typename... T>
void println(const color::text_style& style, tjg::format_string<T...> fmt, T&&... args);
template<typename... T>
void println(std::ostream& os, tjg::format_string<T...> fmt, T&&... args);
template<typename... T>
void println(std::ostream& os, const color::text_style& style, tjg::format_string<T...> fmt, T&&... args);
void println(FILE* f = stdout);
void println(std::ostream& os);
```

## Description

Writes the formatted message and a newline. The overloads with
`style` apply it through the newline and then restore the enclosing style.
The formatting overloads without `style` still honor styles on individual
arguments.
The format-string types and output encodings are the same as for
[`print()`](print.md).
See [Writer selection](print.md#writer-selection) for the shared policy.

### File output: `FILE* f`

Writes the formatted result to the supplied C file stream `f`.

### Standard output: no destination argument

Writes the formatted result to `stdout`.

### Stream output: `std::ostream& os`

Writes the formatted result to the supplied narrow C++ output stream `os`.
Use a qualified call such as `tjg::println(os, fmt, args...)` to avoid
ambiguity with `std::println`.

### Newline only

`println(f)` writes a single newline to `f`. `println()` writes it to
`stdout`.

## Parameters

| Parameter | Description                                            |
| ---       | ---                                                    |
| `f`       | Destination C file stream.                             |
| `os`      | Destination narrow C++ output stream.                  |
| `style`   | Style applied to the formatted message and newline.   |
| `fmt`     | Compile-time-checked format string.                    |
| `args`    | Arguments used to replace fields in the format string. |

## See also

For runtime formatting, see [`tjg::vprint`](vprint.md). See the [styled output guide](../../print.md) for stream examples.

[`std::println`](https://en.cppreference.com/w/cpp/io/println.html).
