# [`tjg::color::measure_wrap`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/styled_text.hpp#L287)

Plain-text overloads are declared in `<tjg/word_wrap.hpp>` in namespace
`tjg`. Styled
overloads are declared in [`<tjg/color/styled_text.hpp>`](index.md).
All are available through [`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
namespace tjg {

struct wrap_measurement {
  std::size_t longest_word{};
  std::size_t longest_hyphenated{};
  std::size_t longest_line{};
  std::size_t line_count{};
};

[[nodiscard]]
auto measure_wrap(std::string_view text, std::size_t indent = 0)
  -> wrap_measurement;
[[nodiscard]]
auto measure_wrap(std::wstring_view text, std::size_t indent = 0)
  -> wrap_measurement;
[[nodiscard]]
auto measure_wrap(std::u8string_view text, std::size_t indent = 0)
  -> wrap_measurement;
[[nodiscard]]
auto measure_wrap(std::u16string_view text, std::size_t indent = 0)
  -> wrap_measurement;
[[nodiscard]]
auto measure_wrap(std::u32string_view text, std::size_t indent = 0)
  -> wrap_measurement;
template<TextCodeUnit Char>
[[nodiscard]]
auto measure_wrap(const std::basic_string<Char>& text, std::size_t indent = 0)
  -> wrap_measurement;
template<TextCodeUnit Char>
[[nodiscard]]
auto measure_wrap(const Char* text, std::size_t indent = 0)
  -> wrap_measurement;

} // tjg

namespace tjg::color {

auto measure_wrap(const styled_text& text, std::size_t indent = 0)
  -> tjg::wrap_measurement;
auto measure_wrap(const wstyled_text& text, std::size_t indent = 0)
  -> tjg::wrap_measurement;
auto measure_wrap(const u8styled_text& text, std::size_t indent = 0)
  -> tjg::wrap_measurement;
auto measure_wrap(const u16styled_text& text, std::size_t indent = 0)
  -> tjg::wrap_measurement;
auto measure_wrap(const u32styled_text& text, std::size_t indent = 0)
  -> tjg::wrap_measurement;

} // tjg::color
```

## Description

Accepts standard strings, string views, and null-terminated pointers for
`char`, `wchar_t`, `char8_t`, `char16_t`, and `char32_t`, as well as the
corresponding styled-text types. Plain-text overloads borrow the input during
the call.

Measures text using the normalization and break rules of
[`word_wrap()`](word_wrap.md). The three width fields count display columns.
The optional hanging indent counts toward the widths of potential
continuation words and hyphenated pieces, and nonblank explicit lines
after the first. The first word or piece on the first explicit line
starts without the indent.
The line count is independent of indentation. The input remains unchanged.

| Member | Meaning |
| --- | --- |
| `longest_word` | Width required to preserve words, including applicable indentation. Visible and soft hyphens stay within the word. A soft hyphen takes zero columns here. |
| `longest_hyphenated` | Width required to preserve pieces between permitted hyphen breaks, including applicable indentation and the displayed hyphen at a soft-hyphen break. |
| `longest_line` | Width of the widest explicit line after trimming trailing spaces, including applicable indentation. |
| `line_count` | Number of explicit lines, including leading and interior blank lines. Trailing blank lines are ignored. |

No-break spaces and forced splits do not create measurement boundaries.
Commas and periods between digits do not create word or hyphenated-piece
boundaries. For example, `1,234.56` measures eight columns as one word.
For plain and styled input alike, Latin-1 `char` text and `wchar_t` text count
one column per retained code unit. The `char8_t`, `char16_t`, and `char32_t`
overloads count grapheme display widths. Both functions use the display-symbol
widths of [`display_width()`](../display_width.md) after wrapping normalization.
Explicit line breaks contribute zero columns, normalized spaces contribute
one, and discarded controls contribute none.

## Example

```cpp
const auto [word, piece, line, count] =
  tjg::measure_wrap(u8"ab\u00adcd\n東京");
// word == 4, piece == 3, line == 4, count == 2

const auto m = tjg::measure_wrap("extraordinary cat", 4);
// m.longest_word == 13, m.longest_line == 17
```

## See also

[`display_width`](../display_width.md) measures text for field padding.
The [wrapping guide](../../../styled.md#wrapping-text-into-lines) explains
how to choose a width and wrap the text.
