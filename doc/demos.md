# Demos

These programs show how to style terminal output, wrap prose, and build
table layouts. Start with StyledDemo for a short example, or see how Tagged
prints the same styled note at different widths and alignments.

| Demo                               | What it shows                                                                |
| ---------------------------------- | ---------------------------------------------------------------------------- |
| [StyledDemo][styled-demo]          | Apply styles to individual values or the whole message with `tjg::println()`. |
| [StyledTextDemo][styled-text-demo] | [Walkthrough](styled-text-demo.md) of composition, underlay, and overlay.    |
| [Tagged][tagged]                   | [Walkthrough](tagged-demo.md) of tagged prose, wrapping, and alignment.      |
| [AutoTable][auto-table]           | Format [styled tables](styled.md#tables) with automatic column sizing.        |
| [WrapTable][wrap-table]            | [Walkthrough](wrap-table.md) of wrapping and aligning styled cells.          |
| [TableDemo][table-demo]            | [Walkthrough](table-demo.md) of a colored dashboard with fixed-width fields. |
| [TableDemoAuto][table-auto]        | [Generate the dashboard from a cell matrix](table-demo.md#generate-the-dashboard-from-a-cell-matrix). |
| [TableDemoOstream][table-ostream]  | Render the dashboard with stream insertion and a [centered Status column](table-demo.md#center-a-cell-with-stream-insertion). |
| [TableDemoCpp][table-cpp]          | Render the dashboard with standard C++23 and raw SGR sequences.              |
| [TableDemoFmt][table-fmt]          | Render the dashboard with {fmt}.                                             |
| [Result42Compare][result-compare]  | Compare one styled message using raw SGR, {fmt}, and {color}.                |

## Build and run

From the repository root, use GNU make and a C++23 toolchain with support for
`<format>` and `<print>`. Use an ANSI-capable UTF-8 terminal to see the styles
and Unicode characters.

```sh
make -C demo StyledDemo
./demo/StyledDemo
```

Replace `StyledDemo` with another demo name. `TableDemoFmt` and
`Result42Compare` require a built copy of {fmt}. See the
[demo README][demo-build] for build options.

The formatted {color} demos include `<tjg/color.hpp>` and
`<tjg/print.hpp>`. They use `tjg::print()` and `tjg::println()` with styled
arguments and with optional styles for the whole message. The UTF-8
examples use `u8` format strings.

[styled-demo]: https://github.com/tjgolubi/color/blob/dev/demo/StyledDemo.cpp
[styled-text-demo]: https://github.com/tjgolubi/color/blob/dev/demo/StyledTextDemo.cpp
[tagged]: https://github.com/tjgolubi/color/blob/dev/demo/Tagged.cpp
[auto-table]: https://github.com/tjgolubi/color/blob/dev/demo/AutoTable.cpp
[wrap-table]: https://github.com/tjgolubi/color/blob/dev/demo/WrapTable.cpp
[table-demo]: https://github.com/tjgolubi/color/blob/dev/demo/TableDemo.cpp
[table-auto]: https://github.com/tjgolubi/color/blob/dev/demo/TableDemoAuto.cpp
[table-ostream]: https://github.com/tjgolubi/color/blob/dev/demo/TableDemoOstream.cpp
[table-cpp]: https://github.com/tjgolubi/color/blob/dev/demo/TableDemoCpp.cpp
[table-fmt]: https://github.com/tjgolubi/color/blob/dev/demo/TableDemoFmt.cpp
[result-compare]: https://github.com/tjgolubi/color/blob/dev/demo/Result42Compare.cpp
[demo-build]: https://github.com/tjgolubi/color/blob/dev/demo/README.md
