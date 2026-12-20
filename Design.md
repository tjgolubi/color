# Design overview

[Coordination home](README.md) · Updated December 20, 2026.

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

Inline markup parsed by `tagged()` accepts space-separated emphasis names
with or without colors. For example, `<bold italic>text</>` applies both
attributes. Explicit `<color=...>` tags still require a color.

### Deferred UTF-8 output option

Consider an opt-in build policy (working name `TJG_UTF8_OUTPUT`) for
`print()`, `println()`, and `vprint()` on narrow destinations. Keep the
current default. Ordinary `char` input would still mean Latin-1. Select
UTF-8 before adapting arguments so characters survive formatting. Encoding
an already substituted question mark cannot recover the original character.
Account for typed runtime argument stores and styled writers. Keep
`format()` unchanged and apply any build policy consistently to the library
and consumers. This option is deferred.

## Table formatter

`tjg::color::table(data)` borrows a multipass range of rows of styled
text. Keep the data alive through rendering. The longest row determines
the column count. Missing cells are empty. A table with no columns emits
nothing. Callers style headings and cell backgrounds themselves.

### Format specification

```text
table-spec  ::= ['#' | '='] [width] ['.' spacing] {'|' column-spec}
column-spec ::= [[fill] align] [width-spec] ['!' | '.' indent]
align       ::= '<' | '>' | '^'
width-spec  ::= '*' | width | width '-' [width] | '-' width
```

```cpp
tjg::println("{}", table(data));
tjg::println("{:#80.3|<20|^12|>8}", table(data));
tjg::println(u8"{:=80.3|<12-24|^*|>8!}", table(data));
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
+------+-------+   ┌──────┬───────┐
| Name | Count |   │ Name │ Count │
+======+=======+   ╞══════╪═══════╡
| A    |     3 |   │ A    │     3 │
+------+-------+   └──────┴───────┘
```

The initial width is the overall display budget, including borders and
separators. Each `|` starts a column. Omitted or zero column widths request
automatic sizing. Positive widths request cell space in display columns.
Use ordinary string alignment and fill syntax. For example, `.<20` pads on
the right with dots and `0>8` pads on the left with zeros.

Widths, bounds, spacing, and hanging indents accept nested replacement fields.
The parser reserves `|` as a separator. It validates surplus specifications
and ignores them during layout. Unspecified columns use automatic width,
left alignment, space fill and no indent. The constexpr parser caches eight
specifications without allocation and reparses only the overflow.
Rendering allocates temporary vectors for column layout and the current
row's lines.

### Layout

The default soft limit is 80 display columns. Stream insertion accepts a
positive `std::setw()` as the limit. The overall `.N` selects the column
spacing, including the vertical border when present. The default is two
spaces without borders and one column with borders. Borderless spacing
may be zero. Bordered spacing must be positive. Split the spaces remaining
after the border into left and right cell padding, giving any extra space
to the left. Apply the same padding at the outer borders. Borderless
tables have no outer spacing.

Measure cells using their column's hanging indent. Let L be the maximum
`longest_line` and H the maximum `longest_hyphenated` across its cells.
The default minimum M is `min(L, max(4, H))`.

| Width spec |   Minimum |          Ideal |
| ---------- | --------: | -------------: |
| Omitted/0  |         M |              L |
| `*`        |         L |              L |
| `12`       |        12 |             12 |
| `12-`      |        12 |     max(12, L) |
| `-24`      | min(M,24) |      min(L,24) |
| `12-24`    |        12 | clamp(L,12,24) |

Zero means unspecified for bounds. Reject a nonzero lower bound greater
than a nonzero upper bound. Enforce a floor of `min(4, ideal)` for flexible
columns, preserving smaller natural widths and explicit maxima. A binary
search selects the largest common cap that fits the resolved bounds,
then distributes remaining columns without exceeding their ideals.
Preserve every minimum, even when the result overflows the requested
width. Leave surplus space beyond ideal widths unused.

Top-align cells and align each physical line independently. Below four
columns, or when the column specification ends in `!`, truncate each
explicit line at a display-symbol boundary. Otherwise wrap and apply `.N`
spaces of hanging indent only if at least four columns
remain for text. Preserve style spans and grapheme boundaries. Keep final
column padding and omit the trailing newline.

### Measurement and numeric punctuation

`measure_wrap()` accepts a hanging indent for all five character types,
for plain and styled text. Measure the first word or hyphenated piece on
the first explicit line without that indent. Include it for subsequent
words, pieces, and nonblank explicit lines where applicable. Blank lines
remain empty and the explicit line count is unchanged. Retain the same
normalization and break rules in measurement and wrapping.

An ASCII comma or period between digits stays inside the word. Narrow
and wide text recognize ASCII digits, while explicit UTF text also
recognizes Unicode decimal digits (category Nd). Use the shared token
scanner so both measurement and actual wrapping agree. Oversized numeric
words remain subject to forced splitting.
