# Proposed changes to `{color}` — `measure_wrap()` and `table()`

**Goal.** Let automatic columns shrink to a content-derived minimum. Allow
callers to override either width bound. Honor every resolved minimum, even when
the table must exceed its requested width.

## 1. Hanging indentation in `measure_wrap()`

Add the same optional hanging indent as `word_wrap()` to every plain-text and
styled-text overload, including the Unicode overloads. Keep the existing
`wrap_measurement` structure.

```cpp
auto measure_wrap(std::string_view text, std::size_t indent = 0)
    -> wrap_measurement;
```

| Member               | Proposed meaning in display columns |
| -------------------- | ----------------------------------- |
| `longest_word`       | Width required to preserve whole words, including applicable indentation |
| `longest_hyphenated` | Width required to preserve pieces between permitted hyphen breaks, including applicable indentation |
| `longest_line`       | Widest explicit line, including applicable indentation |
| `line_count`         | Existing count of explicit lines, unchanged |

The first line uses the full width. Each subsequent nonblank line receives the
hanging indent, including after explicit newlines. Blank lines remain empty.
Preserve existing behavior for zero indent and share normalization,
tokenization, display widths, and break rules with `word_wrap()`.

Account for the position of a word or piece when measuring it. Adding the indent
to the largest measurement unconditionally would overestimate the width.

```cpp
const auto m = tjg::measure_wrap("extraordinary cat", 4);
// m.longest_word == 13
// m.longest_line == 17
```

The first word needs 13 columns on the unindented first line. If “cat” moves to
its own line, it needs seven columns including indentation.

## 2. Proposed table format specification

```ebnf
table-spec   ::= [border] [width] ['.' spacing] { '|' column-spec }
border       ::= '#' | '='
column-spec  ::= [[fill] align] [width-spec] ['!' | '.' indent]
align        ::= '<' | '>' | '^'

width-spec   ::= '*'
               | width
               | width '-' [width]
               | '-' width

width        ::= dimension
spacing      ::= dimension
indent       ::= dimension
dimension    ::= integer | dynamic
dynamic      ::= '{' [arg-id] '}'
integer      ::= digit {digit}
arg-id       ::= integer
digit        ::= '0' | '1' | '2' | '3' | '4'
               | '5' | '6' | '7' | '8' | '9'
```

Keep the existing fill rules. A fill character occupies one display column.
Braces and the column separator `|` are reserved.

- The default table is borderless with a requested width of 80 and spacing of
  two columns.
- `#` adds borders and horizontal rules. `=` uses a double rule below the first
  logical row. Bordered spacing defaults to one and must be at least one.
- `<`, `>`, and `^` align left, right, and center. Left alignment is the
  default.
- `!` truncates instead of wrapping. `.N` on a column sets a hanging indent.
  These suffixes remain mutually exclusive.
- Numeric dimensions accept nonnegative dynamic arguments. Preserve the usual
  indexing rules. Negative values are format errors.

## 3. Resolve column widths

Measure each cell with the column's hanging indent. Let **H** be the maximum
`longest_hyphenated` and **L** the maximum `longest_line` across the column,
including any heading supplied as a cell.

**Automatic allocation never squeezes a column below four display columns.** If
its natural width is already smaller, keep that width. In the `{color}`
display-width model, a single grapheme can occupy up to four display columns.
This limit leaves enough room for the widest grapheme without widening empty
columns or short fields such as IDs.

Let **M** be the default minimum. Apply the floor in the table allocator so
`measure_wrap()` continues to report actual measurements.

```cpp
constexpr std::size_t min_wrap_width = 4;
const auto M = std::min(L, std::max(min_wrap_width, H));
```

| Column spec    |    Minimum |      Ideal |
| -------------- | ---------: | ---------: |
| Omitted or `0` |          M |          L |
| `*`            |          L |          L |
| `12`           |         12 |         12 |
| `12-`          |         12 | max(12, L) |
| `-24`          | min(M, 24) | min(L, 24) |
| `12-24`        |         12 | clamp(L, 12, 24) |

The minimum is a hard lower bound. The ideal is the widest useful allocation.
An explicit maximum can lower the measured minimum. An explicit minimum can
widen a naturally narrow column. Reject an explicit nonzero minimum greater than
an explicit nonzero maximum with `std::format_error`.

Zero means unspecified for a **column width or bound**. Thus `0-24` means `-24`,
`12-0` means `12-`, and `0-0` selects automatic sizing. This lets dynamic
callers use one format string for optional bounds. Preserve the existing
meanings of zero overall width and zero spacing.

`*` fixes a column at its natural width. Keep it as a literal format-spec
convenience. Dynamic callers can compute the maximum `longest_line` with
`measure_wrap()` and supply it as a fixed width. No negative sentinel or new
argument type is needed.

## 4. Allocate the available space

Replace the internal `fixed` flag with a per-column minimum.

```cpp
struct table_width {
    std::size_t width;    // Initially ideal, finally allocated
    std::size_t minimum;
};
```

A fixed column has `minimum == width`. Retain the binary search in `fit_table()`.

1. For each flexible column, enforce a floor of `min(4, ideal)` even when the
   caller supplies a smaller lower bound. A fixed width or explicit maximum
   below four still constrains the ideal. Reserve space for borders and
   separators, guarding against unsigned underflow.
2. If the remaining budget cannot cover the minimums, assign every minimum and
   let the table exceed its requested width.
3. If all ideals fit, keep them. Leave surplus width unused.
4. Otherwise find the largest common cap that fits, using the following
   candidate width for each column.

```cpp
std::clamp(cap, col.minimum, col.width)
```

5. Distribute remaining columns of space among eligible fields without exceeding
   their ideals.

## 5. Examples

```cpp
"{:80|>*|*|8-24|4-}"
```

A right-aligned natural-width ID, a natural-width date, a project between 8 and
24 columns, and a description that may shrink to four columns. The explicit
minimum allows forced hyphenation when necessary.

```cpp
"{:=120.3|^*|>6|10-30!|12-.4}"
```

A bordered table with a double rule below the heading. The first column is
centered at natural width. The second is right-aligned at width six. The third
truncates within the range 10–30. The fourth has a minimum of 12 and a hanging
indent of four.

```cpp
tjg::println("{:{}.{}|>*|{}-{}!|{}-.{}}",
             table(data), 100, 2, 8, 24, 12, 4);
```

The dynamic arguments supply the overall width, spacing, second column's bounds,
and third column's minimum and indent.

## 6. Four-column minimum in practice

L: natural width
H: longest hyphenated piece
M: Default minimum

|  L |  H |  M |
|---:|---:|---:|
|  0 |  0 |  0 |
|  2 |  2 |  2 |
|  3 |  3 |  3 |
| 10 |  2 |  4 |
| 20 |  8 |  8 |

A naturally three-column ID stays three columns wide. A ten-column field
containing only two-column words can shrink to four. When the table has no space
left to distribute, preserve all resolved minimums even if the result exceeds
the requested table width.

For hanging indentation, retain the existing fallback. If fewer than four
display columns would remain for continuation text, ignore the indent. For a
field narrower than four, truncate each explicit line at a display-symbol
boundary.

Four is a safety limit for wrapping. Applications can choose a larger minimum
for readability. For example, `20-` keeps a Taskwarrior description at least 20
columns wide.
