# Styled string utilities

Include [`<tjg/color/styled_text.hpp>`](index.md). These overloads are in
`tjg::color` and accept each of the five `basic_styled_text` types.

## Synopsis

In the synopsis, `Text` is `basic_styled_text<Char>`. `Unit` is `Char` for
`char` and `wchar_t`, and `std::basic_string_view<Char>` for UTF text.
Predicate overloads accept a callable taking one `Unit` and returning a
Boolean result.

```cpp
auto split(const Text& text) -> std::vector<Text>;
auto split(const Text& text, Unit delimiter) -> std::vector<Text>;
auto split(const Text& text, Predicate predicate) -> std::vector<Text>;
auto split_words(const Text& text) -> std::vector<Text>;

auto ltrim(const Text& text, Predicate predicate = whitespace) -> Text;
auto rtrim(const Text& text, Predicate predicate = whitespace) -> Text;
auto trim(const Text& text, Predicate predicate = whitespace) -> Text;

auto to_upper(const Text& text) -> Text;
auto to_lower(const Text& text) -> Text;
auto capitalize(const Text& text) -> Text;
auto compare_caseless(const Text& lhs, const Text& rhs) -> std::strong_ordering;
auto match_length(const Text& lhs, const Text& rhs, Equal equal = std::equal_to<>{})
  -> tjg::match_length_result;

auto left_justify(const Text& text, std::size_t width, Unit pad = space) -> Text;
auto right_justify(const Text& text, std::size_t width, Unit pad = space) -> Text;
auto center(const Text& text, std::size_t width, Unit pad = space) -> Text;
```

`whitespace` and `space` denote the default predicate and pad in the synopsis.

## Splitting and trimming

| Function | Result |
| --- | --- |
| `split(text)` | An owning vector of styled fields split on breakable whitespace. Empty fields are omitted. |
| `split(text, delimiter)` | Styled fields split on an exact code unit or grapheme. Empty fields are retained. |
| `split(text, predicate)` | Styled fields split where the predicate returns true. Empty fields are omitted. |
| `split_words(text)` | Styled words using the apostrophe, hyphen, and no-break-space rules of the [plain-text utilities](../../util/strutil.md). |
| `ltrim(text)`, `rtrim(text)`, `trim(text)` | An owning styled value with leading, trailing, or both sets of whitespace removed. An optional predicate selects the units to remove. |

Each result retains the outermost style and preserves the enclosing groups
of retained text. Predicates receive a code unit for narrow and wide text
or a view of a grapheme for UTF text. Grapheme boundaries respect text
spans. Words and fields can extend across styled spans.
Under the default trim predicate, U+00A0 at an edge is removed in UTF text.
Default splitting keeps it within a field.

## Casing and matching

`to_upper(text)`, `to_lower(text)`, and `capitalize(text)` return owning
styled values. Casing context and word boundaries extend across style
changes. An expansion such as `ß` to `SS` uses the style of the original
character. `capitalize()` changes the first cased character in each word.
Malformed UTF code units are copied unchanged during case conversion.

`compare_caseless(lhs, rhs)` returns the ordering of the text using the
[plain-text casing rules](../../util/strutil.md#casing-and-caseless-comparison).

`match_length(lhs, rhs)` compares units without considering their styles.
In UTF text, each grapheme is measured within its span. An optional binary
equality predicate receives the same units as a split predicate. The result
contains `count`, `lhs_offset`, and `rhs_offset`. The offsets are code-unit
positions in the two `text_view()` results.

For example, an exact match between `u8styled_text{u8"éx"}` and
`u8styled_text{u8"éy"}` reports a count of one and an offset of two in
each input. With a custom equality predicate, the two offsets can differ.

## Column alignment

`left_justify(text, width, pad)`, `right_justify(text, width, pad)`, and
`center(text, width, pad)` return an owning styled value of the same type.
They measure the original text by display columns within each span, as the
formatter does. Padding uses the outermost style, and centering places an
odd extra pad on the right.

The pad defaults to space. For UTF input, supply one well-formed grapheme
that occupies one column on its own. The pad is validated even when no
padding is required. Text that already meets the width is returned intact.
An invalid UTF pad throws `std::invalid_argument`. In a build with
exceptions disabled, the default failure policy aborts.
When a UTF fill joins an adjacent grapheme, remeasuring the result can
change its reported column count.
