# [TableDemo](https://github.com/tjgolubi/color/blob/dev/demo/TableDemo.cpp)

This demo builds a dashboard with colored columns, emphasis across a row,
and a warning that uses its own style. Each row fits on one terminal line.
For cells that continue onto additional lines, see the
[WrapTable walkthrough](wrap-table.md).

From the repository root, build and run the demo with GNU make and a C++23
toolchain that supports `<format>` and `<print>`. Use an ANSI-capable terminal
to see the colors and emphasis.

```sh
make -C demo TableDemo
./demo/TableDemo
```

## Apply column defaults beneath cell styles

Each column supplies a [`text_style`](ref/color/text_style/text_style/index.md)
with foreground and background colors. The Notes column uses
[`fg()`](ref/color/text_style/fg.md) with
[`term_color::white`](ref/color/colors/term_color.md) and
[`bg()`](ref/color/text_style/text_style/bg.md) with
[`rgb::indigo`](ref/color/colors/rgb/rgb-constants.md). The cell helper uses
[`underlay()`](ref/color/styled_text/underlay.md) so explicit colors in a
`u8styled_text` cell take precedence. The three {color} dashboard demos use
UTF-8 styled text so column padding follows display width. ASCII cell
arguments convert to UTF-8 when passed to the row helper.

```cpp
namespace clr = tjg::color;
using clr::styled_text;
using clr::u8styled_text;
using clr::text_style;
using clr::fg;
using clr::bg;
using tc = clr::term_color;
using clr::rgb;
using clr::styled;

constexpr auto notes_color = fg(tc::white).bg(rgb::indigo);

auto cell(u8styled_text text, text_style column) -> u8styled_text {
  return underlay(column, text);
}

const styled_text nas_note = styled_text{"All", fg(tc::red).bg(tc::cyan)}
                     + " volumes " + styled_text{"healthy", fg(tc::green)};
```

With `cell(nas_note, notes_color)`, `All` keeps its red foreground and cyan
background. The plain ` volumes ` inherits the column's white foreground and
indigo background; `healthy` keeps its green foreground and inherits indigo.
Padding also uses the column defaults. Using
[`overlay()`](ref/color/styled_text/overlay.md) here would replace explicit
colors throughout the relative cell contents.

## Combine row emphasis with fixed-width fields

The demo's `print_row` function passes the row style to
[`tjg::println()`](ref/color/println.md) and formats four cells.
The `u8` format string selects UTF-8 output.

```cpp
tjg::println(row, u8"{:<16.16} {:^12.12} {:>12.12} {:<30.30}",
             cell(std::move(service), service_color),
             cell(std::move(status),  status_color),
             cell(std::move(latency), latency_color),
             cell(std::move(notes),   notes_color));
```

Service and Notes are left-aligned, Status is centered, and Latency is
right-aligned. Each field uses equal width and precision: short text is padded
and long text is truncated to the column width. The literal spaces between
fields use the row style rather than a column background.

The heading row combines [`bold()`](ref/color/text_style/bold.md) and
[`underline()`](ref/color/text_style/text_style/underline.md). The Backup
row uses bold, and the Old server row uses
[`faint()`](ref/color/text_style/faint.md). Relative cell contents inherit
that emphasis while retaining their explicit colors and column backgrounds.

The dashboard programs group their named status values and styled notes
near the start of `main()`. The calls that print the rows then appear
together in display order. Here is the corresponding block in TableDemo.

```cpp
auto bold_underline = clr::bold().underline();

tjg::println("SYSTEM HEALTH DASHBOARD\n");

print_row("Service"   , "Status" , "Latency", "Notes"       , bold_underline);
print_row("NAS"       , ok       ,   "12 ms", nas_note);
print_row(u8"東京 NAS", ok       ,    "9 ms", u8"Café 東京: all systems normal");
print_row("VPN"       , ok       ,   "38 ms", vpn_note);
print_row("Backup"    , warn     ,  "215 ms", backup_note       , bold());
print_row("Database"  , fail     ,      "--", db_note           , bold());
print_row("Old server", "OFFLINE",      "--", "Maintenance mode", faint());
```

TableDemoCpp names the equivalent SGR parameters using string views.
TableDemoFmt groups its foreground styles and styled note fragments in
the same order, and TableDemoOstream groups the styled cell values.
TableDemoAuto stores those values in a cell matrix. All five programs
produce the same dashboard text and alignment.

## Protect an absolute span

The Database row uses [`absolute()`](ref/color/text_style/text_style/absolute.md)
for a red-on-white warning. Its emphasis includes
[`blink()`](ref/color/text_style/text_style/blink.md).

```cpp
constexpr auto critical_style =
    fg(rgb::red).bg(rgb::white).bold().blink().absolute();
const styled_text db_note = "Connection refused: "
             + styled_text{"CRITICAL!", critical_style}
             + " Database service is unavailable";
```

`CRITICAL!` uses its own foreground, background, and emphasis. The column style
resumes after it. The Notes field's precision of 30 cuts off the trailing
explanation.

![TableDemo in a Windows terminal with colored columns, aligned UTF-8 text, and highlighted alerts](table-demo.png)

`東京` occupies six UTF-8 bytes and `Café` occupies five. Both have an estimated
display width of four columns. An ANSI-capable terminal shows the native
styling, including blink where supported.

The title and final request ID use `tjg::println()` from
`<tjg/print.hpp>`. The request ID's own style is supplied through
`styled()`, and its UTF-8 format string preserves the em dash.

```cpp
tjg::println(u8"\nRequest ID: {:04x} — completed",
             styled(42, fg(tc::bright_cyan)));
```

## Center a cell with stream insertion

[TableDemoOstream](https://github.com/tjgolubi/color/blob/dev/demo/TableDemoOstream.cpp)
uses stream insertion for the same dashboard.
[`tjg::color::center()`](ref/color/styled_text/string-utilities.md#column-alignment)
measures the styled Status text in display columns and pads both sides to a
minimum of 12 columns. When the padding is odd, the extra space goes on the
right. The status keeps its original styles.

```cpp
out        << std::left << std::setw(16)
           << cell(std::move(service), service_color, row)
    << ' ' << cell(clr::center(status, 12), status_color, row)
    << ' ' << std::right << std::setw(12)
           << cell(std::move(latency), latency_color, row)
    << ' ' << std::left << std::setw(30)
           << cell(std::move(notes),   notes_color, row) << '\n';
```

Applying `cell()` after centering gives the padding the same column
background as the text. The other cells use `std::setw()` with left or
right alignment. Long cells keep their full text.

## Generate the dashboard from a cell matrix

[TableDemoAuto](https://github.com/tjgolubi/color/blob/dev/demo/TableDemoAuto.cpp)
uses [`table()`](ref/color/table.md) to format the entire dashboard at once.
The seven rows and four columns form a matrix of `u8styled_text` values.
The contents retain their individual styles, including the absolute
`CRITICAL!` warning.

```cpp
u8styled_text cells[7][4] = {
  {"Service"   , "Status" , "Latency", "Notes"},
  {"NAS"       , ok       ,   "12 ms", nas_note},
  {u8"東京 NAS", ok       ,    "9 ms", u8"Café 東京: all systems normal"},
  {"VPN"       , ok       ,   "38 ms", vpn_note},
  {"Backup"    , warn     ,  "215 ms", backup_note},
  {"Database"  , fail     ,      "--", db_note},
  {"Old server", "OFFLINE",      "--", "Maintenance mode"}
}; // cells
```

Define the column colors and row emphasis separately from the cell contents.
Use `underlay()` to apply both styles to every cell while preserving its
explicit colors and absolute styles.

```cpp
constexpr text_style column_style[] = {
  fg(tc::white).bg(rgb::dark_blue),
  fg(tc::white).bg(rgb::dark_green),
  fg(tc::white).bg(rgb::dark_golden_rod),
  fg(tc::white).bg(rgb::indigo)
};

constexpr text_style row_style[] = {
  bold().underline(), {}, {}, {}, bold(), bold(), faint()
};

for (auto row = 0; row < 7; ++row) {
  for (auto col = 0; col < 4; ++col)
    cells[row][col].underlay(column_style[col]).underlay(row_style[row]);
}
```

One format string supplies the alignment and fixed width of each column.
The overall `.1` leaves one space between columns, with no borders.
Each `!` truncates long cells to their specified width instead of wrapping.
The formatter supplies the padding and row breaks, and `println()` adds
the final newline.

```cpp
tjg::println(u8"{:.1|<16!|^12!|>12!|<30!}", clr::table(cells));
```

The table produces the same text and alignment as the fixed-width dashboard.
Cell padding carries the cell's style, and the spaces between columns use
the enclosing style. To try this version, build and run it directly.

```sh
make -C demo TableDemoAuto
./demo/TableDemoAuto
```

See the [Demos page](demos.md) for the other dashboard implementations.
