# [`tjg::color::basic_styled_text`](https://github.com/tjgolubi/color/blob/3e59821a9d6830001cb65930db6b7f171741291e/include/tjg/color/styled_text.hpp#L35)

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
template<StyledChar Char>
class basic_styled_text {
public:
  using char_type = Char;
  using string_type = std::basic_string<Char>;
  using view_type = std::basic_string_view<Char>;

  basic_styled_text();
  basic_styled_text(string_type text, const text_style& style = {});
  basic_styled_text(const Char* text, const text_style& style = {});
  basic_styled_text(view_type sv, const text_style& style = {});
  basic_styled_text(const basic_styled_text& other);
  basic_styled_text(basic_styled_text&& other) noexcept;
  auto operator=(const basic_styled_text& other) -> basic_styled_text&;
  auto operator=(basic_styled_text&& other) noexcept -> basic_styled_text&;

  [[nodiscard]] auto style() const noexcept -> text_style;
  auto style(text_style value) noexcept -> basic_styled_text&;
  auto overlay(text_style overrides) noexcept -> basic_styled_text&;
  auto underlay(text_style style) noexcept -> basic_styled_text&;
  [[nodiscard]] auto empty() const noexcept -> bool;
  [[nodiscard]] auto size() const noexcept -> std::size_t;
  auto text_view() const -> view_type;
  auto plain_text() const -> string_type;
  template<typename F>
  auto transform(F&& function) -> basic_styled_text&;
  template<typename F>
  void for_each(F&& function) const;
  template<typename F>
  auto transform_spans(F&& function) -> basic_styled_text&;
  template<typename F>
  void for_each_span(F&& function) const;
  auto operator+=(basic_styled_text rhs) -> basic_styled_text&;

  friend bool operator==(const basic_styled_text&, const basic_styled_text&);
  friend bool operator!=(const basic_styled_text&, const basic_styled_text&);
  friend auto operator+(basic_styled_text lhs, basic_styled_text rhs)
    -> basic_styled_text;
};
```

## Description

Owns text together with its style. Concatenation preserves the styles of the original pieces. A relative group inherits unspecified components from its enclosing style. An absolute group starts from terminal defaults. See [`styled_text`](../styled_text.md) and [`wstyled_text`](../wstyled_text.md) for the narrow and wide aliases.

<span id="text-inputs"></span>

The free styled-text helpers accept matching text inputs and styled-text values.
They copy styled lvalues and can move styled rvalues. The result owns its text.
See the [constructor page](constructor.md) for accepted constructor inputs.

Unicode specializations also support mixed-character construction, copy
initialization, and [assignment](operator-assignment.md). The destination
determines the encoding, and styled input retains its stored style tree.

The style mutators and `operator+=` return `*this`. For rendering, include [`<tjg/color.hpp>`](../../index.md). See the [structured text guide](../../../../styled.md#structured-styled-text).

## Type definitions

| Name                                 | Description                   |
| ---                                  | ---                           |
| [`styled_text`](../styled_text.md)   | `basic_styled_text<char>` for Latin-1. |
| [`wstyled_text`](../wstyled_text.md) | `basic_styled_text<wchar_t>`. |
| `u8styled_text` | `basic_styled_text<char8_t>` for UTF-8. |
| `u16styled_text` | `basic_styled_text<char16_t>` for UTF-16. |
| `u32styled_text` | `basic_styled_text<char32_t>` for UTF-32. |

## Template parameters

| Parameter | Description                                                               |
| ---       | ---                                                                       |
| `Char`    | Stored code-unit type. `StyledChar` accepts `char`, `wchar_t`, `char8_t`, `char16_t`, and `char32_t`. |

## Nested types

| Name          | Definition                      |
| ---           | ---                             |
| `char_type`   | `Char`.                         |
| `string_type` | `std::basic_string<Char>`.      |
| `view_type`   | `std::basic_string_view<Char>`. |

## Member functions

| Name                                            | Description                                                                         |
| ---                                             | ---                                                                                 |
| [`basic_styled_text`](constructor.md)           | Constructs the value; see the constructor overloads.                                |
| [`operator=`](operator-assignment.md)           | Replaces the value by copying or moving from the source.                            |
| [`style`](style.md)                             | Reads or replaces the outermost style.                                              |
| [`overlay`](overlay.md)                         | Applies enclosing overrides throughout relative groups in place. |
| [`underlay`](underlay.md)                       | Applies enclosing defaults to a relative outermost group in place. |
| [`empty`](empty.md)                             | Returns true if the value contains no text.                                         |
| [`size`](size.md)                               | Counts the stored text code units across all groups.                                |
| [`text_view`](text_view.md)                     | Views the text in order, caching the joined text lazily.                            |
| [`plain_text`](plain_text.md)                   | Returns an independent string containing the text in order.                         |
| [`transform`](transform.md)                     | Replaces text in place with a callable while preserving styles.                    |
| [`for_each`](for-each.md)                       | Visits each text unit with a read-only callback.                                     |
| [`transform_spans`](transform-spans.md)          | Replaces complete text spans while preserving their styles.                         |
| [`for_each_span`](for-each-span.md)              | Visits complete text spans with a read-only callback.                                |
| [`operator+=`](operator-addition-assignment.md) | Appends `rhs`, preserving the styles of the original pieces, and returns `*this`.   |

## Non-member functions

The emphasis helpers apply to a relative outermost style. An absolute
outermost style stays unchanged.

| Name                                        | Description                                                             |
| ---                                         | ---                                                                     |
| [`tagged`](../tagged.md)                     | Creates styled text from inline markup.                                 |
| [`operator==`](operator-equal.md)           | Compares text and effective styles independently of grouping.                     |
| [`operator!=`](operator-not-equal.md)       | Returns the negation of `operator==`.                                   |
| [`equal_with_outer_style`](operator-equal.md#compare-the-outermost-style) | Also compares the outermost style used for padding. |
| [`strictly_equal`](operator-equal.md#compare-the-tree) | Compares stored styles, text, and grouping at every level. |
| [`operator+`](operator-addition.md)         | Returns the concatenated value, preserving the styles of both operands. |
| [`overlay`](../overlay.md)                  | Applies specified colors and emphasis throughout relative groups.       |
| [`underlay`](../underlay.md)                | Supplies enclosing defaults for a relative outermost group.            |
| [`absolute`](../absolute.md)                | Makes the outermost style absolute.                                     |
| [`bold`](../bold.md)                        | Applies increased intensity.                                            |
| [`faint`](../faint.md)                      | Applies decreased intensity.                                            |
| [`italic`](../italic.md)                    | Applies italic text.                                                    |
| [`underline`](../underline.md)              | Applies underlining.                                                    |
| [`blink`](../blink.md)                      | Applies blinking.                                                       |
| [`reverse`](../reverse.md)                  | Reverses foreground and background.                                     |
| [`conceal`](../conceal.md)                  | Applies concealment.                                                    |
| [`strike`](../strike.md)                    | Applies crossed-out text.                                               |
| [`strip_ansi`](../../sgr/strip_ansi.md)     | Removes escape sequences while preserving styles and grouping.          |
| [`display_width`](../../display_width.md) | Measures columns for field padding.                                    |
| [`utf_transcode`](../utf_transcode.md)       | Converts the text encoding while preserving styles and grouping.       |
| [`measure_wrap`](../measure_wrap.md)      | Measures explicit lines and wrap opportunities.                        |
| [`word_wrap`](../word_wrap.md)              | Wraps text into lines by display width while preserving styles.         |
| [Styled string utilities](../string-utilities.md) | Split, trim, compare, change case, or align styled values.              |
| [`wrapped`](../../wrapped.md)               | Formats or inserts wrapped styled text.                                 |
| [`operator<<`](../../operator-insertion.md) | Writes styled text to an output stream.                                 |

## Example

Both calls print “Build passed” in green, with “passed” in bold. The dark gray
background continues across the whole line. After “passed”, the job count
uses the silver foreground from the outer style.

```cpp
#include <tjg/color.hpp>

int main() {
  using namespace tjg::color;

  auto default_style = fg(rgb::silver).bg(rgb::dark_gray);

  auto message1 = underlay(fg(rgb::green), "Build " + bold("passed"))
                + " (9 jobs on 3 platforms)";
  tjg::println(default_style, "{}", message1);

  auto message2 = tagged("<green>Build **passed**</> (9 jobs on 3 platforms)");
  tjg::println(default_style, "{}", message2);
} // main
```

Expected output

<pre class="color-output"><span style="color: #C0C0C0; background-color: #404040"><span style="color: #008000">Build <strong>passed</strong></span> (9 jobs on 3 platforms)</span>
<span style="color: #C0C0C0; background-color: #404040"><span style="color: #008000">Build <strong>passed</strong></span> (9 jobs on 3 platforms)</span></pre>
