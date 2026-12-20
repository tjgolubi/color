# Website

[Document map](README.md) · [Workflow](Workflow.md) · [Build and test](BuildAndTest.md)

Updated December 20, 2026.

## Purpose and audience

The {color} website is a marketing tool for the general C++23 community.
Answer "Why should I use this?" before presenting technical details. Present
{color} as a standalone C++23 library using standard formatting and printing.

Welcome newer C++ programmers who want expressive terminal output but may not
know ANSI or SGR codes. Show readable results, noticeable warnings, and nested
styling that restores the enclosing appearance automatically. Experienced
visitors can explore the comparisons. Terry began describing two audiences;
the second audience has not been explicitly defined.

Terry confirmed that the public site is accessible and linked from his page.
Visitors can also arrive through the corrected library README website link. No referral from another library's maintainers has been confirmed.
The site introduces benefits and examples; link to the generated user guide
for detailed usage and API reference rather than maintaining another guide.

## Content and presentation

Keep the dark charcoal and green palette, readable typography, and top links
to Overview, Comparisons, the user guide, and GitHub. Use `{color}` for the
project name in titles, navigation, column headings, and prose, matching
`{fmt}` in comparisons. Preserve code identifiers exactly.

Start with a brief plain-language introduction and everyday uses. Avoid
leading with CI status, implementation details, or long feature inventories.
The homepage quickly shows a small complete program printing "The result is
42 bytes." with an underlined sentence and red number; expected output is
immediately below the code. It also shows simple status and emphasis examples.
The homepage shows the dashboard and WrapTable screenshots. The dashboard
section links to the comparison of explicit row formatting and automatic
table generation from a cell matrix. At `#auto-table`,
the AutoTable example shows automatic sizing, Unicode borders, a double
heading rule, alignment, a hanging indent, and reverse video on the final
task. The actual terminal screenshot shows the layout and styled padding.
The section explains natural widths, width bounds, and truncation. Its
complete runnable source is downloadable. Links lead to the table guide
and API reference.
At `#wrap-table`,
visitors can download `WrapTable.cpp`, read its GitHub source, or follow the
guide walkthrough. The demo shows multiline styled cells and Unicode display
width in a layout defined by the example program, four-column hanging indents
in the work-item notes, and a tagged, wrapped footer. The page describes soft
hyphens, ideographic breaks, and no-break spaces. At `#wrap-prose`, a runnable
example uses `wrapped()` with a format field width and `rgb::xterm_cyan`, with
links to the `wrapped()` and Xterm palette references. At `#tagged-demo`,
the terminal screenshot and full `Tagged.cpp` code block each use the section
width, with the screenshot first. The code block has a copy button. Links lead
to the walkthrough, source download, GitHub source, and the `tagged()` API
reference. The section also explains combined emphasis tags such as
`<bold italic>`. Keep the marketing copy focused on visible results and examples.
At `#span-callbacks`, a runnable example uses `transform_spans()` with the
effective style to uppercase only the bold word, and links to read-only
span traversal. At `#backslash-codec`, an example uses `bs_encode()` and
`bs_decode()` to make a newline visible and recover the original text.
The section links to the codec's policy and function references.
The homepage explains that {color} print functions keep colors and emphasis
on terminals and produce plain text when output is redirected. It shows
`tjg::println(os, ...)` for the ostream overload and links to the guide
example. The homepage also explains that `tjg::format()` returns text in
the format string's character type and that Unicode format strings select
UTF-8 output on narrow destinations. Detailed SGR and `println()` behavior
belongs in the library documentation.
The getting-started
section links to installation instructions, the API reference, and the guide's
demo index. It documents CMake 3.31 and linking the static archive using
`tjg::tjg`.

### Comparison pages

- `comparisons.html`: the small sentence example, with three code blocks side
  by side for raw C++23 sequences, {fmt} restoration, and {color} nesting.
  It links to all four table comparison pages. `#table` remains a landing
  point for those links and the WrapTable showcase. The C++23 explanation
  identifies SGR (Select Graphic Rendition) and links to the Wikipedia section
  on SGR.
- `cpp23-vs-color.html`: complete C++23 and {color} table programs side by side.
- `fmt-vs-color.html`: complete {fmt} and {color} table programs side by side.
- `ostream-vs-format.html`: {color} ostream and formatting table programs side
  by side, with stream and formatting width behavior explained.
- `table-vs-format.html`: TableDemo and TableDemoAuto side by side, showing
  explicit row formatting and automatic generation from a 7×4 cell matrix.
  It links to the new guide walkthrough and table format reference.

The first three table pages align seven corresponding source sections:
setup, cell layout, row formatting, status constants, note composition,
dashboard rows, and the final Request ID example. The automatic-table page aligns five
sections: setup with row formatting, status constants, note composition,
dashboard rows or matrix formatting, and the final Request ID example. The
table screenshot and column labels stay pinned above the code while scrolling.
Each code block has a copy button, and each program is available as a download.
Individual blocks scroll horizontally on narrow screens. Compact viewport
styles and measured reference height keep the pinned area and anchor spacing
manageable. Terry reviewed the pages and confirmed the pinned output works.
On the C++23 side, the second block starts at `struct span` on line 20.
On the {fmt} side, it starts at `// Reuse column backgrounds` on line 31.

Keep comparisons fair: use clear, idiomatic C++23 and {fmt}, consistent names,
and matching comment sections where appropriate. Do not inflate alternatives
with avoidable clutter or excessive blank lines. Mention {fmt} in relevant
demo comparisons, without framing {color} as an extension or future port.
The homepage acknowledges the excellent work of the {fmt} project and its
influence on {color}'s color and styling API, links to https://fmt.dev/, and
recommends it to visitors who cannot use C++23, noting its C++11 support.
The C++23 table page also briefly explains SGR and links to
https://en.wikipedia.org/wiki/ANSI_escape_code#Select_Graphic_Rendition_parameters.
No benchmark, adoption, or unrequested future-feature claims are established.

## Source and assets

The site has a separate source checkout on `main`. It uses static HTML, CSS,
and JavaScript under `dist/`. The tracked `.openai/hosting.json` declares the
Site identity and static directory. `dist/assets/style.css` and `site.js`
handle styling, copying, and pinned-reference measurement.

`dist/assets/table-demo.png` matches `demo/TableDemo.png` (1480 × 440), the
cropped terminal screenshot with `Request ID: 002a — completed`.
`dist/assets/result42.png` matches `demo/Result42.png`.
`dist/assets/wrap-table.png` matches `demo/WrapTable.png` (1040 × 651).
`dist/assets/tagged-demo.png` matches `demo/Tagged.png` (1040 × 698).
`dist/assets/auto-table.png` matches `demo/AutoTable.png` (381 × 153).

All eleven demo downloads in `dist/examples/` match `dev` at
`a5cc7f9d14c2e0406b3c8b7110c24ef7207835eb`. That directory also contains
the site's quick-start program. The result page displays excerpts
from `Result42Compare.cpp`. The four dashboard pages show complete sources
using `TableDemo.cpp` alongside `TableDemoCpp.cpp`, `TableDemoFmt.cpp`,
`TableDemoOstream.cpp`, or `TableDemoAuto.cpp`. Refresh copied code, section
boundaries, line labels, downloads, and source links together after an
accepted demo update.

## Last recorded public deployment

Sites confirmed that version 36 succeeded on December 20, 2026 at 3:24 p.m.
CST. The source commit was pushed and the matching archive was saved before
deployment. Sites metadata confirmed the public audience.

| Item             | Value                                                                               |
| ---------------- | ----------------------------------------------------------------------------------- |
| Site URL         | https://color-kit-cpp23.tjgolubi.chatgpt.site                                       |
| Project ID       | `appgprj_6afbd589fbb08191b3ab25ed2fb0dc02`                                          |
| Version          | 36                                                                                  |
| Saved version ID | `appgprj_6afbd589fbb08191b3ab25ed2fb0dc02~appgver_44987fb2ae5881919368aa314aa44028` |
| Deployment ID    | `appgdep_6b284792fc44819193e37d98abf49744`                                          |
| Source commit    | `34358939ec98d130c1595116ac32a60c196ab348`                                          |
| Audience         | Public                                                                              |

## Verification and current handoff

The version 36 website update verified all eleven downloads byte for byte
against `a5cc7f9` and checked all 52 table comparison excerpts, including
their line ranges and reconstruction of the complete sources. The pinned
source links reference the integrated `dev` commit. The five dashboard
demos produced identical plain-text output. The six pages passed checks
of 112 local links and assets. The local preview returned HTTP 200 for the
homepage, comparison directory, new comparison page, and new source
download. The AutoTable screenshot carried forward from version 35 matches
the library image byte for byte.

The span callback and codec examples compiled and ran with MSYS2 GCC and the
integrated archive. The span callback example produced `READY / Set`.
The codec example displayed `Ready\nSet`, followed by `Ready` and `Set`
on separate lines. The integrated guide built locally and all five new
reference targets existed in its generated HTML. The local preview returned
HTTP 200 with both new sections present before publication.

At `#string-utilities`, the homepage explains the plain and styled utilities
and links to the guide and reference. The example trims and brackets `東京`,
centers it in a 10-column cyan field, and prints plain `Ready` on the next
line. It uses `u8styled_text` for the UTF-8 label and a UTF-8 format
string. For version 32, both it and the quick-start program compiled and
ran with MSYS2 GCC against the integrated archive, producing byte-for-byte
identical output to version 31. These examples are unchanged in version 36.

The [GitHub Pages user guide](https://tjgolubi.github.io/color/) and API
reference were published by the
[guide workflow](https://github.com/tjgolubi/color/actions/runs/50681025278)
for `dev` commit `a5cc7f9`. The publication includes the encoding-aware
formatting and printing, mixed-character construction, append, transcoding,
concrete aliases, backslash codec, and styled-text span callback documentation.
It also includes the `Throw()` refactor, combined emphasis in shorthand
tags, automatic styled tables, configurable table spacing, column width
bounds and truncation, indent-aware measurement, numeric punctuation rules,
the revised demo walkthroughs and AutoTable screenshot, and the new
TableDemoAuto walkthrough and cross-references.

The [beta guide build](https://github.com/tjgolubi/color/actions/runs/50060183935)
passed at `beta/TaskWarrior` commit `c36d8cb`. It includes span traversal,
effective-style callbacks, `tjg::color::utf_transcode()`, and the backslash
codec guide and API reference. Artifact upload and publication were skipped
as configured for the beta branch. The live guide continues to reflect the
`dev` publication above.

The rebased `feat/TransformSpans` candidate at `c7b236d` passed its
[guide build](https://github.com/tjgolubi/color/actions/runs/50433970812).
The rebased `feat/NewBs` candidate at `93d6fd3` passed its
[guide build](https://github.com/tjgolubi/color/actions/runs/50430855195).
Publication was skipped for both feature branches.

The [CharLatin1 guide build](https://github.com/tjgolubi/color/actions/runs/50178464807)
passed on the earlier candidate at `72f6ac0`. It documents encoding-aware
formatting, runtime argument stores, printing in `tjg`, cross-encoding
append and styled-text construction, the defaulted `styled_text` alias
template, and the MSVC default-deduction workaround. It also incorporates
the simplified demo programs and walkthroughs. Terry confirmed that the
existing screenshots still match, and the four simplified Unicode demos
produced identical output in local comparisons. Guide publication was
skipped for the feature branch.

The reviewed CharLatin1 squash at `5157370` passed both the local guide build
and the [GitHub guide workflow](https://github.com/tjgolubi/color/actions/runs/50316364262).
The updated [append reference source](https://github.com/tjgolubi/color/blob/a93d18d6e9ea54245d44f9e84f3473f7baadfb2d/doc/ref/color/styled_text/basic_styled_text/operator-addition-assignment.md)
shows how to append a contiguous range through a string view. Guide
publication was skipped for this feature branch.

The output examples use `tjg::print()` and
`tjg::println()` for both individual styled arguments and an enclosing
style. Unicode table and prose examples use UTF-8 format strings, retain
`u8` prefixes on literals containing Unicode characters, and use ordinary
ASCII literals where mixed-character construction or append suffices.
Use concrete aliases for explicit types and CTAD on `basic_styled_text`
where the source provides the character type. Retain the screenshots.

For the earlier absolute-style update at `9cd26c7`, the live [Text Styles guide](https://tjgolubi.github.io/color/text-style.html#absolute-styles),
[Styled Text guide](https://tjgolubi.github.io/color/styled.html#absolute-spans-ignore-the-surrounding-style),
and [API reference](https://tjgolubi.github.io/color/ref/color/text_style/text_style/absolute.html)
were verified for the absolute-style rule. Enclosing `overlay()` and
`underlay()` leave an absolute receiving style unchanged, and direct setters
remain available.

The guide has six tabs named Overview, Text Styles, Styled Text, Styled
Formatting, Unicode, and API Reference.
The published [Styled Formatting page](https://tjgolubi.github.io/color/format.html#low-level-sgr-formatting)
ends with Low-level SGR formatting and links its first mention of SGR in the
section text to the Select Graphic Rendition reference. Showcase version 36
remains current. See [BuildAndTest.md](BuildAndTest.md#current-dev-validation)
for the guide and CI results.

### Homepage idea under discussion

Consider leading with a Tagged example inspired by Taskwarrior's `task news`
entry for writeable contexts. The idea is to wrap the explanatory prose and
show the command transcript in its actual terminal colors, preserving column
spacing. A uniform inset and a contrasting background would distinguish the
transcript. The live homepage still leads with the red `42` example.

## Maintenance

Use the current Sites skill and native tools. Retrieve fresh metadata, access,
and source before editing; preserve this project ID and public audience.
Keep site source separate from library and coordination commits. An authorized
site update includes normal source preparation and publication through Sites.

The current Sites source helper opened the checkout, pushed the exact source,
and packaged the deployment archive. Pass source credentials through hidden
stdin and keep them out of files and output.
On Windows, the native Sites helper uses Git for Windows in the separate Site
checkout. Use MSYS2 Git for the library and coordination worktrees.

Validate affected copy, source sections, assets, links, and interactions. Push
the exact source before saving its matching archive, then deploy that saved
version. Confirm deployment before reporting success. Resume saved versions
or nonterminal deployments rather than creating duplicates after interruption.
When both site and coordination updates are requested, publish and verify the
site first, then record the actual version and provenance here. Distinguish
local, committed, and pushed coordination edits. Keep current state and useful
procedures rather than accumulating a website history.
