# [StyledTextDemo](https://github.com/tjgolubi/color/blob/dev/demo/StyledTextDemo.cpp)

StyledTextDemo combines pieces into one [`styled_text<>`](ref/color/styled_text/styled_text.md)
line, then prints it with [`underlay()`](ref/color/styled_text/underlay.md)
and [`overlay()`](ref/color/styled_text/overlay.md). Comparing the two
versions shows how local styles interact with the style of the whole line.

![StyledTextDemo output showing the original line, the underlay that preserves red and blue, and the overlay that applies white on gray](styled-text-demo.png)

From the repository root, build and run it with GNU make and a C++23
toolchain that supports `<format>` and `<print>`.

```sh
make -C demo StyledTextDemo
./demo/StyledTextDemo
```

## Compose a line from styled pieces

The demo includes `<tjg/color.hpp>` and `<tjg/print.hpp>`, with a local
namespace alias for the color functions.

```cpp
namespace clr = tjg::color;
using namespace clr;
using enum clr::term_color;
```

The first group uses [`fg()`](ref/color/text_style/fg.md) to set its default
foreground to [`term_color::red`](ref/color/colors/term_color.md). The
nested [`bold()`](ref/color/styled_text/bold.md) span inherits that red and
adds bold. The plain ` | ` separators between groups have no local style.

```cpp
styled_text red_text = underlay(fg(red), "red text with "
              + bold("nested bold") + " still red");

styled_text line = red_text
          + " | " + underlay(bg(blue), "blue background")
          + " | " + absolute(underline("reset+underline only"))
          + " | " + reverse(overlay(fg(red), "reverse red"));

tjg::println("{}", line);
```

The `char` format string selects Latin-1 output. All the text in this demo
uses ASCII characters, which are part of Latin-1.

The second group supplies its own blue background with
[`bg()`](ref/color/text_style/bg.md). The third group uses
[`absolute()`](ref/color/styled_text/absolute.md) to start from terminal
defaults and [`underline()`](ref/color/styled_text/underline.md) to apply
only underline. The last group combines a red foreground with
[`reverse()`](ref/color/styled_text/reverse.md).

## Compare underlay and overlay

The demo adds plain text at both ends of the line and creates a
[`text_style`](ref/color/text_style/text_style/index.md) with white
foreground, gray background, and [`strike()`](ref/color/text_style/text_style/strike.md)
for strikethrough. It prints the same text twice, applying that style in a
different way each time.

```cpp
styled_text line2 = "This is part1.  " + line + "  This is part2.";
constexpr auto surrounding = fg(white).bg(gray).strike();

tjg::println("Underlay:");
tjg::println("{}", underlay(surrounding, line2));

tjg::println("Overlay:");
tjg::println("{}", overlay(surrounding, line2));
```

With **underlay**, red text keeps its red foreground and the blue-background
span keeps its blue background. The surrounding style supplies the colors
each span leaves unspecified. With **overlay**, white and gray replace the
foreground and background throughout the relative spans. In both versions,
relative spans gain strikethrough and keep their own emphasis, such as bold
or reverse. The absolute span stays underline-only in both versions.

See the [styled-text guide](styled.md#structured-styled-text) for more on
combining styles, or return to the [Demos page](demos.md).
