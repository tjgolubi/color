# [`tjg::color::word_wrap`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/styled_text.hpp#L313)

Plain-text overloads are declared in `<tjg/word_wrap.hpp>` in namespace
`tjg`. Styled
overloads are declared in [`<tjg/color/styled_text.hpp>`](index.md).
All are available through [`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
namespace tjg {

[[nodiscard]]
auto word_wrap(std::string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::string>;
[[nodiscard]]
auto word_wrap(std::wstring_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::wstring>;
[[nodiscard]]
auto word_wrap(std::u8string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u8string>;
[[nodiscard]]
auto word_wrap(std::u16string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u16string>;
[[nodiscard]]
auto word_wrap(std::u32string_view text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<std::u32string>;
template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const std::basic_string<Char>& text, std::size_t width,
               std::size_t indent = 0) -> std::vector<std::basic_string<Char>>;
template<TextCodeUnit Char>
[[nodiscard]]
auto word_wrap(const Char* text, std::size_t width, std::size_t indent = 0)
  -> std::vector<std::basic_string<Char>>;

} // tjg

namespace tjg::color {

auto word_wrap(const styled_text& text, std::size_t width, std::size_t indent = 0)
  -> std::vector<styled_text>;
auto word_wrap(const u8styled_text& text, std::size_t width, std::size_t indent = 0)
  -> std::vector<u8styled_text>;
auto word_wrap(const u16styled_text& text, std::size_t width, std::size_t indent = 0)
  -> std::vector<u16styled_text>;
auto word_wrap(const u32styled_text& text, std::size_t width, std::size_t indent = 0)
  -> std::vector<u32styled_text>;
auto word_wrap(const wstyled_text& text, std::size_t width, std::size_t indent = 0)
  -> std::vector<wstyled_text>;

} // tjg::color
```

## Description

Returns lines whose estimated display widths do not exceed `width`. Standard
strings, string views, and null-terminated pointers for `char`, `wchar_t`,
`char8_t`, `char16_t`, and `char32_t` return a vector of owning strings with
the same character type. The plain-text overloads borrow the input during
the call. For example, `tjg::word_wrap("one two", 4)` returns a
`std::vector<std::string>` containing `"one"` and `"two"`.

Styled-text input returns styled lines and preserves
nested groups, inherited styles, and absolute-style boundaries, including when
the returned lines are subsequently nested or overlaid with another style.
Both forms leave alignment to the caller and leave the input unchanged.

The first line uses the full width. Each subsequent nonblank line starts
with `indent` spaces and has `width - indent` columns available for its text.
For styled input, those spaces use the outermost style. This also applies
after explicit newlines. Blank lines remain empty, and `indent` defaults to
zero.

### Encodings and widths

For plain and styled input alike, Latin-1 `char` text and `wchar_t` text use
ASCII break rules and count one display column per retained code unit.
The `char8_t`, `char16_t`, and `char32_t` overloads keep each extended grapheme
cluster together and estimate its display width using Unicode 18.0.0 data.
For styled input, each grapheme must be wholly contained in one text span.
Malformed Unicode code units each occupy one column and are preserved.

These widths use the same display-symbol rules as
[`display_width()`](../display_width.md), with wrapping normalization applied
first. An explicit line break contributes zero columns, a normalized space
contributes one, and discarded controls contribute none.

### Display width and breaks

In Unicode text, breaks are allowed at ordinary spaces and after eligible punctuation, except opening
punctuation and characters with the Unicode `Quotation_Mark` property. This
keeps apostrophes within contractions. Eligible punctuation remains on the
preceding line with no added hyphen. These are break preferences, not a full
Unicode line-breaking implementation.

An ASCII comma or period between digits stays within the number. For
example, `1,234.56` moves intact to the next line if it fits there.
Narrow and wide text recognize ASCII digits. Explicit UTF text also
recognizes Unicode decimal digits. Oversized numbers can still be split
using the ordinary forced-break rules.

A word or punctuation-delimited portion that fits the line's content width
moves to the next line if it cannot fit the remaining space. For an oversized
portion, choose the last fitting soft-hyphen or ideographic break. A soft
hyphen (`U+00AD`) becomes an ASCII `-` only when its break is used and there
is room for the hyphen. The hyphen inherits the preceding character's style
and all enclosing groups. Breaks between adjacent characters in Unicode's
Ideographic (`ID`) line-break class add no hyphen. For example, `北京大学`
wraps at width four as `北京` and `大学`.

A no-break space (`U+00A0`) counts as one column and keeps adjacent text
together if it fits on a full line. For an oversized group, when no preferred
break fits, wrapping can break at the last no-break space that fits. The
separator is consumed and no hyphen is added. For example, `10 kg` stays on
one line at width five and wraps as `10` and `kg` at width four. If there
is no fitting break, split at the last complete display symbol that leaves
room for an ASCII `-`. Style boundaries alone do not create break opportunities.

### Whitespace and controls

Complete ESC-prefixed ANSI sequences are stripped independently from each text
span using the existing ANSI scanner. Sequences spanning spans are not
recognized. Incomplete and malformed sequences retain the scanner's existing
handling, after which the following filtering applies.

Each Unicode `White_Space` character becomes one ordinary space, except `\n`
and `U+00A0`. Newlines force line breaks, and no-break spaces retain their
original encoding. Tabs have no tab stops; consecutive whitespace is
not collapsed. A CRLF grapheme forces a line break. A standalone carriage return becomes a space.
Remaining Unicode C0/C1 controls, including NUL, BEL, ESC, and DEL, are discarded.
The code-unit overloads normalize ASCII whitespace and discard remaining ASCII controls. Units above the ASCII range are preserved.
Malformed encoded units are retained rather than interpreted as C1 controls.

Removing a control within a text span can bring malformed UTF-8 bytes
together so that they form a valid character.
For example, removing BEL from the bytes `C2 07 80` leaves `C2 80`, the
UTF-8 encoding of U+0080. Wrapping that result again removes U+0080 as a
control.

Leading and interior newlines preserve empty physical lines. Trailing spaces
are trimmed across span boundaries, and trailing blank lines are removed.
Leading indentation and interior spaces remain except at automatic wrap
boundaries, where separating whitespace is consumed. Empty or whitespace-only
sanitized input returns an empty vector.

For any valid width large enough for the text:

```text
"a\n\nb\n\n" -> {"a", "", "b"}
"\n\na\n"    -> {"", "", "a"}
"  a  b  "   -> {"  a  b"}
"\t\n \n"    -> {}
```

## Exceptions

Throws `std::invalid_argument` when `width < 4` or `indent > width - 4`, even
for empty or whitespace-only input. Validate signed widths and indents before
converting them to `std::size_t`. Allocation can throw. With exceptions
disabled, invalid widths or indents report a diagnostic and terminate the
program.

## See also

[Wrapping guide](../../../styled.md#wrapping-text-into-lines),
[WrapTable walkthrough](../../../wrap-table.md),
[`measure_wrap`](measure_wrap.md),
[`basic_styled_text`](basic_styled_text/index.md),
[`strip_ansi`](../sgr/strip_ansi.md).
