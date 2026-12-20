# Styled Arguments

## Structured styled text

Use `styled_text` to concatenate text with independently styled parts and
arrange it into nested groups. Grouping works like parentheses: a style applied
to a group provides the surrounding style for its contents. Include
`<tjg/color/styled_text.hpp>` to create and combine text that keeps its own
contents. Include `<tjg/color.hpp>` to use it with `std::format`,
`std::format_to`, or [`tjg::println()`](print.md). Use `{:?}` to
inspect the text and its
groups.

Styled text keeps its own text, so the original strings need not remain alive.
Copies can be styled and regrouped independently; their unchanged text is
shared. Moves leave the source empty and unstyled.

The `styled_text` alias represents Latin-1 text. The aliases `wstyled_text`,
`u8styled_text`, `u16styled_text`, and `u32styled_text` represent the other
four character types. Use `basic_styled_text` to deduce the character type
from the supplied text.

```cpp
using namespace tjg::color;

styled_text empty;                       // Latin-1
styled_text narrow{"Hello"};             // Latin-1
basic_styled_text utf8{u8"東京"};         // UTF-8
basic_styled_text utf16{u"東京"};          // UTF-16
u32styled_text utf32 = utf8;              // UTF-32
```

You can also construct `styled_text` from a string view. The
[constructor](ref/color/styled_text/basic_styled_text/constructor.md) copies
the characters in the view, including any embedded nulls.

Unicode styled text can be constructed or assigned from text in any of
the five encodings. The destination determines the character type and
conversion of a styled value preserves its styles and groups.

```cpp
using namespace tjg::color;

u8styled_text a{u"東京", bold()};
u16styled_text b = a;
u32styled_text c;
c = b;
c = "Caf\xe9";
```

Use explicit transcoding for a Unicode source and Latin-1 destination.

### Concatenation preserves each part's style

Both `+` and `+=` concatenate complete styled spans. `+` returns a new value;
`+=` appends to the value on its left. Neither operation extends an existing
span's style over the text added after it, even if that span contains several
styled parts.

```cpp
using namespace tjg::color;
auto red_text = underlay(fg(rgb::red),
    "red text with " + bold("nested bold") + " still red");
auto line = styled_text{"plain | "} + red_text + " | plain again";
tjg::println(stdout, "{}", line);
```

Expected output (followed by a newline):

<pre class="color-output">plain | <span style="color: #FF0000">red text with <strong>nested bold</strong> still red</span> | plain again</pre>

Only the middle phrase is red, and only `nested bold` is also bold. The prefix
and suffix use terminal defaults. The same boundary is preserved when appending
in place:

```cpp
auto extended = red_text;
extended += " | plain again";
```

The appended text is outside the red span. A plain string has no style of its
own; it inherits a surrounding group style only when you apply one to the
combined text. Empty text adds nothing.

When the left operand of `+` or `+=` uses a Unicode character type, the right
operand can use any of the five character types. The result retains the
left operand's encoding. Styled operands retain their styles and groups
during transcoding.

```cpp
auto line = bold(u8"Status: ");
line += underline(u"東京");
tjg::append(line, " Caf\xe9");
```

Here `line` remains a `u8styled_text`. A Latin-1 left operand requires
explicit conversion of Unicode text before concatenation.
[`tjg::append()`](ref/util/append.md) accepts a mutable styled-text or
ordinary string destination and returns a reference to it.

### Use `underlay` to supply group defaults

Concatenate the parts first, then use `underlay(style, text)` to supply
defaults for the combined text. Existing foreground and background colors are
preserved. The supplied colors fill unspecified channels in the outermost
style. During formatting, each relative part inherits colors it does not
specify; explicit colors within the group take precedence. Emphasis attributes
are combined.

```cpp
using namespace tjg::color;
auto words =       styled_text{"red",   fg(rgb::red)}
           + " " + styled_text{"green", fg(rgb::green)}
           + " " + styled_text{"blue",  fg(rgb::blue)};
auto defaults = fg(rgb::black).bg(rgb::light_gray);
auto group = underlay(defaults, words);
tjg::println(stdout, "{}", group);
```

Expected output (followed by a newline):

<pre class="color-output"><span style="color: #000000; background-color: #C0C0C0"><span style="color: #FF0000">red</span> <span style="color: #008000">green</span> <span style="color: #0000FF">blue</span></span></pre>

Each word keeps its foreground color. The spaces use the black default
foreground, and the light-gray background covers the whole group.

The free function returns an independent styled-text value; named inputs are
copied and rvalues can be moved. The member updates the value in place:

```cpp
words.underlay(defaults);
```

Underlay applies enclosing defaults to a relative outermost style. Formatting
carries those defaults to relative text and nested groups without changing their
stored styles. An absolute outermost style stays unchanged when underlaid.

### Use `overlay` for explicit overrides

`overlay(overrides, text)` replaces the specified colors throughout the text
and its nested groups, combining emphasis attributes. It skips existing absolute
groups and everything inside them. Use it when the supplied colors should
replace explicit choices:

```cpp
using namespace tjg::color;
auto all_red = overlay(fg(rgb::red), words);
tjg::println(stdout, "{}", all_red);
```

Expected output (followed by a newline):

<pre class="color-output"><span style="color: #FF0000; background-color: #C0C0C0">red green blue</span></pre>

Here `words` has the defaults added by the preceding member call. All relative
parts become red, and the gray background remains. `words` itself is unchanged.
The member `words.overlay(overrides)` applies the same overrides throughout the
group in place. Unlike `underlay`, overlay changes styles stored within nested
groups. Neither operation changes how formatting combines enclosing and inner
styles.

To overlay only the outermost style, use the style getter and setter:

```cpp
words.style(words.style().overlay(fg(rgb::red)));
```

That changes the outermost foreground; the words' explicit foregrounds still
take precedence during formatting. Appending text with `+` or `+=` adds a
separate span. Concatenate before underlaying defaults or applying overrides if
the new text should be included.

### Absolute spans ignore the surrounding style

Use `absolute(text)` to make a span independent of its enclosing style. It
preserves the span's colors, emphasis, and nested groups, and makes the span as
a whole absolute. Like `overlay`, it returns an independent styled-text value:
named inputs are copied and temporaries can be moved. Narrow and wide strings
are also accepted. For a style value, `absolute(style)` returns an absolute
copy of that style.

An absolute style describes the complete appearance of its span. Missing
foreground and background colors mean terminal defaults, and absent emphasis
means off. Text and nested groups inside an absolute group can inherit from
that group as usual. Enclosing overlays skip the absolute group and everything
inside it. An underlay leaves an absolute outermost group unchanged. The
styled-text emphasis helpers, such as `bold(text)`, also use underlay and leave
an absolute outermost style unchanged. To edit that style directly, get a copy
with `text.style()`, edit it with setters, and assign it with `text.style(value)`.
After the absolute span, the surrounding appearance resumes.

On entry to an absolute group, the formatter emits an SGR reset and applies the
group's style before formatting its contents. This can emit SGR even when the
remaining precision clips all of the group's text. An absolute text span with
no nested groups resets when it writes text or padding. These resets occur even
when the terminal already has the same attributes. Relative text and nested
groups inherit the group's style, and an absolute group nested within it
establishes its own reset boundary.

```cpp
using namespace tjg::color;
auto underline_only = absolute(underline("underline only"));
auto sentence = styled_text{"before "} + underline_only + " after";
auto decorated = strike(underlay(bg(rgb::gray), sentence));
tjg::println(stdout, "{}", decorated);
```

Expected output (followed by a newline):

<pre class="color-output"><span style="background-color: #808080; text-decoration: line-through">before </span><span style="text-decoration: underline">underline only</span><span style="background-color: #808080; text-decoration: line-through"> after</span></pre>

`before ` and ` after` have a gray background and strikethrough. The absolute
span is underlined, without strikethrough or the gray background. The text after
it resumes both surrounding properties.

The [StyledTextDemo walkthrough](styled-text-demo.md) compares `underlay()`
and `overlay()` on the same line, including an absolute span.

### Formatting and plain text

Formatting leaves the value unchanged. Relative styled text inherits the
active writer's enclosing colors and emphasis. After the complete replacement
field, the enclosing style is restored. The initial style uses terminal
defaults. See [Text style rendering](index.md#TextStyleRendering) for nested
formatting and [Concurrent output](print.md#concurrent-output) for locking.

The writer tracks the last applied style separately from each enclosing group
style. Immediately before writing a text span or its padding, it emits any
transition needed for that span. Successive spans transition directly between
styles. At field completion, it restores the enclosing style.

```cpp
using namespace tjg::color;
tjg::print(underline(), "The result is {} after rounding.",
                    styled_text{"42", fg(term_color::bright_red)});
```

Expected output (without a trailing newline):

<pre class="color-output"><span style="text-decoration: underline">The result is <span style="color: #FF0000">42</span> after rounding.</span></pre>

The whole sentence is underlined, and `42` is also bright red. An absolute
group temporarily replaces the enclosing style, then restores it on completion.

Styled text accepts ordinary string fill, alignment (`<`, `>`, `^`), width, and
precision, with optional `s` presentation. Width and precision may also be
dynamic arguments. To inspect the text and its groups, use the separate `?`
presentation described below.

```cpp
using namespace tjg::color;
tjg::println(stdout, "{:*>13.9}", bold("hello " + styled_text{"world", fg(rgb::blue)}));
// Four '*' characters followed by "hello wor", all bold; "wor" is blue.
```

Expected output (followed by a newline):

<pre class="color-output"><span style="font-weight: bold">&#42;&#42;&#42;&#42;hello <span style="color: #0000FF">wor</span></span></pre>

One precision limit applies across the complete styled text. If the next
character does not fit, formatting stops adding text. Width sets a minimum for
the displayed field after truncation. Padding uses the outermost style,
including for empty text or precision zero. Styles within the group apply to
their own text. After any right padding, the formatter restores the enclosing
shared style directly from the last emitted style.

Use [`text_view()`](ref/color/styled_text/basic_styled_text/text_view.md)
to inspect the stored text while the styled value is alive. For a group, the
first call joins the text into a contiguous buffer and may allocate. Later
calls reuse the buffer. Style changes preserve the view. Destruction, moving
from the value, assignment, or a change to the text can invalidate it.

Use [`plain_text()`](ref/color/styled_text/basic_styled_text/plain_text.md)
when you need an independent string:

```cpp
auto view = line.text_view();   // Borrows the stored text from line.
auto plain = line.plain_text(); // Owns a copy with the same contents.
```

Both return the text in order without applying styles. They preserve braces,
embedded nulls, and raw terminal escapes. Raw escapes are not interpreted or
removed and can interfere
with the expected appearance. Express styling through the API when composing
styled text. Terminal support and themes can affect the displayed appearance.

Use a narrow standard format string for `styled_text` and `u8styled_text`. Use a wide
format string for `wstyled_text`, `u16styled_text`, and `u32styled_text`.
The same composition and grouping rules apply to all five types.

```cpp
using namespace tjg::color;

auto caption = bold(u"東京");
auto wide = std::format(L"{}", caption);
auto utf8 = tjg::color::utf_transcode<char8_t>(caption);
```

Formatting produces rendered output as a `std::string` or `std::wstring`.
Passing a styled value directly to
[`tjg::color::utf_transcode()`](ref/color/styled_text/utf_transcode.md) returns
styled text in the requested encoding, with its styles and groups preserved.
Here `utf8` is a `u8styled_text` containing the bold caption.
To convert only the underlying text, use `text_view()` or `plain_text()` with
[`tjg::utf_transcode()`](ref/color/utf_transcode.md). When converting wide text,
both functions interpret it as UTF-16 or UTF-32 according to the width of
`wchar_t`.

### Comparing styled text

`operator==` compares the text and its effective styles regardless of
grouping. Use
[`equal_with_outer_style()`](ref/color/styled_text/basic_styled_text/operator-equal.md#compare-the-outermost-style)
when you also need the outermost style to match. Formatting uses that style
for any padding it adds. Use
[`strictly_equal()`](ref/color/styled_text/basic_styled_text/operator-equal.md#compare-the-tree)
when the groups and their stored styles must match at every level.

### Measuring text width

See the [Unicode guide](unicode.md) for character types, grapheme iteration,
and conversions between Latin-1 and UTF encodings.

Use `styled_text` for Latin-1 text. Both `styled_text` and `wstyled_text`
count one column per code unit and pass their text units through unchanged.
Use `u8styled_text`, `u16styled_text`,
or `u32styled_text` to measure UTF-8, UTF-16, or UTF-32 by grapheme.
`u8styled_text` writes UTF-8 to narrow output. The UTF-16 and UTF-32 types
write to wide output, emitting UTF-16 for 16-bit `wchar_t` and UTF-32 for
32-bit `wchar_t`. Malformed input units become U+FFFD during wide output.

Grapheme boundaries use Unicode 18.0.0. The terminal width estimate generally
uses the first code point of each grapheme, so `Café` occupies four columns,
`界` two, and `π̂` one. Malformed Unicode code units count as one column each.
Every grapheme must be wholly contained in a single styled leaf.

Generated SGR sequences take no columns. Leaf text should contain only the
text to render. For raw text, `tjg::make_display_symbols<true>(text)` returns a
view that skips complete SGR sequences between symbols. The factory deduces the
character type from the input.

### Measuring display width

Use `tjg::display_width(text)` for strings and string views, and
`tjg::color::display_width(text)` for styled text
for field padding. It counts one column per code unit for `char` and
`wchar_t` and measures grapheme columns for UTF-8, UTF-16, and UTF-32.
For styled text, it measures each fragment separately, as the formatter does.

For example, `tjg::display_width(u8"東京 NAS")` returns 8 columns. To center
a styled cell for stream insertion, use `tjg::color::center()`, as shown in
the [table walkthrough](table-demo.md#center-a-cell-with-stream-insertion).
See the [`display_width` reference](ref/color/display_width.md).

### Editing and aligning plain text

Include `<tjg/strutil.hpp>` for the plain-text functions in `tjg`. Use them
to split a line into fields, trim each field, and align a label by display
columns.

```cpp
#include <tjg/strutil.hpp>

const auto fields = tjg::split(u8"  東京 , ready", u8",");
const auto label = tjg::center(tjg::trim(fields.front()), 8);
// label contains u8"  東京  ".
```

Splitting and trimming return views, so keep the input storage alive while
using them. Justification and case conversion return owning strings.
Plain `char` and `wchar_t` use code-unit widths and ASCII classification
and casing. The explicitly encoded UTF types use Unicode grapheme widths
and Unicode case mappings.
See the [plain-text string utilities](ref/util/strutil.md) for all operations.

### Editing and aligning styled text

Use `trim()` to remove surrounding whitespace while keeping the styles
on the remaining text. To build a table cell, pass the result to
`left_justify()`, `right_justify()`, or `center()` with a column width.

```cpp
namespace clr = tjg::color;
using namespace tjg::color;
auto label = styled_text{"  "} + styled_text{"Ready", bold()}
           + styled_text{"  "};
label.style(bg(term_color::blue));
const auto cell = center(trim(label), 12);
tjg::println("{}", cell);
```

The blue background fills the 12-column cell, including the padding.
Only `Ready` is bold. You can compose or restyle `cell` before printing.
If the label already fills the requested width, justification keeps all
its text.

`split_words()` lets you work with individual words while keeping their
styles. A word can cross a style change, so `don't` stays together when
`don` is bold and `'t` is underlined.

```cpp
const auto message = styled_text{"don", bold()}
                   + styled_text{"'t", underline()} + " stop";
for (const auto& word : split_words(capitalize(message)))
  tjg::println("{}", word);
// Don't
// Stop
```

See the [styled string utilities](ref/color/styled_text/string-utilities.md)
for the complete set of operations, including case conversion and matching.
Use [`size()`](ref/color/styled_text/basic_styled_text/size.md) for the
stored code-unit count and `display_width()` for columns.

### Visiting and replacing text units

Use [`for_each()`](ref/color/styled_text/basic_styled_text/for-each.md) for
a read-only pass in text order. The callback returns `void` and can collect
results in captured state. Use
[`transform()`](ref/color/styled_text/basic_styled_text/transform.md) when the
callback should return replacement text. Replacements keep their source style.

```cpp
using namespace tjg::color;
auto status = styled_text{"re", bold()} + styled_text{"ady", underline()};
auto letters = std::size_t{0};
status.for_each([&](char c) {
  if (!tjg::is_whitespace(c)) ++letters;
});
status.transform([](char c) { return tjg::to_upper(c); });
// letters == 5. The text is "READY", with "RE" bold and "ADY" underlined.
```

These callbacks receive one code unit for `char` or `wchar_t`, or a read-only
grapheme view for the explicit UTF types. Both also accept a second,
read-only `const text_style&` argument describing the effective style of the
source span. Each grapheme cluster must fit within one styled text span.
For searching, lookahead, or custom traversal,
take a [`text_view()`](ref/color/styled_text/basic_styled_text/text_view.md).
It lets you search the contiguous text across style changes.

### Visiting and replacing text spans

Use [`for_each_span()`](ref/color/styled_text/basic_styled_text/for-each-span.md)
to inspect each complete text span in order, or
[`transform_spans()`](ref/color/styled_text/basic_styled_text/transform-spans.md)
to replace its text. Both callbacks receive a read-only string view of the
span, for all five character types. Replacements retain their source styles.
Returning empty text removes the span.

```cpp
using namespace tjg::color;
auto status = bold(" Ready ") + underline(" set ");
status.transform_spans([](std::string_view span) {
  return tjg::trim(span);
});
// The text is "Readyset", with "Ready" bold and "set" underlined.
```

Both functions also accept a callback with a second, read-only
`const text_style&` argument. It describes the span's effective style within
the styled text, including enclosing styles and absolute boundaries.

```cpp
status.transform_spans([](std::string_view span, const text_style& style) {
  return style.is_bold() ? tjg::to_upper(span) : std::string{span};
});
// The text is "READYset", with the same styles.
```

### Wrapping text into lines

Use `tjg::measure_wrap(text)` for plain text or
`tjg::color::measure_wrap(text)` for styled text before choosing a width.
Both support UTF-8, UTF-16, and UTF-32.
It returns `longest_word`,
`longest_hyphenated`, `longest_line`, and `line_count`. The first measures
words intact. The second measures the widest piece with hyphen breaks allowed.
In `longest_hyphenated`, breaking at a soft hyphen adds one column for the
visible hyphen. `longest_line` and `line_count` measure explicit lines.
Pass a second argument, such as `measure_wrap(text, 4)`, to include
hanging indentation in the applicable widths. Trailing whitespace and
blank lines at the end are ignored. Once you choose
a width, `word_wrap()` returns the actual lines at that width. See the
[`measure_wrap` reference](ref/color/styled_text/measure_wrap.md) for the
four measurements and their units.

Use `tjg::word_wrap(text, width)` for plain text. It returns strings of the
corresponding character type. Use `tjg::color::word_wrap(text, width)` to
return styled lines and preserve styles and nested groups.
Pass a `std::size_t` width of at least 4 columns. The returned lines have no
padding, so your table or output code chooses how to align them.

Pass a third argument to reserve a hanging indent. `word_wrap(text, 40, 2)`
uses all 40 columns on the first line and adds two leading spaces to each
subsequent nonblank line. Those lines have 38 columns for text, including
after explicit newlines. The remaining width must be at least four columns.

```cpp
using namespace tjg::color;
auto message = bold(styled_text{"Build completed; "}
                  + styled_text{"all checks passed", fg(term_color::green)});
for (const auto& line : word_wrap(message, 20))
  tjg::println(stdout, "{}", line);
// Build completed; all
// checks passed
```

Words that fit the column move intact to the next line. To mark a preferred
break in a longer word, insert a soft hyphen (`U+00AD`). It becomes a visible
hyphen only when used as a break. Breaks between adjacent ideographic
characters in an oversized run add no hyphen. Other oversized words can split
with a hyphen that inherits the preceding character's style.

Breaks can also follow punctuation, except opening punctuation and quotation
marks, including apostrophes. Punctuation stays on the preceding line.
Commas and periods between digits stay inside the number, so a value such
as `1,234.56` moves intact if it fits on the next line.

Newlines force line breaks. A no-break space (`U+00A0`) takes one column and
keeps adjacent text together if it fits on a full line. In an oversized group,
wrapping can break at a no-break space when no preferred break fits. That
space is consumed and no hyphen is added.

Other Unicode whitespace becomes ordinary spaces, one space per character.
Leading and interior spaces are preserved, except
separating spaces at automatic wrap boundaries. Trailing spaces and trailing
blank lines are removed. Empty or whitespace-only input returns no lines.
Raw ANSI sequences are stripped independently from each text span; remaining
non-whitespace C0/C1 controls are discarded.

Both functions use the same display-width rules for plain and styled text.
With `char` and `wchar_t`, each code unit left after normalization occupies
one column. These types use ASCII whitespace, punctuation, and control rules,
and treat units above the ASCII range as ordinary text. With `char8_t`,
`char16_t`, and `char32_t`, wrapping keeps grapheme clusters together and
counts each cluster's display width. Use an explicitly encoded UTF type for
Unicode column widths, such as `tjg::word_wrap(u8"東京 大阪", 4)`.
See the [`word_wrap` reference](ref/color/styled_text/word_wrap.md) for the
complete rules, including blank lines and invalid widths.

The [WrapTable walkthrough](wrap-table.md) shows how to use these lines in
your own table, with styled cells, column alignment, and Unicode borders.

Use [`wrapped()`](ref/color/wrapped.md) to write the lines as one argument.
The format field sets the wrap width. Use `{}` for 80 display columns or pass
a dynamic field width. Format precision sets the hanging indent. Use `<`,
`^`, or `>` to align each line within the area available for text after any
indent. In a stream, set the width with `std::setw()`.

```cpp
tjg::print(stdout, "{:{}}", wrapped(message), column_width);
std::cout << std::setw(20) << wrapped(message);
```

```cpp
auto item = styled_text{"- Build finished with warnings."};
tjg::println(stdout, "{:20.2}", wrapped(item));
// - Build finished
//   with warnings.
```

`wrapped()` writes newlines between the lines. Use `tjg::println()` or insert
`'\n'` yourself when you want a final newline.

### Tables

Pass a two-dimensional array of styled cells to [`table()`](ref/color/table.md).
The `=` flag draws a double rule under the headings. Here `>3` right-aligns
the ID, `^` centers the team name, and `<0.2` gives the task an automatic
width and a two-column hanging indent.

```cpp
using namespace tjg::color;
const u8styled_text tasks[][3] = {
  {bold("ID"), bold("Team"), bold("Task")},
  { "7"      , u8"東京"    , "Check the packaging instructions on a "
                             "clean machine."},
  {"42"      , "Paris"     , reverse("Publish the guide.")}
};
tjg::println(u8"{:={}|>3|^|<0.2}", table(tasks), 42);
```

```text
┌───┬─────┬──────────────────────────────┐
│ ID│Team │Task                          │
╞═══╪═════╪══════════════════════════════╡
│  7│東京 │Check the packaging           │
│   │     │  instructions on a clean     │
│   │     │  machine.                    │
├───┼─────┼──────────────────────────────┤
│ 42│Paris│Publish the guide.            │
└───┴─────┴──────────────────────────────┘
```

![AutoTable terminal output with bold headings, a double heading rule, a wrapped task, and a reverse-video final task](auto-table.png)

`reverse()` highlights the final task and its padding.

Use `#` for single rules throughout or omit the flag for a borderless table.
By default, bordered tables use only the border between cells, and
borderless tables use two spaces. Specify an overall `.3`, as in
`{:={}.3|>3|^|<0.2}`, to put a space on each side of the borders.
Specify `.0` for adjacent cells in a borderless table.
Automatic columns shrink to a minimum based on their longest hyphenated
piece. Use `*` for natural width, a range such as `8-24` for minimum and
maximum widths, or `12-` and `-24` for one bound. Append `!` to truncate
each explicit line instead of wrapping.
Run the [AutoTable demo](demos.md) to see the styles.
The [TableDemoAuto walkthrough](table-demo.md#generate-the-dashboard-from-a-cell-matrix)
shows how to generate a colored dashboard with fixed column widths,
truncation, and separate row and column styling.

### Debug output

Use `{:?}` to inspect stored styles and nested groups without rendering SGR.
Each text span or group shows its [readable
style](text-style.md#readable-style-output), a space, then either its quoted
debug string or an opening `{` and newline. An empty style and its following
space are omitted. Contents of a group are indented two spaces per level; each
closing `}` aligns with the group's style. Text strings use the library's debug
escaping, including quotes, backslashes, embedded nulls, and control
characters.

```cpp
using namespace tjg::color;
auto text = bold(styled_text{"hello\n", fg(term_color::red)}
                      + (underline("world") + "!"));
tjg::print(stdout, "{:?}", text);
```

Output:

```text
b {
  red "hello\n"
  {
    _ "world"
    "!"
  }
}
```

Every text span inside a group and every closing brace ends with a newline. A
single text span outside any group has no trailing newline: an empty unstyled
span displays `""`, and a bold span displays `b "hello"`. No additional outer
enclosure is added. Debug output shows the styles stored on text spans and
groups, without resolving inheritance or modifying the styled text. Wide styled
text supports the same presentation. Use `{:?}` for the complete styled text.
Combining `?` with a width or precision is a format error, including with
dynamic arguments.

### Stream insertion

Include `<tjg/color.hpp>` to insert `styled_text` or `u8styled_text` into a
narrow stream, or `wstyled_text`, `u16styled_text`, or `u32styled_text` into
a wide stream. Direct insertion uses the [selected writer](print.md#select-an-output-writer)
for the stream's character type. With the default SGR writer, a string stream
or redirected stream can receive escape sequences too.

```cpp
#include <tjg/color.hpp>
#include <iomanip>
#include <sstream>

std::ostringstream os;
os << std::left << std::setfill('*') << std::setw(14)
   << tjg::color::styled_text{"hello world"};
// os.str() contains "hello world***".
```

Stream width, fill, and alignment control padding. Left alignment pads after
the text. Right, internal, and default alignment pad before it. Padding uses
the effective outermost style, and generated SGR takes no columns. A negative
or zero width adds no padding. Stream precision has no effect on the styled
text. Use the styled-text formatter with an explicit precision to truncate it.

Insertion consumes the field width and resets it to zero. It preserves fill,
precision, and flags. A stream already in an error state keeps its pending
width. A short write sets `badbit`, and the stream's exception mask controls
whether the failure throws. For a debug view of the text and its groups, insert
the result of `std::format("{:?}", text)` or its wide equivalent.

See the [TableDemo walkthrough](table-demo.md) for a complete dashboard
with column defaults, row emphasis, and fixed-width fields.

## Styling prose with tags

Use [`tagged()`](ref/color/styled_text/tagged.md) to put styles directly in a
string. It returns a styled-text value with the same code-unit type as the
input, including UTF-8, UTF-16, and UTF-32. Print the result directly
or give the text to [`wrapped()`](ref/color/wrapped.md) to wrap and
align it in a format field.

```cpp
using namespace tjg::color;

auto note = tagged("<cyan>Task reports now wrap "
                   "<yellow>**long notes**</> within each column.</>");
tjg::println(stdout, "{:<40}", wrapped(note));
```

The outer tag sets cyan. The inner tag makes “long notes” yellow, and
`**` makes it bold. Each closer restores the enclosing style.

- `<bold white on dark_blue>Heading</>` sets both colors and adds bold.
- `<bold italic>Text</>` adds both bold and italic.
  Start with `on` to set only the background, as in `<on dark_blue>text</>`.
- `<color=white on dark_blue>text</color>` uses the same color syntax. Use
  `</color>` or `</>` to close an explicit color tag. Close a shorthand
  color tag with `</>`.
- Use `*italic*`, `**bold**`, `_underline_`, and `~~strike~~` for short phrases
  on one line. For emphasis across lines, use a named tag such as `<i>…</i>`.
- `<absolute blue>text</>` starts from the terminal defaults before setting
  blue. Closing the tag restores the enclosing style.

Use a blank line between paragraphs. An actual newline or `<br>` starts
a new line. Backticks preserve markup as text, and a backslash escapes a
delimiter. In UTF-8 markup, `u8R"(10\ kg)"` inserts a no-break space and
`u8R"(repre\-henderit)"` inserts a soft hyphen. Unknown or malformed tags stay
visible.

See the [Tagged demo](tagged-demo.md) for the same styled note printed at
different widths and alignments.

## Parsing SGR text

Include `<tjg/color.hpp>` and call `parse_styled_text` to turn text containing
ordinary ANSI SGR into an owned `styled_text` (or `wstyled_text` for wide input).

Start with `group` from [the `underlay` example](#use-underlay-to-supply-group-defaults).
Print its debug representation, then use `std::format` to capture the SGR
output in a string. `bs_encode()` from `<tjg/bs_codec.hpp>` makes the
escape bytes visible as `\e`. Parse the original string and print the parsed
value with `{:?}` as well.

```cpp
tjg::println(stdout, "{:?}", group);
auto encoded = std::format("{}", group);
tjg::println(stdout, "{}", tjg::bs_encode(encoded));
auto parsed = tjg::color::parse_styled_text(encoded);
tjg::println(stdout, "{:?}", parsed);
```

```text
#000000/#c0c0c0 {
  #ff0000 "red"
  " "
  #008000 "green"
  " "
  #0000ff "blue"
}

\e[38;2;255;0;0;48;2;192;192;192mred\e[38;2;0;0;0m \e[38;2;0;128;0mgreen\e[38;2;0;0;0m \e[38;2;0;0;255mblue\e[0m
{
  #ff0000/#c0c0c0 "red"
  #000000/#c0c0c0 " "
  #008000/#c0c0c0 "green"
  #000000/#c0c0c0 " "
  #0000ff/#c0c0c0 "blue"
}
```

The original group stores the background once and supplies the black
foreground to the spaces. SGR records the active style as the text is written.
The parsed value therefore stores the foreground and background on each
piece of text, including the spaces.

The parser follows the SGR state changes; it does not add an initial reset.
Before the first reset, parsed spans are relative and can inherit an enclosing
formatting style. A reset establishes terminal defaults for **all following
text**, not just the next span.

If a reset occurs before any text, the returned text is absolute as a whole.
Otherwise, earlier text remains relative and the suffix beginning at the reset
forms an absolute group. Its contents have relative styles based on terminal
defaults. Later resets clear the current style within that same group; they do
not create additional nested groups. A single run of text needs no enclosing
group.

For example, a reset prevents an enclosing underline from returning on later
text, even when that text enables another attribute:

```cpp
auto parsed = tjg::color::parse_styled_text("\x1b[1mA\x1b[mB\x1b[1mC");
tjg::println(tjg::color::underline(), "{}", parsed);
```

Expected output (followed by a newline):

<pre class="color-output"><span style="font-weight: bold; text-decoration: underline">A</span>B<span style="font-weight: bold">C</span></pre>

`A` inherits underline and adds bold. The reset before `B` establishes defaults,
so `B` is plain and `C` adds only bold. Formatting still restores the enclosing
style after the complete parsed value.

As with other relative styles, an unset attribute before the first reset does
not cancel an inherited attribute; selective clearing of an unknown enclosing
state cannot be represented by these relative style values. Use an explicit
reset when the input must establish a complete state independent of its context.

Consecutive SGR sequences update one current style. No empty text spans are
created; adjacent text with equal styles is combined within each group. A
trailing SGR without text creates no span or empty group. The result represents
styled text, not the original escape bytes or a trailing command's effect on
terminal state. Input text is copied, including embedded nulls when supplied
through a sized string or string view.

Recognized codes cover the library's eight emphasis attributes and their
removal, normal/bright terminal colors, indexed colors, truecolor, and
default-color restoration. Reset (`0`, empty parameters, or leading-zero forms)
clears the current style. Indexed and RGB colors accept semicolon forms and
colon forms, including an omitted/default RGB color space field. Unicode code
units are preserved without decoding.

Non-SGR escapes, including uppercase `M` commands and opaque OSC/DCS payloads,
remain verbatim text. Malformed SGR (including incomplete/out-of-range supported
colors or numeric overflow) is preserved in full and does not change style.
Unknown valid parameters and unsupported colon subparameter groups are ignored.
For an unknown semicolon extended-color mode, the remainder of that SGR is
ignored because its payload boundary is unknown. Preserved raw terminal commands
can affect the terminal outside the style model; parsing is not sanitization.

## Stripping ANSI sequences

Include `<tjg/strip_ansi.hpp>` and call `strip_ansi` to obtain an independent
string with complete ESC-prefixed ANSI sequences removed:

```cpp
auto plain = tjg::strip_ansi("\x1b[31mred\x1b[0m"); // "red"
```

The character-generic function accepts `std::basic_string_view<Char>`; convenience
overloads accept narrow/wide literals and standard strings. It recognizes CSI,
OSC, DCS, SOS, PM, APC, and ordinary ESC sequences by syntax. Private and
unknown commands are removed too, without validating parameter meanings. OSC
ends at BEL or `ESC \`; the other control strings end at `ESC \`. Their payloads
and terminators are removed with them. Hyperlink labels outside OSC markers
remain.

Standalone C0 controls (such as tabs, newlines, and embedded nulls) and
single-byte C1 forms are preserved. Malformed or incomplete escape prefixes are
preserved; scanning resumes at an interrupting character so a subsequent
independent escape can still be removed. Unterminated control strings are
preserved in full, including any apparent escapes inside their payload. CAN and
SUB cancel a control string: its preceding bytes and the cancellation character
are retained, and scanning resumes at that character. Text code units are copied
without Unicode decoding.

This function does not simulate cursor movement, erase commands, carriage
returns, or other terminal behavior, and is not a security sanitizer. Unlike
`parse_styled_text(...).plain_text()`, it removes non-SGR escapes too, without
constructing styled text.

Include `<tjg/color.hpp>` for the styled-text overload. It returns a new
`basic_styled_text<Char>` with the same nested groups, styles, and absolute
boundaries. It strips ANSI sequences from each text span independently,
retaining spans that become empty and sharing unchanged text. The input is
unchanged. Sequences split across text spans are preserved.

```cpp
auto text = tjg::color::bold("\x1b[31mred\x1b[0m");
auto clean = tjg::color::strip_ansi(text); // Bold "red", with raw escapes removed.
auto plain = clean.plain_text();   // "red", without the text's styling.
```

Both narrow and wide styled text are supported. To strip sequences after
joining all text spans, call `strip_ansi(text.plain_text())` instead; this also
removes any complete sequences formed across text-span boundaries.

## Backslash encoding and decoding

Include `<tjg/bs_codec.hpp>` to encode and decode backslash escapes. Use
[`bs_encode()`](ref/util/bs_encode.md) to make control characters, double
quotes, and backslashes visible, and [`bs_decode()`](ref/util/bs_decode.md)
to recover the text. The default policies support all five character types.

```cpp
#include <tjg/bs_codec.hpp>

auto readable = tjg::bs_encode("\x1b[31mred\x1b[0m\n");
// readable contains the literal text: \e[31mred\e[0m\n
auto original = tjg::bs_decode(readable);
```

The functions return owning strings and support embedded nulls in sized
strings and views. They work on ordinary text, including formatted strings
containing SGR sequences. To inspect a styled value's underlying text, use
`text.plain_text()`.

### Decoding backslash escapes with a policy

Text may also contain escapes belonging to an application-specific grammar. Use
[`bs_decode()`](ref/util/bs_decode.md) to obtain an owning string. It
decodes recognized escapes and retains unknown or malformed ones.

```cpp
#include <tjg/bs_codec.hpp>

auto text = tjg::bs_decode(R"(Build\n\_passed\_)");
// text contains "Build\n\\_passed\\_".
```

The decoder supports all five standard character types and can convert
between them. Ordinary `char` input and output use Latin-1 by default.
Wide and explicitly encoded UTF text use their corresponding UTF encodings.
For example, converting a UTF-8 string to `char` replaces a code point
above U+00FF with `?`.

```cpp
auto label = tjg::bs_decode<char>(u8"Caf\u00e9\U0001f600");
// label contains the Latin-1 bytes "Caf\xe9?".
```

[`bs_decode_to()`](ref/util/bs_decode_to.md) writes through an output
iterator and returns that iterator together with the position of the first
undecodable escape or input code point. Its default policy stops at that
position. An application can handle the escape itself and then resume from
an offset in the original input.

```cpp
using namespace std::string_view_literals;
const auto input = R"(Build\n\_passed)"sv;
auto decoded = std::string{};
auto [out, pos] = tjg::bs_decode_to<char>(std::back_inserter(decoded), input);
if (pos != input.npos && input.substr(pos, 2) == R"(\_)") {
  *out++ = '_';
  pos = tjg::bs_decode_to<char>(out, input, pos + 2).second;
}
// decoded contains "Build\n_passed", and pos == input.npos.
```

The compile-time [`bs_policy`](ref/util/bs_policy/index.md) selects escape
kinds, output encoding, and error handling. For instance, to enable Unicode
escapes and UTF-8 output for `char`, use the default escape kinds together
with the Unicode flag and explicitly select UTF-8.

```cpp
using namespace tjg;
using utf8 = bs_policy<DefaultBsPolicy<char>::kinds | bs_kind::unicode,
                       bs_encoding::utf8>;
auto text = bs_decode<char, utf8>(R"(\u{1f600})");
// text contains the UTF-8 bytes for U+1F600.
```

The [escape kinds](ref/util/bs_kind.md) reference lists the supported syntax,
including delimited numeric escapes. See the
[decoder reference](ref/util/bs_decode_to.md) for error policies, input
offsets, encoding conversions, and constant evaluation.

### Encoding backslash escapes

Use [`bs_encode()`](ref/util/bs_encode.md) to encode control characters,
double quotes, and backslashes in an owning string. The encoder chooses
a supported spelling using the policy's escape kinds. Numeric and Unicode
escapes use braces to delimit their digits.

```cpp
auto encoded = tjg::bs_encode("Ready\n\x01" "a");
// encoded contains the literal text: Ready\n\x{1}a
```

[`bs_encode_policy`](ref/util/bs_encode_policy/index.md) adds a predicate to
the common policy. Use the supplied predicates to select controls only,
single-quoted text, or ASCII-only output, or supply a non-throwing predicate
that accepts a Unicode code point. A custom predicate controls backslashes
as well as other representable characters.

```cpp
using namespace tjg;
using policy = bs_encode_policy<DefaultBsPolicy<char8_t>, bs_escape_ascii>;
auto escaped = bs_encode<char8_t, policy>(u8"\u00e9\U0001f600");
// escaped == u8R"(\u{e9}\u{1f600})"
```

[`bs_encode_to()`](ref/util/bs_encode_to.md) writes through an output
iterator and reports the original input position if encoding stops.

## Individual styled arguments

Include `<tjg/color.hpp>` to style an individual replacement
field with `styled`. Its format specifications apply to the underlying value.

::: styled(const T&, const text_style&)
    options:
      color_reference: true

Expected output for the example above (without a trailing newline):

<pre class="color-output">Elapsed time: <span style="color: #008000; background-color: #191970">1.23</span> seconds</pre>

```cpp
using namespace tjg::color;
tjg::println(stdout, "Amount: {:>8.2f}", styled(1.23, fg(rgb::green)));
```

Expected output (followed by a newline):

<pre class="color-output">Amount: <span style="color: #008000">    1.23</span></pre>

The width and precision apply to the number, including padding inside the styled
span. Relative styles inherit the shared terminal state; absolute styles replace
it for this value and always emit an explicit reset, even
when the enclosing state already has the same attributes. Both restore the
enclosing style afterward. For examples, see
[Text style rendering](index.md#TextStyleRendering).

To insert a styled value directly into an ostream, include
`<tjg/color.hpp>` and use `os << tjg::color::styled(value, style)`.
[Styled stream insertion](print.md#styled-stream-insertion) describes stream
formatting, wide streams, and the wrapper's reference lifetime.

```cpp
#include <tjg/color.hpp>
#include <iomanip>
#include <iostream>
#include <numbers>

using namespace tjg::color;
auto style = fg(rgb::green).bold();
std::cout << "Pi: " << std::fixed << std::setprecision(2)
          << styled(std::numbers::pi, style) << '\n';
```

Expected output (followed by a newline):

<pre class="color-output">Pi: <span style="color: #008000; font-weight: bold">3.14</span></pre>

Only `3.14` is styled in bold green. The value is rounded to two decimal places
using the ostream's formatting settings.

