# Unicode text and display width

Use an explicitly encoded string, such as `u8"東京"`, when {color} should
measure and wrap text using Unicode rules. Use `"text"` or `L"text"` when
you want the library to handle the text as ordinary narrow or wide code units.

## Choose a character type

A code unit is one element of a string. A Unicode code point can take several
code units in UTF-8 or UTF-16. The type you pass tells {color} whether to
decode the text for layout.
See the Unicode definitions of [code unit](https://www.unicode.org/glossary/#code_unit)
and [code point](https://www.unicode.org/glossary/#code_point), and the
[UTF-8, UTF-16, and UTF-32 FAQ](https://www.unicode.org/faq/utf_bom.html).

| Literal | Code-unit type | Styled type | Layout |
| --- | --- | --- | --- |
| `"text"` | `char` | `styled_text` | One column per code unit |
| `L"text"` | `wchar_t` | `wstyled_text` | One column per code unit |
| `u8"text"` | `char8_t` | `u8styled_text` | UTF-8 grapheme widths |
| `u"text"` | `char16_t` | `u16styled_text` | UTF-16 grapheme widths |
| `U"text"` | `char32_t` | `u32styled_text` | UTF-32 grapheme widths |

A `std::string` can carry UTF-8 bytes. To measure those bytes as Unicode,
copy them to a `std::u8string` with `tjg::utf_transcode<char8_t>()` first.
Likewise, a `std::wstring` can carry UTF-16 or UTF-32. The library treats
its units individually during layout and decodes them when explicitly asked
to transcode.

Use narrow format strings and streams with `styled_text` and
`u8styled_text`. Use wide format strings and streams with `wstyled_text`,
`u16styled_text`, and `u32styled_text`. UTF-8 styled text writes UTF-8 bytes
to narrow output. UTF-16 and UTF-32 styled text write UTF-16 to 16-bit wide
output or UTF-32 to 32-bit wide output.

## Grapheme clusters and columns

A grapheme cluster is a sequence of code points that usually appears as one
character. For example, `e` followed by a combining acute accent is one
cluster and takes one display column. `界` is also one cluster, but its
estimated width is two columns. Together, `é界` uses six UTF-8 code units,
three code points, two grapheme clusters, and three display columns.

| C++ literal         | Printed text |  
| :-----------------: | :----------: |  
| `u8"e\u0301\u754c"` | `é界`        |  

{color} uses Unicode 18.0.0 grapheme boundaries. Column widths are estimates
and may differ from what a particular terminal displays. Keep each grapheme
within one styled text span so the formatter can measure it as a unit.
For the Unicode rules and width properties, see
[Grapheme Cluster Boundaries](https://www.unicode.org/reports/tr29/#Grapheme_Cluster_Boundaries)
and [East Asian Width](https://www.unicode.org/reports/tr11/).

Use `tjg::display_width(text)` for a string or string view and
`tjg::color::display_width(text)` for a styled value. A styled value's
`size()` counts its stored code units. See the
[`display_width()` reference](ref/color/display_width.md).

## Iterate over display symbols

`tjg::make_display_symbols()` from `<tjg/display_width.hpp>` returns a view.
Each symbol has a `text` view into the original text and a `columns` count.
For explicit UTF input each symbol represents one grapheme cluster. For
`char` and `wchar_t` input each symbol represents one code unit.

```cpp
#include <tjg/display_width.hpp>

#include <cassert>

int main() {
  const auto symbols = tjg::make_display_symbols(u8"e\u0301\u754c");
  auto it = symbols.begin();
  assert((*it).text == u8"e\u0301");
  assert((*it).columns == 1);
  ++it;
  assert((*it).text == u8"\u754c");
  assert((*it).columns == 2);
  ++it;
  assert(it == symbols.end());
  assert(tjg::display_width(symbols.begin(), symbols.end()) == 3);
}
```

Keep the input storage alive while using the view or any returned text
slices. To measure text that already contains SGR escapes, use
`tjg::make_display_symbols<true>(text)` to skip complete SGR sequences
between symbols.

## Convert between UTF encodings

For string input, `tjg::utf_transcode<To>()` from `<tjg/utf_transcode.hpp>`
returns an owning `std::basic_string<To>`. Its argument supplies the source code-unit
type. Inside this function, `char` and `char8_t` carry UTF-8. A 16-bit
`wchar_t` carries UTF-16, and a 32-bit `wchar_t` carries UTF-32.

```cpp
#include <tjg/utf_transcode.hpp>

#include <cassert>
#include <string>

int main() {
  const std::wstring wide = L"\u754c\U0001f600";
  const auto utf8 = tjg::utf_transcode<char8_t>(wide);
  const auto utf16 = tjg::utf_transcode<char16_t>(utf8);
  const auto bytes = tjg::utf_transcode<char>(utf8);

  assert(utf8 == u8"\u754c\U0001f600");
  assert(utf16 == u"\u754c\U0001f600");
  assert(tjg::utf_transcode<wchar_t>(utf16) == wide);
  assert(tjg::utf_transcode<char8_t>(bytes) == utf8);
}
```

Use the `std::u8string` result for Unicode-aware layout or the
`std::string` result to pass UTF-8 bytes to a narrow formatter. Conversions
between `char` and `char8_t` and copies between identical types preserve
the input units. Other conversions replace malformed input units with
U+FFFD. See the Unicode definition of the
[replacement character](https://www.unicode.org/glossary/#replacement_character)
and the [`utf_transcode()` reference](ref/color/utf_transcode.md).

To convert an entire styled value, include `<tjg/color/styled_text.hpp>`
and use [`tjg::color::utf_transcode()`](ref/color/styled_text/utf_transcode.md).
Each text span is converted independently, preserving its styles and
enclosing groups.

```cpp
const auto message = tjg::color::bold("Hello");
const auto utf8 = tjg::color::utf_transcode<char8_t>(message);
// u8styled_text containing bold u8"Hello".
```
