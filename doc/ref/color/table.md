# `tjg::color::table`

Header [`<tjg/color.hpp>`](index.md)

## Synopsis

```cpp
template<typename Rows>
[[nodiscard]] constexpr auto table(const Rows& rows) noexcept;
```

## Description

Returns a lightweight view of rows of styled cells. Keep the collection
alive until formatting or stream insertion finishes. Formatting reads the
current cells, so you can reuse the view after editing them.

The outer range and each row must support multiple passes through the
borrowed data. Each cell is a `basic_styled_text<Char>` with the same
character type throughout the table. Built-in arrays, nested `std::array`
and nested `std::vector` work. The longest row determines the column count.
Missing cells are empty. A table with no columns produces no output.

## Format specification

```text
table-spec  ::= ['#' | '='] [width] ['.' spacing] {'|' column-spec}
column-spec ::= [[fill] align] [width] ['.' indent]
align       ::= '<' | '>' | '^'
```

The first width is a soft limit in display columns, including borders and
separators. It defaults to 80. A narrower table keeps its natural width.
A wider table can exceed the limit when the minimum widths require it.

- With no flag, the table has no borders or horizontal rules.
- `#` puts a border around the table and a rule between logical rows.
- `=` includes the same borders and replaces the first interior rule
  with a double rule. It follows the entire first row, even when a heading
  wraps. Supply heading styles and cell backgrounds in the input.

The overall `.N` specifies the spacing between columns, including a
vertical border when present. The default is two spaces for borderless
tables and one display column for bordered tables. Zero spacing is allowed
only for borderless tables. With borders, split the remaining spaces into
padding on both sides of each cell. Even spacing puts the extra space
before the cell contents. The same cell padding applies at the outer
borders. Borderless tables have no spacing at their outer edges.

For example, the following specifications format two cells containing
`ABC` and `DEF` with Unicode output.

```text
{:.0}     ABCDEF
{:.2}     ABC  DEF
{:#.1}    │ABC│DEF│
{:#.2}    │ ABC│ DEF│
{:#.3}    │ ABC │ DEF │
```

Latin-1 output uses ASCII borders. Unicode output uses box-drawing
characters. With `tjg::format()` and the print functions, the format
string selects the output encoding. Standard formatting and stream
insertion use the [styled text mapping](formatter/index.md).

Each `|` starts a column specification. An empty or omitted specification
means automatic width, space fill, left alignment, and no hanging indent.
Extra specifications must parse but do not add columns. The separator
`|` is reserved and cannot be a fill character.

- `<`, `>`, and `^` align each physical line left, right, or center.
  Supply a single fill character before the alignment, as in `.<12`.
  Choose a fill that occupies one display column.
- A positive column width fixes the space for cell contents. Zero or
  omitted width uses the longest explicit line measured by
  [`measure_wrap()`](styled_text/measure_wrap.md). An empty automatic
  column keeps its separators even when its width is zero.
- To fit the limit, the widest automatic columns shrink together. Each
  stops at four columns or its natural width, whichever is smaller.
  Fixed widths are preserved.
- Columns at least four places wide use the wrapping rules of
  [`wrapped()`](wrapped.md). Narrower columns truncate each explicit line
  at a display-symbol boundary. UTF graphemes stay within their text spans.
- `.N` reserves N spaces on continuation lines. If fewer than four columns
  would remain for text, the formatter ignores that indent.
- Widths, spacing and indents accept nested replacement fields, including
  indexed fields. Follow the usual rules for automatic or manual argument
  indexing.
  Invalid syntax and invalid dynamic dimensions produce `std::format_error`.

For example, all five dimensions in the following format string are dynamic.

```cpp
tjg::println(u8"{:#{}.{}|>{}|<{}.{}}", table(data), 42, 3, 4, 0, 2);
```

The overall width is 42, spacing is 3, the first column is four columns
wide, and the second uses automatic width with a two-column hanging indent.

Cells start at the top of their row. Shorter cells receive padding up to
the height of the tallest cell. Formatting includes the final column's
padding and omits the final newline. Stream insertion consumes a positive
`std::setw()` as the overall width and uses the default borderless layout.

## Example

```cpp
using namespace tjg::color;
const styled_text data[][2] = {
  {"ID", "Task"},
  {"7", "Test the build"}
};
tjg::println("{:={}.3|>2|<8}", table(data), 20);
```

```text
+----+----------+
| ID | Task     |
+====+==========+
|  7 | Test the |
|    | build    |
+----+----------+
```

See the [styled table example](../../styled.md#tables) for Unicode borders.
