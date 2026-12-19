# [`tjg::color::tagged`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/styled_text.hpp#L240)

Header: [`<tjg/color/styled_text.hpp>`](index.md), also available through
[`<tjg/color.hpp>`](../index.md).

## Synopsis

```cpp
[[nodiscard]]
auto tagged(std::string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> styled_text;

[[nodiscard]]
auto tagged(std::wstring_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> wstyled_text;

[[nodiscard]]
auto tagged(std::u8string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u8styled_text;

[[nodiscard]]
auto tagged(std::u16string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u16styled_text;

[[nodiscard]]
auto tagged(std::u32string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u32styled_text;

template<StyledChar Char>
[[nodiscard]] auto tagged(std::basic_string_view<Char> text)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> basic_styled_text<Char>;
```

## Description

Parses inline markup into styled text with the same code-unit type as the
input. Use `char` for Latin-1 markup and `char8_t` for UTF-8 markup.
The template also lets you specify the type explicitly.

Use [`tagged_writer`](../style-writers.md#tagged_writer) to generate markup
that this function can parse.

### Style tags

Tag names are lowercase and case-sensitive. Tags can nest. Each relative
tag inherits unspecified colors and combines its emphasis with the enclosing
style. Closing a tag restores the enclosing style.

| Markup                              | Effect                            |
| ----------------------------------- | --------------------------------- |
| `<bold white on dark_blue>text</>`  | Sets both colors and adds bold.   |
| `<color=cyan>text</color>`          | Sets the foreground.              |
| `<on dark_blue>text</>`             | Sets the background.              |
| `<b>text</b>`                       | Adds bold.                        |
| `<bold italic>text</>`             | Adds bold and italic.             |
| `<emphasis=bold, underline>text</>` | Combines emphasis attributes.     |
| `<absolute blue>text</>`            | Sets blue on a fresh style scope. |

Color tags accept [named RGB colors](../colors/rgb/rgb-constants.md),
`#RRGGBB` in either hex case, and `term_` names such as `term_red`.
Use `cube123` for cube coordinates `{1, 2, 3}`. Each digit can be 0 to 5.
Use `gray12` for grayscale index 12. The allowed indices are 0 to 23.
The `term_` names use [terminal palette slots](../colors/term_color.md).
Fixed Xterm RGB names use `xterm_`, as in `xterm_red`. Close shorthand color
tags with `</>`. Explicit `<color=…>` tags accept `</color>` or `</>`.

Use the names in [`emphasis`](../text_style/emphasis.md) as standalone tags,
as space-separated names in a single tag, or in an `<emphasis=…>` list
separated by `,` or `|`. The short tags `<b>`,
`<i>`, `<u>`, and `<s>` mean bold, italic, underline, and strike.
`<absolute>text</absolute>` starts from terminal defaults. The `absolute`
keyword can also appear alongside colors or emphasis.

### Shorthand and literal text

Use `*italic*`, `**bold**`, `_underline_`, or `~~strike~~` on one line.
These spans can contain nested tags. An ASCII letter or number immediately
outside a delimiter pair prevents it from matching. Explicit Unicode input also recognizes
Unicode letters, numbers, and combining marks at those boundaries. Runs
of three or more asterisks are literal. `<br>` inserts a newline.

Backticks delimit literal text. Outside those spans, a backslash can escape
a markup delimiter or another backslash. For explicit Unicode input, `\u` with four hex digits and
`\U` with eight hex digits insert Unicode scalar values. `\ ` inserts a
no-break space, and `\-` inserts a soft hyphen.

Unrecognized tags and malformed markup stay visible. The parser continues
processing valid markup inside unknown tags and treats structurally valid
unknown tags as scopes for matching closing tags. A mismatched closing tag
stays visible and leaves the active style unchanged. Unrecognized escapes
and invalid Unicode escapes are preserved.

## Return value

Styled text containing the parsed text and styles. The result remains valid
after the input string is changed or destroyed.

## Example

```cpp
#include <tjg/color.hpp>

int main() {
  using namespace tjg::color;
  tjg::println(stdout, "{}", tagged("<cyan>Build **passed**.</>"));
}
```

The sentence is cyan, and “passed” is also bold.

## See also

- [Styling prose with tags](../../../styled.md#styling-prose-with-tags)
- [Tagged demo](../../../tagged-demo.md)
- [`word_wrap`](word_wrap.md) and [`wrapped`](../wrapped.md)
