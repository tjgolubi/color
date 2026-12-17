# Color coordination

Updated December 17, 2026.

These documents provide continuity between conversations about
[`tjgolubi/color`](https://github.com/tjgolubi/color). Keep them current as
handoff documents rather than appending an event log.

## Project baseline

{color} is a standalone C++23 library for terminal colors and text
styles. It uses standard formatting and printing, with its color API in
namespace `tjg::color`. The main entry point is `<tjg/color.hpp>`.
Terry raised `{style}` as a possible project name for discussion.

The repository is a fresh start. Its existing implementation defines the
current design. Describe what the code implements and record any uncertainty
as a question.

The source checkout's `README.md` provides the library overview, header map,
build instructions, and documentation links. `doc/` contains the user guide,
`include/tjg/` the public headers and constexpr/template definitions, `src/`
the compiled implementation, `test/` the regression tests, and `demo/`
the examples and comparison programs. External-library comparisons belong in
the demo context. The user guide covers styled text; do not create a separate
`StyledText.md`.

## Design constraints

**Grapheme clusters cannot cross style boundaries.** Every grapheme cluster
in styled UTF text must fit entirely within one text span.

## Current handoff

The active library branch is `beta/TaskWarrior`, pushed at
`c36d8cbc8f4fb108be3f17adf1ac24d4e69110a6`. Terry created it for evaluation by
the Taskwarrior refactor team. It merges the updated TransformSpans branch
into the previous beta at `59ed030`, combining these feature tips:

- `feat/TransformSpans` at `951232fd8877120b2c0578e34e54ec85e0887493`,
  adding span-level callbacks and optional effective styles to all four
  traversal methods, as well as styled-text UTF transcoding.
- `feat/NewBs` at `e0d8aec54c16a0a08d963f28ec7c18c2f0e9a577`, replacing the
  former backslash utilities with a policy-based codec in
  `<tjg/bs_codec.hpp>`.

All nine platform CI jobs and the guide build passed for the combined beta
commit. The separately recorded component results apply to their exact SHAs.
See [BuildAndTest.md](BuildAndTest.md#taskwarrior-beta-validation).
Feedback and integration of the features into `dev` are pending.

The local and pushed `dev` tips match at
`3fa0c46ac168a92773623a967a3f7049f53ae07c`, which integrates
`try/Transform`. The staged integration matched the tested candidate tree,
and the resulting `dev` commit passed CI and published the guide.

`basic_styled_text::transform()` replaces text while preserving the source
span's style. Its const `for_each()` visits the same units with a void
callback. Both visit code units for `char` and `wchar_t` and span-local
graphemes for UTF types. Use `text_view()` for algorithms that need
lookahead or contiguous text.

The TransformSpans candidate adds `transform_spans()` and const
`for_each_span()`. These visit each nonempty text span in text order, passing
a `std::basic_string_view<Char>` for all five character types. All four
methods accept an optional second callback argument, `const text_style&`,
which describes the span's effective style within the styled value.
The traversal computes it with `underlay()` only when the callback accepts
the second argument, and reuses it for every unit of that span. If both
signatures are valid, the two-argument form takes precedence.
The callback can inspect the effective style during the call.

Both transform methods accept a result convertible to `Char` or
`std::basic_string_view<Char>`, return `*this`, preserve styles, and remove
units or spans for empty results. Identical replacement text retains its
shared storage, and a wholly unchanged transformation preserves cached
`text_view()` results. Callback or allocation failure preserves the original
value. Both visitor methods require a void callback.

The second TransformSpans commit adds `tjg::color::utf_transcode<To>()`
in `<tjg/color/styled_text.hpp>`. It converts each text span independently
using the existing `tjg::utf_transcode()` string functions and returns an
owning `basic_styled_text<To>`. It supports every combination of the five
character types, preserves the complete style structure and embedded nulls,
and leaves the source unchanged. Identical character types use the normal
styled-text copy, sharing immutable strings. As with plain transcoding,
`char` and `char8_t` carry UTF-8 and conversions between them preserve bytes.
Other cross-encoding conversions replace malformed units with U+FFFD.
This allows Taskwarrior to migrate styled command output incrementally to
`u8styled_text` while preserving its styles.

`9cd26c7` integrates `fix/TextStyle`. `overlay()` applies enclosing
overrides and `underlay()` applies enclosing defaults. Both leave an absolute receiving style unchanged.
Direct setters can still change its colors, emphasis, and absolute flag.
`4e01004` simplifies User Guide navigation and moves the SGR helpers to the
end of Styled Formatting.
`d6f682b` added `styled_text::size()` and marked the `style()` getter and
`empty()` as `[[nodiscard]]`. `c58e7a5` introduced plain-text
`measure_wrap()` and `word_wrap()`. They borrow string input, and
`word_wrap()` returns owning plain lines.
See [BuildAndTest.md](BuildAndTest.md#current-dev-validation) for verified CI
and guide publication results.

`28fd1c2` centers the ostream demo's Status column. `d2806c0` adds lazy
`text_view()`, the string-view constructor, and the instantiations needed
by optimized builds. `ca6402f` adds flattened, outer-style, and structural
equality. All three changes are on `dev`, and its platform CI passed.

`85064e2` integrates selectable style writers, including SGR, HTML, and
tagged markup. `96ac3cc` integrates the symbol iterator and wrap measurement
work from `tjg/NewMeasureWrap` at `b5a6ab2`. The integration includes the
MSVC fixes and the updated user guide and API reference. The earlier
StyleWriter, symbol-iterator, and MeasureWrap branches are historical sources
for this work.

`644db17` exposes `sgr_writer`, `html_writer`, and `tagged_writer` in
`tjg::color`. All three can be selected through `scoped_style_writer` or
their narrow stream and file adapters. The guide omits the internal
`write_value` and `write_debug_value` helpers.

`f4323c1` limits automatic platform tests and guide builds to pushes to
`dev`. Other branches can run them manually through GitHub Actions.

`dev` includes the fixed `rgb::xterm_*` names, Unicode break opportunities in
`word_wrap()`, and `wrapped()`. `f26192a` adds hanging indents. `6edc31c`
integrates `tagged()` for narrow and wide text, the Tagged demo, and the
updated WrapTable demo. The squash includes the demo README entry and the
[`tagged()` API reference](https://tjgolubi.github.io/color/ref/color/styled_text/tagged.html).
The [Tagged walkthrough](https://tjgolubi.github.io/color/tagged-demo.html)
shows how to use it with wrapped text.

When the default SGR writer is active, {color}'s print functions check the
destination and use plain text for non-terminals. An explicitly selected
writer stays active. Direct stream insertion uses the selected writer even
for string streams and redirected output. The print overloads accept styled
arguments without a whole-message style, including for `std::ostream`. The
guide uses the `clr` namespace alias for ostream printing to avoid ambiguous
calls.

The project builds a static color archive using standard platform names:
`libcolor.a` on Unix/MSYS2 and `color.lib` with MSVC. Consumers still use
`find_package(tjg CONFIG REQUIRED)` and link `tjg::tjg`. See
[BuildAndTest.md](BuildAndTest.md) for build, install, and validation details.
Preserve constexpr support and speed ahead of reducing header content.
Iterator-dependent rendering remains in headers; the per-character erased
output bridge was removed.

The library provides constexpr normalized RGB and grayscale `color(...)`
overloads and the indexed `cube` and `gray` types. `term_color::gray` is the
preferred name for terminal palette slot 8, with `term_color::bright_black`
available as an alias. The user guide explains styling
with nested groups, uses shorter styling expressions, and includes an SGR
format-and-parse walkthrough. The repository includes nine demos.
`build.bash` runs the regression suite and builds the HTML guide.

Marketing site version 30 explains the StringUtil APIs and shows a
cyan-padded UTF-8 label above a plain status line. The nine demo downloads
match `dev` at `2bc7149`. The ostream comparison uses
`tjg::color::center()` for Status.
The user guide and API reference are published from the current `dev`
commit on GitHub Pages.
The [Unicode guide](https://tjgolubi.github.io/color/unicode.html) covers the
five text types, grapheme clusters, display width, display-symbol iteration,
and UTF transcoding, with terminology links to Unicode.org.
See [BuildAndTest.md](BuildAndTest.md) for checks and [Website.md](Website.md)
for deployment provenance.

## String utilities

`2bc7149` integrates
[`try/StringUtil`](https://github.com/tjgolubi/color/tree/try/StringUtil)
and includes the root documentation, guide, API reference, and updated
ostream table demo. The candidate passed manual CI before integration.
See [BuildAndTest.md](BuildAndTest.md#stringutil-candidate-validation).

- Plain transcoding, display width and symbol iteration, and plain wrapping
  live in `tjg`. Their public headers are `<tjg/utf_transcode.hpp>`,
  `<tjg/display_width.hpp>`, and `<tjg/word_wrap.hpp>`. Styled overloads stay
  in `tjg::color` and are declared in `<tjg/color/styled_text.hpp>`.
- `<tjg/strutil.hpp>` provides classification, splitting, trimming, prefix
  matching, casing, canonical caseless comparison, and column alignment.
  Narrow and wide code units use ASCII classification and casing. Explicit
  UTF input uses Unicode 18 data and grapheme boundaries where applicable.
  Prefix matches report a unit count and both code-unit offsets.
- Default splitting keeps U+00A0 together, and word splitting keeps
  apostrophes adjacent to a letter and hyphens between letters. Trimming can
  remove U+00A0 at an edge. `capitalize()` titlecases the first cased character
  in a word and preserves the rest.
- Styled splitting and trimming return owning values and preserve retained
  styles. Words and casing context can cross style changes. UTF graphemes
  stay within text spans for splitting, trimming, and prefix matching.
  Justification uses the outermost style for padding, with any odd extra
  center pad on the right. It validates a custom UTF pad as one well-formed
  grapheme of width one and returns overwidth input intact.
- Plain splitting and trimming return views. Casing and alignment return
  owning strings. The guide and reference document the lifetime and
  encoding rules.

### Backslash codec candidate

Taskwarrior's need to decode escaped apostrophes helped motivate a codec
that also supports parsers with their own escape conventions. The shared
header provides two levels of interface, retaining a simple default and
compile-time configuration for callers that need control.

- `bs_decode()` and `bs_encode()` return owning strings, using the input
  character type by default and preserving undecodable or unescapable text
  where representable. Both accept all five standard character types.
- `bs_decode_to()` and `bs_encode_to()` write through output iterators. They
  accept a starting code-unit offset and return the advanced iterator and
  the offending offset, or `npos` on completion. A failed decode stops at
  the backslash. Their default error policy is `stop`.
- `bs_policy`, `DefaultBsPolicy`, `bs_encode_policy`, and
  `DefaultBsEncodePolicy` configure escape kinds, output encoding, error
  handling, and the encoder's nonthrowing `should_escape()` predicate.
  Defaults enable controls, punctuation, backslashes, and numeric escapes.
  Unicode escapes are enabled by default for `char8_t`, `char16_t`, and
  `char32_t`. Numeric escapes represent output code units, including the
  braced hexadecimal and octal forms. Unicode escapes represent scalars.
- `char` input and default output use Latin-1. Wide text uses UTF-16 or
  UTF-32 according to `wchar_t` width, and explicit UTF types use their
  respective encodings. Input is processed by code point, supporting
  constant evaluation. An output encoding may be selected explicitly if
  its code units fit the output type. In preserve mode, Latin-1 conversion
  substitutes `?` for an unrepresentable scalar.
- The encoder honors its escape predicate for representable backslashes.
  It prefers enabled short escapes, then a delimited numeric escape for a
  single output code unit, then a Unicode escape or numeric escapes for
  multiple units. The supplied predicates cover common quoting, control,
  and ASCII-only use cases. An unrepresentable scalar requires an escape
  if one is available.
- Preserve mode copies an undecodable backslash and continues. Stop mode
  returns its position. Strict mode throws when exceptions are enabled and
  stops otherwise. Output-iterator exceptions propagate independently of
  the codec's policy. The owning interfaces always use preserve mode.

The codec is header-only and uses compile-time selection of escape kinds.
Preserve constexpr operations and consider embedded users when adding
features. The user guide, API reference under `doc/ref/util/`, and Doxygen
comments describe the candidate's grammar and policy behavior.

## API reference baseline

The [API reference](https://tjgolubi.github.io/color/ref/index.html) is
maintained in `doc/ref/` on `dev` and published with the user guide.
The reference has topic and public-header indexes, dedicated API pages, and
class folders with member pages. The existing user guide remains in `doc/`.
The review changes are implemented: consistent sections and overload
descriptions, linked member tables, Xterm palette guidance, public `style`
parameter names, and reduced implementation prose. Declaration-page titles
link to GitHub source permalinks; topic titles remain plain. The source-link
generator and usage instructions live in `support/`.

The `tagged()` page is linked from the styled-text header index, the
`basic_styled_text` non-member functions table, the `styled_text` alias page,
and the user guide. The `basic_styled_text` example shows the same colored
output built by composition and inline markup.

Preserve source-title permalinks until the Doxygen XML and the committed source
revision are ready for a coordinated refresh.
User-guide simplification remains pending Terry's review and instructions.

## Wrap handoff

`styled_text` and `wstyled_text` count one column per code unit. The
`u8styled_text`, `u16styled_text`, and `u32styled_text` types use grapheme
widths. UTF-8 styled text renders to narrow output. UTF-16 and UTF-32 styled
text render to wide output in the UTF encoding that fits `wchar_t`'s width.
`utf_transcode()` provides explicit conversion for strings and views.

`display_width()` measures field width for strings, views, and styled text.
`measure_wrap()` reports the longest word, longest hyphenated piece, longest
explicit line, and line count after wrap normalization.

`word_wrap()` returns unpadded owning lines, in the corresponding string type
for plain input or in the input styled-text type for styled input. It takes a
`std::size_t` width of at least four display columns. Soft hyphens mark
preferred breaks, adjacent ideographs can split without a hyphen, and U+00A0
keeps adjacent text together when it fits a full line. `demo/WrapTable.cpp`
shows how to align the returned lines in colored table cells. Its work-item
notes use a four-column hanging indent.

`wrapped()` formats or streams narrow and wide styled prose using `word_wrap()`. It
takes its width from the format field or `std::setw`, defaults to 80 columns,
and separates lines without a trailing newline. Format precision sets the
hanging indent. The first line uses the full width, later nonblank lines
receive the inset, and at least four columns must remain. See the
[`word_wrap()` reference](https://tjgolubi.github.io/color/ref/color/styled_text/word_wrap.html),
[`wrapped()` reference](https://tjgolubi.github.io/color/ref/color/wrapped.html),
and [WrapTable walkthrough](https://tjgolubi.github.io/color/wrap-table.html).
The Unicode License V3 is recorded in `THIRD-PARTY-NOTICES`.

## Coordination documents

These coordination documents live on `docs/Coord` and are committed separately
from the library. Updating documents does not authorize committing or pushing
them; those operations need Terry's instructions.

| Document                           | Purpose                                               |
| ---------------------------------- | ----------------------------------------------------- |
| [BuildAndTest.md](BuildAndTest.md) | Build requirements, procedures, and verified results. |
| [Website.md](Website.md)           | Website content, publication state, and maintenance.  |
| [Workflow.md](Workflow.md)         | Working rules and repository procedures.              |

A design overview belongs with the coordination documents. It will record
the library's vision, design decisions, and rationale. See
[Workflow.md](Workflow.md#documentation) for the roles of the user guide,
API reference, and design overview.

## Working rules

Change project files only when Terry gives an imperative instruction.
Questions, observations, and discussion of possibilities do not authorize
edits. Answer questions without changing project files; temporary scratch
files for experiments are allowed. Newer explicit instructions take
precedence over older documentation.

Keep coordination documents on the separate `docs/Coord` branch so they remain
available while library work moves between branches. Use `git worktree list` to locate the library and coordination checkouts.

## Build and tests

See [BuildAndTest.md](BuildAndTest.md) for build requirements, procedures,
current local and GitHub CI results, and coverage limitations.

## Project references

- [Repository](https://github.com/tjgolubi/color)
- [User guide](https://tjgolubi.github.io/color/)
- [Project website](https://color-kit-cpp23.tjgolubi.chatgpt.site)

See [Website.md](Website.md) for deployment details. The library README links
to the current public site.
