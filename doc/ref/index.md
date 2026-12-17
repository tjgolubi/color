# {color} API reference

Browse by topic or by the public header you include.

## Topics

- Colors and palettes: [`term_color`](color/colors/term_color.md), [`rgb`](color/colors/rgb/index.md), [`gray`](color/colors/gray/index.md), [`cube`](color/colors/cube/index.md), [`color_t`](color/colors/color_t.md), [`color()`](color/colors/color.md).
- Xterm-default palette: [indexed color behavior and fixed RGB conversions](color/colors/xterm-palette.md).
- Text styles: [`text_style`](color/text_style/text_style/index.md), [`emphasis`](color/text_style/emphasis.md), [`fg`](color/text_style/fg.md), [`bg`](color/text_style/bg.md).
- Styled text: [`basic_styled_text`](color/styled_text/basic_styled_text/index.md), [`styled_text`](color/styled_text/styled_text.md), [`styled`](color/styled.md), [`tagged`](color/styled_text/tagged.md).
- Formatting and output: [`format`](color/format.md), [runtime formatting](util/runtime-format.md), [`print`](color/print.md), [`println`](color/println.md), [`vprint`](color/vprint.md), [stream insertion](color/operator-insertion.md).
- Terminal sequences: [SGR](https://en.wikipedia.org/wiki/ANSI_escape_code#Select_Graphic_Rendition_parameters) [helpers](color/sgr/index.md), [`parse_styled_text`](color/sgr/parse_styled_text.md), [`strip_ansi`](util/strip_ansi.md).
- Backslash codec: [`bs_encode`](util/bs_encode.md), [`bs_encode_to`](util/bs_encode_to.md), [`bs_decode`](util/bs_decode.md), [`bs_decode_to`](util/bs_decode_to.md), and [`bs_policy`](util/bs_policy/index.md).
- Shared tools: [TJG utilities](util/index.md).

## Public headers

- [`<tjg/color.hpp>`](color/index.md)
- [`<tjg/color/colors.hpp>`](color/colors/index.md)
- [`<tjg/color/text_style.hpp>`](color/text_style/index.md)
- [`<tjg/color/styled_text.hpp>`](color/styled_text/index.md)
- [TJG utility headers](util/index.md)

[User guide](../index.md)
