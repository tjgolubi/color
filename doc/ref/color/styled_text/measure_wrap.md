# [`tjg::color::measure_wrap`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/styled_text.hpp#L287)

Declared in [`<tjg/color/styled_text.hpp>`](index.md) and available through
[`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
struct wrap_measurement {
  std::size_t longest_word{};
  std::size_t longest_hyphenated{};
  std::size_t longest_line{};
  std::size_t line_count{};
};

auto measure_wrap(const styled_text& text) -> wrap_measurement;
auto measure_wrap(const wstyled_text& text) -> wrap_measurement;
auto measure_wrap(const u8styled_text& text) -> wrap_measurement;
auto measure_wrap(const u16styled_text& text) -> wrap_measurement;
auto measure_wrap(const u32styled_text& text) -> wrap_measurement;
```

## Description

Measures styled text using the normalization and break rules of
[`word_wrap()`](word_wrap.md). The three width fields count display columns.
Measurements exclude hanging indent. The input remains unchanged.

| Member | Meaning |
| --- | --- |
| `longest_word` | Widest span between ordinary or ideographic breaks. Visible and soft hyphens stay within the word. A soft hyphen takes zero columns here. |
| `longest_hyphenated` | Widest piece when visible and soft hyphen breaks are allowed. A break at a soft hyphen includes one column for the displayed hyphen. |
| `longest_line` | Width of the widest explicit line after trimming trailing spaces. |
| `line_count` | Number of explicit lines, including leading and interior blank lines. Trailing blank lines are ignored. |

No-break spaces and forced splits do not create measurement boundaries.
The three explicit UTF types use grapheme display widths. The `char` and
`wchar_t` types count one column per code unit after normalization.

## Example

```cpp
using namespace tjg::color;

const auto [word, piece, line, count] =
  measure_wrap(u8styled_text{u8"ab\u00adcd\n東京"});
// word == 4, piece == 3, line == 4, count == 2
```

## See also

[`display_width`](../display_width.md) measures text for field padding.
The [wrapping guide](../../../styled.md#wrapping-text-into-lines) explains
how to choose a width and wrap the text.
