# Plain-text string utilities

Include `<tjg/strutil.hpp>`. The functions are in namespace `tjg`.
See [styled string utilities](../color/styled_text/string-utilities.md) for
the overloads that operate on styled text.

Latin-1 `char` text and `wchar_t` text use code units and ASCII classification.
Code units above ASCII are printable and graphical. The UTF-8, UTF-16, and
UTF-32 overloads work with extended grapheme clusters. A malformed UTF code
unit forms its own unit and fails the classification predicates.

## Synopsis

For this summary, `text` is a string, a string view, or a null-terminated
literal. Each string or view result uses the input's code-unit type.

| Operation | Result |
| --- | --- |
| `is_printable(unit)`, `is_graph(unit)`, `is_whitespace(unit)`, `is_punct(unit)` | `bool` |
| `split(text)`, `split_words(text)` | Vector of borrowed string views |
| `ltrim(text)`, `rtrim(text)`, `trim(text)` | Borrowed string view |
| `match_length(lhs, rhs)` | `tjg::match_length_result` |
| `to_upper(text)`, `to_lower(text)`, `capitalize(text)` | Owning string |
| `compare_caseless(lhs, rhs)` | `std::strong_ordering` |
| `left_justify(text, width)`, `right_justify(text, width)`, `center(text, width)` | Owning string |

## Classification

| Function | Meaning |
| --- | --- |
| `is_printable(unit)` | Accepts printable text, including ordinary spaces. |
| `is_graph(unit)` | Accepts graphical text, including standalone combining marks. |
| `is_whitespace(unit)` | For Unicode, every scalar in the cluster must have the Unicode `White_Space` property. This includes CRLF and U+00A0. |
| `is_punct(unit)` | Uses ASCII punctuation for code units and the Unicode punctuation category of the first scalar for UTF clusters. |

Pass one `char` or `wchar_t`, or a string view, string, or literal containing
exactly one UTF grapheme.

## Splitting and trimming

`split`, `split_words`, `ltrim`, `rtrim`, and `trim` return views into
the input. Keep its storage alive while using the returned views.

- `split(text)` splits on whitespace and omits empty fields. U+00A0 stays
  in the field for UTF input.
- `split(text, delimiter)` matches an exact code unit or UTF grapheme and
  keeps empty fields, including trailing ones.
- `split(text, predicate)` omits empty fields. The predicate receives one
  code unit or a view of one grapheme, and returns true at a delimiter.
- `split_words(text)` also splits on punctuation and controls. It keeps an
  apostrophe next to a letter and a hyphen between letters. For UTF text,
  this applies to U+2019 as well as ASCII apostrophe, and U+2010 and U+2011
  as well as ASCII hyphen.
- `ltrim(text)`, `rtrim(text)`, and `trim(text)` remove whitespace from the
  corresponding edges, including U+00A0 for UTF input. Each accepts an
  optional predicate with the same argument type as the split predicate.

## Prefix matching

`match_length(lhs, rhs)` compares units for exact equality. Pass a binary
predicate as the third argument to supply another equality rule. The result
contains `count`, `lhs_offset`, and `rhs_offset`. The offsets are code-unit
positions suitable for `substr()` even when matched graphemes consume
different numbers of code units.

## Casing and caseless comparison

| Function | Meaning |
| --- | --- |
| `to_upper(text)` | Applies default uppercase mapping. |
| `to_lower(text)` | Applies default lowercase mapping, including Greek final sigma. |
| `capitalize(text)` | Uses the boundaries of `split_words()`, titlecases the first cased character of each word, and preserves the rest. For example, `iPhone` becomes `IPhone`. |
| `compare_caseless(lhs, rhs)` | Returns a `std::strong_ordering` after folding. |

Casing returns an owning string in the input's character type. For `char`
and `wchar_t`, case operations use ASCII rules and preserve higher code
units. `to_upper()`, `to_lower()`, and `compare_caseless()` also accept
individual narrow or wide code units. These overloads and their ASCII
string counterparts support constant evaluation.

UTF casing uses the locale-independent Unicode 18.0.0 mappings. It can
expand a character, such as uppercase `ß` becoming `SS`, and it preserves
malformed units unchanged. UTF caseless comparison uses canonical
decomposition, full default case folding, and canonical decomposition again.
It compares lexicographically in that form. For example, `Straße` compares
equal to `STRASSE`, and `é` compares equal to `e` plus a combining acute
accent. Malformed units compare by their original code-unit values and sort
after valid Unicode scalars.

## Column alignment

`left_justify(text, width, pad)`, `right_justify(text, width, pad)`, and
`center(text, width, pad)` return an owning string of the input's character
type. They use [display width](../color/display_width.md) for single-line
text and leave text at or above the requested width intact. An odd centering
column goes on the right.

The pad defaults to space. Supply one code unit for `char` or `wchar_t` or
a view of one well-formed, one-column grapheme for UTF text. Invalid UTF
padding is rejected even if no padding is needed. It throws
`std::invalid_argument` or aborts in a build without exceptions.

Unicode pad width is measured before concatenation. If a pad joins an
adjacent grapheme in the result, remeasuring the result can give a different
column count.

```cpp
auto fields = tjg::split("one,,three", ',');
auto title = tjg::center(u8"東京", 7, u8"·");  // u8"·東京··"
```
