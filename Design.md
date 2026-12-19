# Design overview

[Coordination home](README.md) · Updated December 18, 2026.

{color} lets callers compose styled text and control how it appears on a
destination. Keep simple uses concise and let applications choose when to
pay for Unicode processing. The sections below describe the integrated
text, encoding, and traversal design and proposed extensions.

## Text and output on dev

Each grapheme cluster in styled UTF text belongs entirely to one text span.
Transcode spans independently and preserve their styles and enclosing groups.

Use `char32_t` for decoded code points and Unicode table ranges.
`tjg::detail::unicode::invalid_code_point` marks a decoding error. It is
distinct from U+FFFD, which can occur in valid input. Keep numeric types for
table offsets, counts, masks, and raw numeric formatting.

Follow the standard string naming convention: `styled_text` names the
Latin-1 specialization `basic_styled_text<char>` and the other four concrete
aliases select their respective character types. Use `basic_styled_text`
with class template argument deduction when text supplies the character type.

The format string lets the caller choose the encoding without another
argument. On narrow destinations, the first call below writes a Latin-1
question mark for each unrepresentable character. The second writes UTF-8.

```cpp
tjg::println("{}", u8"東京");
tjg::println(u8"{}", u8"東京");
```

All four Unicode format-string types select UTF-8 on narrow destinations.
`tjg::format()` returns a string of the format string's character type.
ASCII and Latin-1 applications, especially embedded programs, should be
able to link without Unicode width, grapheme, casing, or wrapping tables.
Keep Unicode dependencies separable at link time. See the
[linker checks](BuildAndTest.md#narrow-output-linker-checks).

Unicode styled text uses its converting constructors for mixed-encoding
`+=` and plain right operands of `+`. A styled destination's `tjg::append()`
forwards to `+=`. Pass a string view explicitly for a range such as
`std::vector<char16_t>`. Keep the mixed styled operands of `+` unambiguous
and preserve the left operand's encoding, including for a plain left
operand. Latin-1 destinations require explicit conversion from Unicode.

Visit entire styled spans using `for_each_span()` and replace their text
using `transform_spans()`. Unit traversal through `for_each()` and
`transform()` works on code units or span-local UTF graphemes, according to
the character type. All four methods optionally accept the effective style.
Compute it only for callbacks that accept it. Preserve unchanged shared
strings and cached text views. Publish replacements only after every
callback and allocation has succeeded.

The backslash codec separates numeric escapes, which represent output
code units, from Unicode escapes, which represent scalars. The owning
operations preserve undecodable text where possible. Iterator operations
support stop and strict policies and return the offending offset for
resumption. Keep the codec constexpr-capable, including policy selection.

### Deferred UTF-8 output option

Consider an opt-in build policy (working name `TJG_UTF8_OUTPUT`) for
`print()`, `println()`, and `vprint()` on narrow destinations. Keep the
current default. Ordinary `char` input would still mean Latin-1. Select
UTF-8 before adapting arguments so characters survive formatting. Encoding
an already substituted question mark cannot recover the original character.
Account for typed runtime argument stores and styled writers. Keep
`format()` unchanged and apply any build policy consistently to the library
and consumers. This option is deferred.

## Table formatter proposal

The proposed `table(data)` takes a rectangular two-dimensional collection
of styled text. Aim for useful automatic layout with few controls. Callers
can underline headings or underlay backgrounds on their cells. Preserve
these styles through wrapping and alignment. The existing WrapTable demo
lays out its own cells and provides a useful comparison.

### Format specification

```text
table-spec  ::= ['#' | '='] [width] {'|' column-spec}
column-spec ::= [[fill] align] [width]
align       ::= '<' | '>' | '^'
```

```cpp
tjg::println("{}", table(data));
tjg::println("{:#80|<20|^12|>8}", table(data));
tjg::println(u8"{:=80|<20|^12|>8}", table(data));
```

| Flag   | Effect                                                         |
| ------ | -------------------------------------------------------------- |
| None   | No borders or horizontal rules.                                |
| `#`    | Full borders with single rules between logical rows.            |
| `=`    | Full borders with a double first interior rule for headings.    |

`=` includes all the borders supplied by `#`. Choose one flag. There is no
separate `h` flag. Place the heading rule after the entire first logical
row, including any wrapped lines. With Latin-1 output, use ASCII `+`, `|`,
and `-`, replacing `-` with `=` in the heading rule. With Unicode output,
use single box lines and mixed junctions for the double heading rule.

```text
+------+-----+   ┌──────┬─────┐
|Name  |Count|   │Name  │Count│
+======+=====+   ╞══════╪═════╡
|A     |    3|   │A     │    3│
+------+-----+   └──────┴─────┘
```

The initial width is the overall display budget, including borders and
separators. Each `|` starts a column. Omitted or zero column widths request
automatic sizing. Positive widths request cell space in display columns.
Use ordinary string alignment and fill syntax. For example, `.<20` pads on
the right with dots and `0>8` pads on the left with zeros.

### Layout ideas and open questions

Start with an 80-column budget like `wrapped()`, left and top alignment,
and two spaces between borderless columns. Consider measuring cells with
`measure_wrap()`, allocating widths separately from rendering, then using
`word_wrap()` and aligning each line. Keep UTF graphemes within their spans.

Decide whether requested widths may shrink, how to handle insufficient
space and the four-column wrapping minimum, and what to do with ragged
rows or excess specifications. Also open are dynamic widths, stream
support, heading padding, and parsing a literal `|` as a fill character.
The formatter is a proposal. Implementation awaits Terry's instructions.
