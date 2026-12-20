# Color coordination

Updated December 20, 2026.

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

The local and pushed `dev` tips match at
`a5cc7f9d14c2e0406b3c8b7110c24ef7207835eb`. It integrates `feat/TableSpec`
at `8d21d7e`, amended to include the revised demos, guide, AutoTable
screenshot, and the new TableDemoAuto dashboard. It adds indentation-aware
`measure_wrap()`, content-derived column minimums, natural-width `*`,
explicit minimum and maximum widths, and `!` truncation. The shared wrapping
and measurement rules keep commas
and decimal points between digits within a word. All nine platform jobs
and guide publication passed on the amended commit.

The preceding `5dabf33` integrates `feat/Table` at `7026fbc` as one
squash with an identical tree and passed CI and guide publication.
The formatter provides alignment, wrapping, hanging indents, configurable
spacing, and ASCII or Unicode borders. See the
[table design](Design.md#table-formatter) and
[candidate validation](BuildAndTest.md#table-formatter-validation).

The preceding fast-forward integration of `fix/Tagged` at `c6f8ff1`
allows emphasis-only tags such as `<bold italic>`. Its tests cover all five
character types. The rebased table candidate incorporates this fix.

The earlier commit `fe45dce` replaces `TJG_THROW` with
the inline function template `tjg::detail::Throw()`, preserving the thrown
exception type and, with exceptions disabled, the diagnostic and original
call-site location before aborting. All 28 local tests and the guide build
passed. All nine platform CI jobs and guide publication passed on the
amended commit.

Three preceding squash commits integrate the encoding-aware text APIs,
the policy-based backslash codec, and styled-text span callbacks:

- `704e0db` integrates `ref/CharLatin1` at `5157370`, with the subsequent
  restoration of concrete styled-text aliases. The initial integration at
  `5767446` exactly matched the validated candidate.
- `e990828` integrates rebased `feat/NewBs` at `93d6fd3` with an identical
  tree.
- `a93d18d` integrates rebased `feat/TransformSpans` at `c7b236d` with an
  identical tree.

All nine platform CI jobs and guide publication passed for each integration.
The transcoding implementation interprets `char` text as Latin-1 in both
directions, and
`char8_t` as UTF-8.
Identical-type copies preserve all code units. Conversions to UTF replace
malformed UTF input units with U+FFFD. Latin-1 output substitutes `?` for
malformed input or scalars above U+00FF. Use backslash escapes to represent
Unicode scalars outside Latin-1 in a `char` text container. The library's
documentation and tests describe the new policy.

The integration establishes the shared formatting and printing APIs:

- `<tjg/format.hpp>` provides `tjg::format()`, compile-time-checked format
  strings, `tjg::make_format_args<Char>()`, and runtime `tjg::vformat()`.
  All five character types are supported. The format-string type selects
  the result string type, and text arguments are interpreted according to
  their source encoding. The runtime argument store owns adapted wrappers
  and borrows their original arguments and referenced text. A store cannot
  be copied or moved. Its `get()` returns a non-owning argument view.
- `<tjg/print.hpp>` provides `tjg::print()`, `tjg::println()`, and runtime
  `tjg::vprint()`. On narrow destinations, a `char` format string selects
  Latin-1 output, substituting `?` for unrepresentable Unicode. Any of the
  four Unicode format-string types selects UTF-8 output. An explicit
  `u8` literal makes the UTF-8 intent clear. Compile-time formatting and
  printing use the shared runtime implementation.
- With `<tjg/color.hpp>`, the same APIs accept `styled_text`, `styled()`,
  and `wrapped()` for all five source types and format-string types. The
  print overloads accepting an enclosing `color::text_style` also live in
  `tjg`. `vprint()` accepts the typed store so it can select the active
  style writer, including adapting a narrow writer to a wide formatting
  context. The former TJG Unicode and non-Unicode runtime print functions
  have been removed. The standalone headers do not depend on color
  headers. The explicit-style `tjg::color::format()` family and existing
  standard-library formatter specializations remain available.
- Debug presentation quotes strings and individual characters, escaping
  malformed code units and Unicode scalars outside Latin-1 when required
  by the destination. The existing styled-text structural debug output,
  wrapping, alignment, and style inheritance use the shared machinery.

The CharLatin1 work extends mixed-character text composition and construction:

- `4b45482` adds `tjg::append()` for mutable strings and styled text. It
  returns the left-hand object by reference. Unicode destinations accept
  sources of all five character types, and same-type appends preserve code
  units. Styled-text `operator+` and `operator+=` accept mixed character
  types when the left-hand styled value is Unicode. The result retains
  the left-hand character type. Latin-1 destinations require explicit
  transcoding of Unicode input.
- `216f38f` adds mixed-character construction, copy initialization, and
  assignment for Unicode styled text. Conversion preserves the source's
  stored styles and grouping through `tjg::color::utf_transcode<To>()`,
  which uses the Latin-1 rules.
  `wrapped()` preserves the source character type of plain inputs.
- The amended `dev` restores concrete aliases matching the standard string
  naming convention. `styled_text` is `basic_styled_text<char>` for Latin-1,
  and `wstyled_text`, `u8styled_text`, `u16styled_text`, and `u32styled_text`
  name their corresponding specializations. Use `basic_styled_text` for
  class template argument deduction from literals, strings, views, and styled
  values. The zero-argument deduction guide defaults to `char`. The alias
  template experiment and its MSVC-specific test workaround have ended.
  The demos use concrete aliases or class template deduction, with plain
  ASCII literals where appropriate and `u8` for non-ASCII Unicode literals
  and format strings that select UTF-8 output.

`5157370` squashes all 11 commits from `review/CharLatin1` through
`a6f817a`. The reviewed tree uses `char32_t` for code points, names the
decoder sentinel `invalid_code_point`, and updates the table generators.
It also incorporates the formatting review and removes three redundant
append and concatenation overloads. For a vector on the right of styled
text, pass an explicit string view. See [Design.md](Design.md) for the
conversion rules, embedded footprint goal, deferred UTF-8 output option,
and the integrated table format specification.

All 27 local CTest entries, all nine demo syntax checks, and the guide build
passed with the restored aliases. All nine platform CI jobs passed on amended
`dev` at `704e0db`, including GCC ASan/UBSan. The guide built and published.
The four revised Unicode demos built and ran with the expected Unicode text.
The existing screenshots still match.
See the [candidate validation](BuildAndTest.md#charlatin1-candidate-validation)
and [integrated CI results](BuildAndTest.md#current-dev-validation).
The local and pushed `feat/NewBs` tips at
`93d6fd38c2469b619565e483c28306ed72c67e4b` are based on `704e0db`.
The original candidate is preserved on `backup/NewBs` at `e0d8aec`.
The third rebased commit applies the `char32_t` and `invalid_code_point`
conventions to `bs_codec.hpp`, keeping numeric escape handling intact.
All nine platform jobs and the guide build passed for this branch. Its
squash into `dev` passed CI and published the guide. See
[codec validation](BuildAndTest.md#backslash-codec-candidate-validation).

The local and pushed `feat/TransformSpans` tips match at
`c7b236d22992ef6f005ab01e97961769c7324501` based on `e990828`.
The original candidate is preserved on `backup/TransformSpans` at
`951232f`. The rebase incorporates the existing styled transcoder from
`dev` and updates the tests for Latin-1, including substitutions and
malformed UTF-8 split across spans. The candidate and its squash passed
all platform tests. See
[span callback validation](BuildAndTest.md#transformspans-candidate-validation).

The pushed Taskwarrior beta is `beta/TaskWarrior` at
`c36d8cbc8f4fb108be3f17adf1ac24d4e69110a6`. Terry created it for evaluation by
the Taskwarrior refactor team. It merges the updated TransformSpans branch
into the previous beta at `59ed030`, combining these historical feature tips:

- `feat/TransformSpans` at `951232fd8877120b2c0578e34e54ec85e0887493`,
  adding span-level callbacks and optional effective styles to all four
  traversal methods, as well as styled-text UTF transcoding.
- `feat/NewBs` at `e0d8aec54c16a0a08d963f28ec7c18c2f0e9a577`, replacing the
  former backslash utilities with a policy-based codec in
  `<tjg/bs_codec.hpp>`.

All nine platform CI jobs and the guide build passed for the combined beta
commit. The separately recorded component results apply to their exact SHAs.
See [BuildAndTest.md](BuildAndTest.md#taskwarrior-beta-validation).
The current `dev` includes both features and the Latin-1 refactor. Feedback
on the earlier beta and a refreshed Taskwarrior beta are pending.

The previous `dev` commit `3fa0c46` integrated `try/Transform`.
Its tree matched the tested candidate, and its CI and guide publication
passed before the CharLatin1 integration.

`basic_styled_text::transform()` replaces text while preserving the source
span's style. Its const `for_each()` visits the same units with a void
callback. Both visit code units for `char` and `wchar_t` and span-local
graphemes for UTF types. Use `text_view()` for algorithms that need
lookahead or contiguous text.

The TransformSpans integration adds `transform_spans()` and const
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

`tjg::color::utf_transcode<To>()` in `<tjg/color/styled_text.hpp>` converts
each text span independently
using the existing `tjg::utf_transcode()` string functions and returns an
owning `basic_styled_text<To>`. It supports every combination of the five
character types, preserves the complete style structure and embedded nulls,
and leaves the source unchanged. Identical character types use the normal
styled-text copy, sharing immutable strings. On the validated beta commit,
the plain and styled transcoding functions still use the prior UTF-8
convention for `char`. On current `dev`, the styled overload uses the
Latin-1 string transcoder. The TransformSpans integration extends test and
reference coverage without duplicating the implementation.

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

When the default SGR writer is active, the print functions check the
destination and use plain text for non-terminals. An explicitly selected
writer stays active. Direct stream insertion uses the selected writer even
for string streams and redirected output. The print overloads accept styled
arguments without a whole-message style, including for `std::ostream`. The
published `dev` guide uses qualified `tjg::print()` and `tjg::println()`
for plain and styled messages, including ostream calls.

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
format-and-parse walkthrough. The repository includes eleven demos.
TableDemoAuto uses a 7×4 matrix of UTF-8 styled cells, applies column and row
styles with `underlay()`, and prints the dashboard using one `table()` call.
Its fixed widths, alignment, spacing, and explicit truncation produce the
same plain-text output as TableDemo.
`build.bash` runs the regression suite and builds the HTML guide.

Marketing site version 36 incorporates encoding-aware formatting and
printing, mixed-character styled text, span callbacks, the backslash codec,
and the updated demos. It shows a
cyan-padded UTF-8 label above a plain status line. The AutoTable section
shows automatic column layout with Terry's screenshot and revised source,
and the Tagged section explains combined emphasis tags. The comparison
pages align the revised dashboard demos in seven sections. The new automatic
table comparison aligns TableDemo and TableDemoAuto in five sections. The
eleven demo downloads match `dev` at `a5cc7f9`.
The ostream comparison uses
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

### Backslash codec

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
comments describe the codec's grammar and policy behavior.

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
widths. In the standard formatting and stream insertion interfaces, UTF-8
styled text renders to narrow output and UTF-16 and UTF-32 styled text render
to wide output in the UTF encoding that fits `wchar_t`'s width.
The `tjg::format()` and printing APIs support all
25 source/destination combinations, transcoding each span as it is rendered.
`utf_transcode()` provides explicit conversion for strings, views, and
styled text.

`display_width()` measures field width for strings, views, and styled text.
`measure_wrap()` reports the longest word, longest hyphenated piece, longest
explicit line, and line count after wrap normalization. Its optional
hanging indent is included where applicable. Commas and periods between
digits remain within a word.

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
| [Design.md](Design.md)             | Design decisions, rationale, and open proposals.      |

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
