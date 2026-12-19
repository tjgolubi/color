# Styled Formatting

Include `<tjg/color.hpp>` for the styled formatting overloads.
Formatting produces text using the [active writer](print.md#select-an-output-writer).
See [Text style rendering](index.md#TextStyleRendering) for the shared rules.

## `format`

The `tjg::color::format(style, fmt, args...)` overloads accept all five
format-string character types and return a string in that encoding.
They apply the enclosing style, format the arguments using `tjg::format()`,
and restore the enclosing style afterward.

::: format(const text_style&, tjg::format_string<Args...>, Args&&...)
    options:
      color_reference: true

## `format_to`

The corresponding `format_to()` overloads copy the formatted result to an
output iterator.

::: format_to(OutputIt, const text_style&, tjg::format_string<Args...>, Args&&...)
    options:
      color_reference: true

## `vformat`

Use `tjg::make_format_args<Char>()` and `tjg::vformat()` from
`<tjg/format.hpp>` to format a runtime pattern in any of the five character
types. The argument store adapts both ordinary and styled arguments.

```cpp
auto value = tjg::color::bold(u8"Tokyo");
auto args = tjg::make_format_args<char8_t>(value);
auto message = tjg::vformat(u8"Result: {}", args);
```

See [Runtime formatting](ref/util/runtime-format.md) for argument lifetimes
and the argument-store view.

The existing explicit-style `tjg::color::vformat()` overloads use the
standard library's native argument packs.

::: vformat(const text_style&, std::string_view, std::format_args)
    options:
      color_reference: true

## `vformat_to`

::: vformat_to(OutputIt, const text_style&, std::string_view, std::format_args)
    options:
      color_reference: true

The `tjg::color::vformat()` and `tjg::color::vformat_to()` overloads above
accept an argument pack created with `std::make_format_args`.
The referenced arguments must remain alive while the pack is used.

```cpp
int result   = 42;
auto args    = std::make_format_args(result);
auto message = tjg::color::vformat(tjg::color::fg(tjg::color::rgb::green),
                                   "Result: {}", args);
```

## Low-level SGR formatting

Use the styled formatting and [printing APIs](print.md) for application output.
They use the active writer and restore the enclosing style. Reserve the helpers
below for integrations that need raw [SGR] (Select Graphic Rendition) escape
sequences and manage terminal state directly.

### `to_sgr`

::: to_sgr
    options:
      color_reference: true

`tjg::color::to_sgr(style)` returns a `std::string` containing the ASCII bytes of
the ANSI SGR escape sequence. The result contains only the opening sequence.
An empty relative style produces an empty string. Unspecified
color channels emit no parameters. A relative style leaves those colors
unchanged; an absolute style begins with a reset, selecting terminal defaults
for them. An absolute-only style emits `"\x1b[0m"`.

```cpp
using namespace tjg::color;
const auto style = text_style{emphasis::bold, rgb{1, 2, 3}, term_color::black};
auto sgr = to_sgr(style);
```

The example emits one SGR sequence with unpadded parameters,
`\x1b[1;38;2;1;2;3;40m`. Here `\x1b` denotes the ESC character.
The function can allocate and is not `noexcept`.

#### Transitions from a known style

`tjg::color::to_sgr(final_style, initial_style)` returns the SGR needed to change from
the known initial style to the final style, without a trailing reset. The
second argument is required. Both arguments describe complete terminal states:
an empty foreground or background means the corresponding terminal-default
color, and absent emphasis means off. No inheritance occurs here. Resolve any
enclosing style before calling this overload. The absolute flag on the initial
style is ignored. Neither input is modified.

An absolute final style always emits a full reset followed by its own
attributes, even when the initial state has the same attributes. This case
delegates to `tjg::color::to_sgr(final_style)`.

```cpp
using namespace tjg::color;
const auto initial = bold(fg(term_color::red));
const auto final_style = underline(fg(term_color::red));
auto transition = to_sgr(final_style, initial);
// "\x1b[22;4m" leaves red text underlined and clears bold.
```

For a relative final style, identical complete states emit nothing. When the
state changes, the formatter emits one sequence with unpadded parameters. It
chooses the shorter of selective changes and a reset followed by the target
attributes, preferring selective changes on a tie.

Selective changes can restore default foreground or background with
SGR `39` or `49`. Bold and faint share SGR `22` for removal, so a surviving
intensity attribute is reapplied when necessary. Colors are compared by kind
and value, preserving terminal palette semantics.

Both overloads return `std::string`. Constructing the result can allocate.

### `sgr_reset`

::: sgr_reset
    options:
      color_reference: true

`tjg::color::sgr_reset<Char>` returns a `std::basic_string_view<Char>` containing
the four-character sequence `\x1b[0m`. `Char` defaults to `char`; specify
`wchar_t` for a wide-character view. The view refers to static storage and
remains valid for the lifetime of the program. The function allocates no
memory, is `noexcept`, and supports constant evaluation in C++23 and later.

Use the reset after manually styled text to restore terminal-default colors
and emphasis. It does not restore a previously active enclosing style.

```cpp
using namespace tjg::color;
auto message     = to_sgr(style) + "message";
const auto reset = sgr_reset();
message.append(reset.data(), reset.size());

auto wide_message = wrap_sgr<wchar_t>(style, L"message");
```

### `wrap_sgr`

`tjg::color::wrap_sgr(style, text)` returns a string containing the style's opening
SGR sequence, the text, and a terminal reset. The style comes first. Unlike
`format`, it copies the text literally: braces, embedded nulls, and escape
sequences are preserved without interpretation.

```cpp
const auto style = tjg::color::bold();
auto message     = tjg::color::wrap_sgr(style, "Result: {42}");
// "\x1b[1mResult: {42}\x1b[0m".
```

Empty text produces an empty string, even with a nonempty style. An empty
style returns only the text. Otherwise, the trailing reset restores terminal
defaults. The function leaves its inputs
unchanged, can allocate, and is not `noexcept`.

The character template accepts `std::basic_string_view<Char>` and returns
`std::basic_string<Char>`. A narrow convenience overload accepts arguments
convertible to `std::string_view`, including string literals and `std::string`.
For wide text, supply a view or specify the character type explicitly:

```cpp
auto wide_message = tjg::color::wrap_sgr<wchar_t>(style, L"Result: {42}");
auto wide_view    = std::basic_string_view<wchar_t>{L"message"};
auto another      = tjg::color::wrap_sgr(style, wide_view);
```

### SGR length constants

Both constants are `constexpr std::size_t` values available in C++23 and later:

| Constant                | Value | Meaning                                                                     |
| ----------------------- | ----- | --------------------------------------------------------------------------- |
| `tjg::color::sgr_max_length`   | `60`  | Capacity bound for generating SGR output.                                   |
| `tjg::color::sgr_reset_length` | `4`   | Length of the reset sequence returned by `sgr_reset`.                       |

Lengths count sequence characters, including ESC, brackets, parameters, and the
final `m`. They exclude any terminating null. `sgr_max_length` excludes the
text and trailing reset and is a capacity bound, not the actual output length.
Use the returned string's `size` for the actual opening length.

[SGR]: https://en.wikipedia.org/wiki/ANSI_escape_code#Select_Graphic_Rendition_parameters
