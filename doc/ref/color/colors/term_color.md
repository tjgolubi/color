# [`tjg::color::term_color`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/colors.hpp#L54)

Header: [`<tjg/color/colors.hpp>`](index.md).

## Synopsis

```cpp
enum class term_color : std::int8_t {
  black, red, green, yellow, blue, magenta, cyan, white,
  bright_black, bright_red, bright_green, bright_yellow,
  bright_blue, bright_magenta, bright_cyan, bright_white,
  gray = bright_black
};
```

## Description

Selects one of the terminal’s 16 named palette entries. The actual colors follow the terminal theme.

| Entries                       | Palette slots | Foreground [SGR](https://en.wikipedia.org/wiki/ANSI_escape_code#Select_Graphic_Rendition_parameters) | Background SGR |
| ---                           | ---           | ---                                                                                                  | ---            |
| `black` through `white`       | 0–7           | 30–37                                                                                                | 40–47          |
| `gray` through `bright_white`  | 8–15          | 90–97                                                                                                | 100–107        |

`gray` is the preferred name for palette slot 8. `bright_black` is an alias
for the same entry.

Conversion to [`rgb`](rgb/index.md) uses the fixed Xterm-default palette. The corresponding constants are [`rgb::xterm_black` through `rgb::xterm_bright_white`](rgb/rgb-constants.md#terminal-colors). Use the named enumerators when selecting a color. See also [`name_of`](name_of.md).

See [Xterm-default palette behavior](xterm-palette.md).

## Non-member functions

| Name                | Description                                               |
| ---                 | ---                                                       |
| [`blend`](blend.md) | Averages the fixed RGB equivalents of two or more colors. |
