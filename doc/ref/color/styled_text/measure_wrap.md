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

[[nodiscard]] auto measure_wrap(std::string_view text) -> wrap_measurement;
[[nodiscard]] auto measure_wrap(std::wstring_view text) -> wrap_measurement;
[[nodiscard]] auto measure_wrap(std::u8string_view text) -> wrap_measurement;
[[nodiscard]] auto measure_wrap(std::u16string_view text) -> wrap_measurement;
[[nodiscard]] auto measure_wrap(std::u32string_view text) -> wrap_measurement;
template<TextCodeUnit Char>
[[nodiscard]]
auto measure_wrap(const std::basic_string<Char>& text) -> wrap_measurement;
template<TextCodeUnit Char>
[[nodiscard]] auto measure_wrap(const Char* text) -> wrap_measurement;

} // tjg

namespace tjg::color {

auto measure_wrap(const styled_text<>& text) -> tjg::wrap_measurement;
auto measure_wrap(const wstyled_text& text) -> tjg::wrap_measurement;
auto measure_wrap(const u8styled_text& text) -> tjg::wrap_measurement;
auto measure_wrap(const u16styled_text& text) -> tjg::wrap_measurement;
auto measure_wrap(const u32styled_text& text) -> tjg::wrap_measurement;

} // tjg::color
```

## Description

Accepts standard strings, string views, and null-terminated pointers for
`char`, `wchar_t`, `char8_t`, `char16_t`, and `char32_t`, as well as the
corresponding styled-text types. Plain-text overloads borrow the input during
the call.

Measures text using the normalization and break rules of
[`word_wrap()`](word_wrap.md). The three width fields count display columns.
Measurements exclude hanging indent. The input remains unchanged.

| Member | Meaning |
| --- | --- |
| `longest_word` | Widest span between ordinary or ideographic breaks. Visible and soft hyphens stay within the word. A soft hyphen takes zero columns here. |
| `longest_hyphenated` | Widest piece when visible and soft hyphen breaks are allowed. A break at a soft hyphen includes one column for the displayed hyphen. |
| `longest_line` | Width of the widest explicit line after trimming trailing spaces. |
| `line_count` | Number of explicit lines, including leading and interior blank lines. Trailing blank lines are ignored. |

No-break spaces and forced splits do not create measurement boundaries.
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
```

## See also

[`display_width`](../display_width.md) measures text for field padding.
The [wrapping guide](../../../styled.md#wrapping-text-into-lines) explains
how to choose a width and wrap the text.
