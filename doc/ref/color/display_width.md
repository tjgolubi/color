# [`tjg::display_width`](https://github.com/tjgolubi/color/blob/d85616e0d1341050c8a8388817fcd0a11e9d6cdd/include/tjg/display_width.hpp#L194)

The plain-text overloads are declared in `<tjg/display_width.hpp>` in
namespace `tjg`.
The [`tjg::color::display_width` overload](https://github.com/tjgolubi/color/blob/d85616e0d1341050c8a8388817fcd0a11e9d6cdd/include/tjg/color/styled_text.hpp#L195)
is declared in [`<tjg/color/styled_text.hpp>`](styled_text/index.md).
Both are available through [`<tjg/color.hpp>`](index.md).

## Synopsis

```cpp
namespace tjg {

template<TextCodeUnit Char>
constexpr auto display_width(display_symbol<Char> symbol) noexcept
  -> std::size_t;

template<CharType Char>
constexpr auto display_width(const Char* first, const Char* last) noexcept
  -> std::size_t;

template<std::input_iterator Iter, std::sentinel_for<Iter> Sentinel>
  requires requires(Iter it) { display_width(*it); }
constexpr auto display_width(Iter first, Sentinel last) -> std::size_t;

template<TextCodeUnit Char, typename Traits>
constexpr auto display_width(std::basic_string_view<Char, Traits> text)
  noexcept -> std::size_t;

template<TextCodeUnit Char, typename Traits, typename Allocator>
constexpr auto display_width(
  const std::basic_string<Char, Traits, Allocator>& text)
  noexcept -> std::size_t;

template<TextCodeUnit Char>
constexpr auto display_width(const Char* text) noexcept -> std::size_t;

} // tjg

namespace tjg::color {

template<StyledChar Char>
auto display_width(const basic_styled_text<Char>& text) noexcept -> std::size_t;

} // tjg::color
```

## Description

Returns the estimated number of display columns. For Latin-1 `char` text and
`wchar_t` text, each code unit counts as one column. Strings and string views
of those types use their stored size. For `char8_t`, `char16_t`, and
`char32_t`, the function sums the widths of the Unicode grapheme clusters.

Strings and string views measure their entire range, including any embedded
NULs. The pointer overload requires a NUL-terminated string. Use this
function on text before adding terminal escapes. To measure a raw string
that contains SGR escapes, make a `tjg::make_display_symbols<true>(text)` view
and pass its iterator pair to `display_width()`.

A single display symbol returns its stored column width. The iterator-pair
overload sums symbol widths over the range. A pair of `char` or `wchar_t`
pointers returns the number of code units in the range.

For styled text, the function sums the widths of the individual text
fragments, as the formatter does for field padding. It reads the fragments
directly without creating a plain-text copy.

## Example

```cpp
using tjg::display_width;
using tjg::color::u8styled_text;

auto columns = display_width(u8"東京 NAS");                // 8
auto cell_columns = display_width(u8styled_text{u8"東京"}); // 4
```

## See also

[`measure_wrap`](styled_text/measure_wrap.md) measures explicit lines and
wrap opportunities. The [measurement guide](../../styled.md#measuring-display-width)
shows how to use a width for field padding.
