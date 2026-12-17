# [Wrapping tagged prose](https://github.com/tjgolubi/color/blob/dev/demo/Tagged.cpp)

The Tagged demo prints the same release note three ways. The two 40-column
examples have the same line breaks, with the lines aligned to opposite edges.
At 64 columns, the long yellow phrase fits on one line.

![Tagged terminal output at 40 columns left aligned, 40 columns right aligned, and 64 columns left aligned](tagged-demo.png)

## Build and run

Use GNU make and a C++23 toolchain with `<format>` and `<print>`. Run the demo
in a UTF-8 terminal with color support.

```sh
make -C demo Tagged
./demo/Tagged
```

## Style the note

[`tagged()`](styled.md#styling-prose-with-tags) converts the source string to
`styled_text<char8_t>`. A dark blue background
and bold white text distinguish the title. In the body, the yellow inner tag
and bold shorthand highlight the same phrase. Cyan resumes when that tag
closes, and `_stays visible_` adds underline to a second phrase.

```cpp
namespace clr = tjg::color;
using em = clr::emphasis;
using namespace clr;

constexpr std::basic_string_view prose =
  "<bold white on dark_blue>Release highlights</>\n\n"
  "<cyan>Task reports now wrap <yellow>**long descriptions and notes**</> "
  "to fit the report. The full note _stays visible_ in a narrow column.</>\n"
  "\n"
  u8"**👉 Tip 👈** Open a task to read its full history. 🙂";

const styled_text note = tagged(prose);
```

The adjacent string literals form one UTF-8 string because the final literal
has a `u8` prefix. Both the string view and the styled note deduce their
character type.

## Wrap and align the same text

The demo passes the parsed note to [`wrapped()`](ref/color/wrapped.md) in
three format fields. Each heading is centered in an 80-column field with
reverse and bold emphasis. Width sets the note's line limit in display
columns. `<` aligns each line to the left and `>` aligns it to the right.
The colors and emphasis stay with their text, including where the yellow
phrase spans two lines.

```cpp
auto heading_emphasis = em::reverse | em::bold;

tjg::println(u8"{:^80}\n\n{:<40}\n",
             styled(">>> 40 columns, left aligned <<<", heading_emphasis),
             wrapped(note));

tjg::println(u8"{:^80}\n\n{:>40}\n",
             styled(">>> 40 columns, right aligned <<<", heading_emphasis),
             wrapped(note));

tjg::println(u8"{:^80}\n\n{:<64}\n",
             styled(">>> 64 columns, left aligned <<<", heading_emphasis),
             wrapped(note));
```

The demo includes `<tjg/print.hpp>` and uses `u8` format strings so
`tjg::println()` emits UTF-8, preserving the emoji in the tip. The fixed
field widths make the three layouts directly comparable.
For wrapped text in table cells, see [WrapTable](wrap-table.md), or return to
the [Demos page](demos.md).
