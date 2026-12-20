# Build and test

[Document map](README.md) · [Workflow](Workflow.md)

Updated December 20, 2026.

## Requirements and standard build

Build and test Color in C++23 mode. Use a compiler and standard library with
working `<format>`, `std::formattable`, and `<print>`. CMake checks these
facilities when tests are enabled. CMake 3.31 or later and a supported build
tool are required; Google Test is vendored in `ext/gtest/`.

From the library repository root, run:

```sh
./build.bash
```

The script configures `build/` with GCC (`g++`), Debug, C++23 required,
`TJG_TEST=ON`, and `TJG_WERROR=ON`. It builds with four parallel jobs, runs
CTest with failure output enabled, then builds the guide with the `doc` target.
The full script requires Python 3.10 or later and Doxygen as well as the C++
toolchain. The pinned documentation dependencies set the Python minimum.
Use the configure, build, and CTest commands below for a tests-only run.

The CMake target `tjg` now builds a static archive from the `.cpp` files
in `src/`. Its output name is `color`: `build/libcolor.a` in the MSYS2 build,
or `color.lib` with MSVC. `TJG_WERROR` covers both library and test warnings.
Build only the archive with `cmake --build build --target tjg`.

The installed package contains the archive, headers, and `tjg::tjg` target.
Consumers use `find_package(tjg CONFIG REQUIRED)` and link that target to
obtain the archive, include path, and C++23 requirement. An include path alone
does not supply compiled runtime functions. Example build and install:

```sh
cmake -S . -B build/install -DCMAKE_BUILD_TYPE=Release -DTJG_TEST=OFF
cmake --build build/install --config Release
cmake --install build/install --config Release --prefix /path/to/install
```

For another compiler or build configuration, use a separate build directory:

```sh
cmake -S . -B build/custom -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_STANDARD=23 \
  -DCMAKE_CXX_STANDARD_REQUIRED=ON -DTJG_TEST=ON -DTJG_WERROR=ON
cmake --build build/custom --parallel 4
ctest --test-dir build/custom --output-on-failure
```

The selected compiler must use a standard library providing the required
C++23 facilities; choosing a compiler executable alone does not ensure this.

Keep CMake build directories separate by platform, compiler, standard library,
build type, and sanitizer configuration. Inspect the cache and source checkout
before reusing a directory; stale settings or binaries do not validate the
current source. Keep documentation virtual environments specific to their
Python installation and platform, and recreate them if that installation
changes incompatibly.

## Focused checks and result reporting

For a focused color change, build and run the registered color target from
the library checkout root:

```sh
cmake --build build --target color-test --parallel 4
ctest --test-dir build -R '^color-test$' --output-on-failure
```

Use the build directory configured for the intended toolchain. Include related
wide-character, formatting, stream, ownership, or package checks when affected.
A focused pass establishes only that scope, not a full-suite pass. Broaden or
repeat checks when a change, failure, or unresolved concern justifies it.

Record the branch and full SHA, toolchain and standard library, build type,
options, commands, results, and individual skips. A successful CTest entry or
CI job can contain skipped Google Test cases. Inspect detailed output when
coverage is uncertain, and distinguish tests that passed from tests that
could not build or did not run. Distinguish observed results from reports by
others. CTest's `Testing/Temporary/LastTest.log` contains test output;
compiler diagnostics belong to the build output.

## Documentation checks

Python 3 and Doxygen must be available when configuring the documentation
target. From the library checkout root, use the documented commands:

```sh
cmake -S . -B build
cmake --build build --target doc
```

The target creates `build/doc-venv`, installs the hash-pinned packages from
`support/doc-requirements.txt`, and uses `support/mkdocs-pages.yml` to build the
user guide at `build/doc-html/index.html`, including the API reference at
`build/doc-html/ref/index.html`. The local MSYS2 documentation build uses
Python 3.14.10 and the guide workflow selects Python 3.14. MkDocs is pinned
to 1.6.1. Reuse a compatible environment and reinstall from
the pinned requirements when dependency inputs change. Do not invoke release
or publication tooling merely to build the guide.

Build the guide after changes to API comments, Markdown, or reference rendering.
Library tests alone do not verify generated documentation. Doxygen can interpret
comment wrapping as list syntax; verify affected declarations and examples in
the generated HTML. The `::: name` reference blocks and `!!! note` blocks are
MkDocs syntax, so their appearance in raw GitHub Markdown does not establish
whether they render correctly. A successful guide build establishes generation,
not visual review or deployment; record those checks separately.

## CharLatin1 candidate validation

`ref/CharLatin1` starts from `dev` at
`3fa0c46ac168a92773623a967a3f7049f53ae07c`. The candidate's local and pushed tips
match at `5157370171d8b3253763ed73c44b3cf123dabf2d`. Its sole parent is
`72f6ac0d7a8178b2a0f15593fcf202ac12ddf0fa`. The squash tree
`23a954a21f1bbefb6bef0493e0feb7bd481db320` exactly matches
`review/CharLatin1` at `a6f817a3975e08abff085b6bbe2634afcad8a302`.
All nine platform configurations and the guide build passed for this exact
candidate commit, including GCC ASan/UBSan.

| Workflow                                                                  | Configurations                                                             | Result     |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---------- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50316238462)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50316313490)       | LLVM 20/libc++ Debug and Release                                           | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50316276129)     | MSVC v143 x64 Debug and Release                                            | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50316364262) | Python 3.14 guide build                                                    | 1/1 passed |

These were manually dispatched feature-branch workflows. Guide publication
was skipped as configured. The candidate was squash-merged into `dev` at
`5767446`, then amended at `704e0db` to restore the concrete styled-text
aliases. See [current dev validation](#current-dev-validation).

On the staged squash tree, Linux GCC 14.2 with libstdc++, CMake 3.31.6,
Debug, C++23 required, `TJG_TEST=ON`, and `TJG_WERROR=ON` passed all 27
CTest entries, including package relocation. No Google Test skips were
reported. The guide built locally with Doxygen 1.9.8 and the pinned Python
packages. The separate test and guide build directories used these commands.

```sh
cmake --build /tmp/color-check -j3
ctest --test-dir /tmp/color-check -j3 --output-on-failure
cmake --build /tmp/color-doc-build --target doc
```

The new tests reject a vector directly on the right of styled `+`, `+=`,
and `tjg::append()` and verify that an explicit UTF-16 view preserves an
embedded null during UTF-8 conversion. During review, a separate local
probe round-tripped all Unicode scalar values through UTF-8 and UTF-16
and checked malformed input in all three UTF encodings. Generated table
values matched the previous data after accounting for type changes.

### Narrow output linker checks

On `5157370`, compile a small consumer including `<tjg/color.hpp>` with
GCC 14.2, `-std=c++23 -O2`, the Debug archive above, and `-Wl,-Map=map`.
Inspect archive members in the map and table symbols with `nm -SC`.
Use `tjg::println("{:8}", arg)` with one argument per executable.

Plain `"ok"`, `bold("ok")`, `styled_text{"ok"}`, and `wrapped("ok")`
did not pull in the library's Unicode tables. The control `bold(u8"ok")`
linked the grapheme and Unicode objects and included the width and
printability tables. These are focused Linux observations. A permanent
linker regression check and coverage of other toolchains remain open.

### Earlier CI baseline

The earlier candidate `72f6ac0` includes the
Latin-1 transcoder, standalone formatting and printing, color integration,
the unified runtime argument-store and printing APIs, encoding-aware append
and styled-text construction, and the defaulted `styled_text` alias template.

All nine platform configurations and the guide build passed on December 17
for this exact candidate commit, including GCC ASan/UBSan.

| Workflow                                                                  | Configurations                                                             | Result     |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---------- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50178402610)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50178437047)       | LLVM 20/libc++ Debug and Release                                           | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50178364598)     | MSVC v143 x64 Debug and Release                                            | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50178464807) | Python 3.14 guide build                                                    | 1/1 passed |

These were manually dispatched feature-branch workflows. Guide publication
was skipped as configured. No integration into `dev` has been recorded.

The local source tree for the initial alias-template change passed all 27
CTest entries with MSYS2 GCC 16.2, Debug, C++23, `TJG_TEST=ON`, and
`TJG_WERROR=ON`, including the package installation test. All nine demo
sources passed GCC syntax checking with `-Wall -Wextra -Werror` after the
literal and deduction simplifications. Separate builds and byte-for-byte
output comparisons passed for `WrapTable`, `TableDemo`, `TableDemoOstream`,
and `Tagged`. Terry previously confirmed that the existing screenshots
match the revised programs.

After the MSVC test workarounds, the three affected local CTest entries
(`styled-text-test`, `allocation-noexcept-test`, and
`allocation-noexcept-enabled-test`) passed with the same MSYS2 configuration,
and the guide built successfully. The CI table above covers `72f6ac0`
with these workarounds.

The transcoding test covers all 256 Latin-1 bytes, cross-encoding conversions,
embedded nulls, unrepresentable Unicode scalars, and malformed UTF input.
The new `format-test` covers all five output encodings, debug and numeric
character presentation, dynamic width/precision, standard-format
interoperability, runtime patterns and reusable argument stores, and
Latin-1 versus UTF-8 printing. The `color-tjg-format-test` covers all 25
source/destination combinations for styled text, `styled()`, and
`wrapped()`, and checks nested styles, runtime printing, default writer
selection, and wide formatting through a narrow SGR or HTML writer.
Invalid format specifications were also rejected in compile-time syntax
checks of all five character types on the initial formatting implementation.

The append and mixed-character construction tests cover the supported
source/destination encoding combinations, embedded nulls, style-tree
preservation, and the rejection of implicit conversion to Latin-1.
The alias-template test covers default construction, literals, strings,
string views, and styled-text copies for all five character types.

MSVC Debug on `acafc71` reported C4702 in the precision parser of
`format_specs.hpp`. For character formatting, the nonreturning rejection
left the subsequent precision parsing unreachable. Commit `682db5b`
puts that parsing in the other `if constexpr` branch. Both Windows
configurations passed for the fix
([workflow](https://github.com/tjgolubi/color/actions/runs/50148192694))
and `72f6ac0`.

MSVC 19.44 reported C2641 for declarations of `styled_text` without an
initializer on `bc2b6e7` ([workflow](https://github.com/tjgolubi/color/actions/runs/50175459698)).
The unconditional zero-argument deduction guide in `ad95fc2` did not fix
that compiler failure ([workflow](https://github.com/tjgolubi/color/actions/runs/50176928665)).
`72f6ac0` keeps the guide and uses an explicit `styled_text<>` specialization
for the two affected test declarations under MSVC, with Clang excluded from
the guard. The tests continue running and retain default deduction coverage
on other compilers. Both Windows configurations passed at `72f6ac0`.
The amended `dev` restores the concrete aliases and removes these guards.

The TransformSpans integration retains the existing styled transcoding
implementation from CharLatin1 and adds the reconciled tests and reference.
The combined branch passed CI with the Latin-1 rules.

## Taskwarrior beta validation

The local and pushed `beta/TaskWarrior` tips match at
`c36d8cbc8f4fb108be3f17adf1ac24d4e69110a6`, a merge commit with parents
`59ed0307113cce3a0faf327912009b8165a560ea` (previous beta) and
`951232fd8877120b2c0578e34e54ec85e0887493` (`feat/TransformSpans`).
It retains `feat/NewBs` at `e0d8aec54c16a0a08d963f28ec7c18c2f0e9a577`.
The merge tree is `53b1fa0d172252bd9002ccd72441e2f5ae0e96a7`.

All nine platform jobs and the guide build passed on December 17 for the
exact combined commit, including the GCC ASan/UBSan job.

| Workflow                                                                  | Configurations                                                             | Result     |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---------- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50060052457)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50060145317)       | LLVM 20/libc++ Debug and Release                                           | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50060086155)     | MSVC v143 x64 Debug and Release                                            | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50060183935) | Python 3.14 guide build                                                    | 1/1 passed |

All platform jobs completed their build and test steps. Guide artifact
upload and publication were skipped as configured. No separate local
test run for the combined tree has been recorded. The beta is ready for
Taskwarrior refactor team evaluation.

## TransformSpans candidate validation

The local and pushed `feat/TransformSpans` tips match at
`c7b236d22992ef6f005ab01e97961769c7324501`, tree
`657f57f28d3daeb9e97ba030824f02e4d7cbeab5`, based on `e990828`.
Its three rebased commits are `705fb14`, `e4b3742`, and `c7b236d`.
The original candidate is preserved on `backup/TransformSpans` at `951232f`.
The squash into `dev` at `a93d18d` has the identical tree.

All nine platform jobs and the guide build passed for `c7b236d`.

| Workflow | Configurations | Result |
| --- | --- | --- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50433910600) | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50433952530) | LLVM 20/libc++ Debug and Release | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50433933902) | MSVC v143 x64 Debug and Release | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50433970812) | Python 3.14 guide build | 1/1 passed |

The manual guide workflow skipped publication. During the first rebase onto
amended `dev` at `704e0db`, four conflicts in `styled_text.hpp` were resolved
by retaining the callback changes and the existing CharLatin1 API. Four
focused CTest entries passed. The second commit retained the existing styled
transcoder and added the reference and tests. Two transcoding tests failed
because the fixtures assumed lossless conversion from `char` and treated
Latin-1 bytes as malformed UTF-8. The test fix accounts for substitution
in the source encoding, uses `char8_t` for split malformed UTF-8, and checks
the Latin-1 interpretation of the same byte values. It passed all 27 local
CTest entries and Clang syntax checking before the rebase onto `e990828`.
The guide had built successfully before this test-only correction. The CI
table above applies to the final rebased SHA.

The original `feat/TransformSpans` tip at
`951232fd8877120b2c0578e34e54ec85e0887493` added styled UTF transcoding
since `c728d405d6518b51d8bcce7020e81e599c22a6e9`. Its committed tree
is `18df914626a3e6a221c212a568636ca26286ac4d`. All 25 local CTest entries
and the guide build passed on its final source tree with `./build.bash`,
using MSYS2 GCC 16.2 in Debug C++23 mode with warnings treated as errors.
No Google Test skips were reported. The new regressions exercise all 25
source/destination character-type combinations, the complete style tree,
empty spans, embedded NULs, malformed UTF, and source preservation.
No separate CI runs were found for `951232f`. Its changes passed CI as
part of the combined beta commit above.

The preceding TransformSpans commit at
`c728d405d6518b51d8bcce7020e81e599c22a6e9` passed all nine platform jobs
and the guide build for that exact SHA, including the GCC sanitizer job.

| Workflow                                                                  | Configurations                                                             | Result     |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---------- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50051307169)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50051407886)       | LLVM 20/libc++ Debug and Release                                           | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50051341017)     | MSVC v143 x64 Debug and Release                                            | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50051447848) | Python 3.14 guide build                                                    | 1/1 passed |

Guide artifact upload and publication were skipped as configured for the
feature branch. Local validation of the preceding commit also passed all
25 CTest entries and built the guide using `./build.bash`.

The styled-text regressions exercise span and unit callbacks across all five
character types, inherited and absolute styles, the selection of the
two-argument callback, span-local UTF graphemes, preservation of shared
strings and cached views, empty replacements, and callback exceptions.

## Backslash codec candidate validation

The local and pushed `feat/NewBs` tips match at
`93d6fd38c2469b619565e483c28306ed72c67e4b`, tree
`619c197cec9b8a589a46782dde31e315539ac81a`. The branch is rebased onto
amended `dev` at `704e0db`, with commits `25636fc`, `cd89bde`, and
`93d6fd3`. The last commit cherry-picks the exact source patch from
`a9d0865`, using `char32_t` for code points and the shared
`unicode::invalid_code_point` sentinel for decoding errors. The original
candidate `e0d8aec54c16a0a08d963f28ec7c18c2f0e9a577` remains on
`backup/NewBs` and in the earlier Taskwarrior beta.

All nine platform jobs and the guide build passed for the rebased SHA.

| Workflow | Configurations | Result |
| --- | --- | --- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50430788976) | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50430836004) | LLVM 20/libc++ Debug and Release | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50430810565) | MSVC v143 x64 Debug and Release | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50430855195) | Python 3.14 guide build | 1/1 passed |

These manual workflows skipped guide publication as configured. The first
rebase at `624e8ba` passed all 28 local CTest entries and built the guide.
After the code-point changes at `a9d0865`, the codec, allocation policy,
and standalone-extension checks passed (five CTest entries). The repeat
rebase from `backup/NewBs` and cherry-pick preserved the code-point patch
exactly. The current CI table establishes validation of the pushed SHA.

The initial codec commit `be65a969aa8b3988fb0491de53d5ae0507254c75`
passed its [guide build](https://github.com/tjgolubi/color/actions/runs/50035009058),
with publication skipped as configured. Its
[Windows run](https://github.com/tjgolubi/color/actions/runs/50034909250)
failed in both configurations on MSVC C4702 (unreachable code). The fix
makes mutually exclusive `if constexpr` branches explicit and uses
`std::for_each_n` for output code units so the always-throwing iterator in
the regression test avoids an unreachable loop increment diagnostic.
Both Windows configurations passed on the current candidate. The earlier
guide result applies only to the initial commit.

At the original candidate, all 26 local CTest entries passed using MSYS2
GCC 16.2, Debug, C++23, `TJG_TEST=ON`, and `TJG_WERROR=ON`.
No Google Test skips were reported.
The local test tree `e4bc42fddc3dc2899753d11034f97e1f8a4acf20` matches the
pushed candidate tree. The local test commands were:

```sh
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

Focused codec checks:

```sh
cmake --build build --target bs-decode-test bs-encode-test --parallel 4
ctest --test-dir build -R '^bs-(decode|encode)-test$' --output-on-failure
```

The codec tests cover escape grammar, policies, character-type conversion,
offsets and resumption, constant evaluation, and iterator exceptions. The
full suite also checks allocation policies, disabled exceptions, and the
installed package. The original candidate is included in `beta/TaskWarrior`,
where the combined tree passed the guide build and platform tests.
The squash into `dev` at `e990828bb4830df814fd9612cdee8913f620e051`
has the identical candidate tree. Its
[Linux](https://github.com/tjgolubi/color/actions/runs/50433209165),
[macOS](https://github.com/tjgolubi/color/actions/runs/50433209202), and
[Windows](https://github.com/tjgolubi/color/actions/runs/50433209056)
jobs all passed, including GCC ASan/UBSan. The
[guide workflow](https://github.com/tjgolubi/color/actions/runs/50433209195)
built and published the guide.

## Table formatter validation

On `feat/Table` at `c310a0e`, all 29 local CTest targets passed with GCC
in Debug mode and warnings treated as errors. The eight cases in
`test/table-test.cc` cover layout, wrapping, truncation, Unicode, styles,
streams, dynamic dimensions and specifications beyond the cache.

Run the focused target with `ctest --test-dir build -R '^table-test$' -V`.
The guide built locally and the examples matched their documented output.
The link map for the narrow-only demo showed only the format, table and
narrow word-wrap objects from the library. No Unicode tables were linked.
The final rebased candidate at
`7026fbc9bbcd90d7bbc456a4ca6a421b52a9833a` is based on `c6f8ff1`.
All nine platform jobs passed, including GCC ASan/UBSan.

| Workflow | Configurations | Result |
| --- | --- | --- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50503215771) | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50503233726) | LLVM 20/libc++ Debug and Release | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50503196231) | MSVC v143 x64 Debug and Release | 2/2 passed |

The [guide build](https://github.com/tjgolubi/color/actions/runs/50501992368)
passed on the earlier candidate `a197f3e` with publication skipped as
configured. Its [Windows workflow](https://github.com/tjgolubi/color/actions/runs/50501964805)
reported C2015 for a box-drawing character literal. Commit `825e244`
uses Unicode escapes in the formatter and tests. The next
[Windows workflow](https://github.com/tjgolubi/color/actions/runs/50502582186)
reported C4702 in the fill parser with warnings treated as errors.
Commit `7026fbc` places Unicode decoding in the explicit `else` branch
of `if constexpr`, resolving both Windows configurations. The nine table
regression cases passed locally after each fix.

A focused footprint comparison on the developing table feature used
MSYS2 GCC 16.2 and the unoptimized Debug archive. Stripped AutoTable
variants occupied 656,896 bytes with Latin-1 and 752,640 bytes with UTF-8.
The narrow link map excluded the Unicode grapheme and wrapping objects.
These measurements depend on the compiler, build flags, and demo source.

## TableSpec validation

The candidate `feat/TableSpec` at
`8d21d7e8c556236a3245617123efa72c5887c13f`, tree
`fd2fff9a3a51fc229317020a99072812b20d7601`, passed all nine platform
configurations and the guide build.

| Workflow                                                                  | Configurations                                                             | Result     |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---------- |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50670697725)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan | 5/5 passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50670736484)       | LLVM 20/libc++ Debug and Release                                           | 2/2 passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50670715456)     | MSVC v143 x64 Debug and Release                                            | 2/2 passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50670757099) | Python 3.14 guide build                                                    | 1/1 passed |

All 29 CTest entries passed locally for indentation-aware measurement and
the new table specifications. The subsequent numeric punctuation change
passed the focused word-wrap, table, tagged, and string-utility suites.
The guide built after both changes. Tests cover the five measurement
overload encodings, explicit and dynamic bounds, natural widths, forced
minimums, truncation, and punctuation between digits.

The feature fast-forwarded onto `dev` at `8d21d7e`, where all nine
platform jobs and guide publication also passed. The first amended commit
`ff52c74` incorporated demo and documentation changes and passed all eleven
CI jobs. The second amendment adds TableDemoAuto and its documentation.
Its independent CI results are recorded below.

## Current `dev` validation

Verified for `dev` commit `a5cc7f9d14c2e0406b3c8b7110c24ef7207835eb`,
tree `a5e0d0e6e900866b456ba50d6c5f495a1d23bbbc`. It amends the
TableSpec integration to include the revised demos, documentation, and
AutoTable screenshot, including the new TableDemoAuto program.
Its parent is `5dabf330443952b976039e7d3a68249f11e78cc8`.
All nine platform jobs passed. The guide built and published to GitHub Pages.

| Workflow                                                                  | Configurations                                                             | Jobs | Result |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ---: | ------ |
| [Linux](https://github.com/tjgolubi/color/actions/runs/50681025282)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan |    5 | Passed |
| [macOS](https://github.com/tjgolubi/color/actions/runs/50681025307)       | LLVM 20/libc++ Debug and Release                                           |    2 | Passed |
| [Windows](https://github.com/tjgolubi/color/actions/runs/50681026129)     | MSVC v143 x64 Debug and Release                                            |    2 | Passed |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/50681025278) | Python 3.14 build and GitHub Pages publication                             |    2 | Passed |

The platform jobs configure, build, and run the TJG suite in C++23 mode
with warnings treated as errors. Matrix fail-fast is disabled. The results
apply to this exact commit.

All five dashboard demos built locally with warnings as errors and
produced identical plain-text output. TableDemoAuto builds through the
demo Makefile and its new guide section and cross-references were verified
in the generated HTML. AutoTable built and ran with the
revised example, and the guide's generated image matched the new
`demo/AutoTable.png` byte for byte.

The original table squash `5dabf33` has the identical tree
`953d277746f4548b1549e9905942eda829f90fe9` as `7026fbc` and passed all
nine platform jobs and guide publication.

The preceding `fix/Tagged` change passed the local tagged regression
suite and guide build. It allows emphasis-only shorthand tags and
preserves validation for color tags.

The earlier Throw refactor at `fe45dce` passed all nine platform jobs
and guide publication. The local refactor passed all 28 CTest entries and
the guide build using `build.bash` on MSYS2 GCC 16.2. An isolated
`-fno-exceptions` probe verified
that `Throw()` emits the caller's file and line and the exception message
before terminating.

The preceding TransformSpans integration at
`a93d18d6e9ea54245d44f9e84f3473f7baadfb2d`, tree
`657f57f28d3daeb9e97ba030824f02e4d7cbeab5`, exactly matches the tested
`c7b236d` candidate tree. All nine platform jobs passed on
[Linux](https://github.com/tjgolubi/color/actions/runs/50434596272),
[macOS](https://github.com/tjgolubi/color/actions/runs/50434596381), and
[Windows](https://github.com/tjgolubi/color/actions/runs/50434596296).
The [guide workflow](https://github.com/tjgolubi/color/actions/runs/50434596271)
built and published the guide.

The preceding integrations passed CI at `e990828` (NewBs, see above) and
`704e0db4cfe66554d780ee86e172cecdb9e47109` (amended CharLatin1, tree
`241f115ff1a86b60c87ab325f3ece356b3a36c06`). On `704e0db`, all nine
[Linux](https://github.com/tjgolubi/color/actions/runs/50429192356),
[macOS](https://github.com/tjgolubi/color/actions/runs/50429192354), and
[Windows](https://github.com/tjgolubi/color/actions/runs/50429192376)
jobs passed, and the
[guide workflow](https://github.com/tjgolubi/color/actions/runs/50429192333)
built and published. The previous squash `5767446` had the exact candidate
tree `23a954a21f1bbefb6bef0493e0feb7bd481db320` and passed CI and guide
publication before the concrete aliases were restored.

The local source tree with restored aliases passed all 27 CTest entries and
the guide build on MSYS2 GCC 16.2, Debug, C++23 with warnings as errors. The
class-template deduction test also passed Clang syntax checking. All nine
demo sources passed GCC syntax checks, and the four revised demos built,
ran, and preserved their expected Unicode output.

The previous `dev` baseline `3fa0c46` also passed all nine platform jobs
and published its guide before the CharLatin1 integration.

The `try/Transform` candidate at `5ff7a32b22a9995347ab0bea5b40f7a17e9bcda6`
passed manually dispatched [Linux](https://github.com/tjgolubi/color/actions/runs/48863932940),
[macOS](https://github.com/tjgolubi/color/actions/runs/48863939058), and
[Windows](https://github.com/tjgolubi/color/actions/runs/48863944628) tests.
Its [guide build](https://github.com/tjgolubi/color/actions/runs/48863950061)
passed. Publication was skipped as configured for candidate branches. The
candidate tree and the integrated `dev` tree were identical.

The absolute-style fix passed all 25 local CTest entries before the squash.
The composition regressions check that an absolute receiver stays unchanged
under both member and free `overlay()` and `underlay()`. The styled-text
regression also checks that an absolute group and its children retain their
styles under an enclosing underlay.

Two earlier Linux Release jobs failed to link
`allocation-noexcept-test`. The inline styled-text copy constructor called
`cached_text()` from outside its defining translation unit, and the
optimized archive lacked a callable definition. The text-view commit
explicitly instantiates both character types. The fix passed all 24 local
MSYS2 GCC 16.2 Release CTest entries with `TJG_TEST=ON` and `TJG_WERROR=ON`,
and all nine platform CI jobs on `fix/TextView` at `1492e2e` before it was
folded into the text-view commit and verified again on `dev`.

The MeasureWrap MSVC fixes make the parser's compile-time branches explicit
and compare tag code units as unsigned values. Tests spell malformed UTF-8
as explicit code units and use source-encoding-independent Unicode fixtures.
Both MSVC configurations passed on the [candidate Windows run](https://github.com/tjgolubi/color/actions/runs/48490493914)
for `3e59821` and on the integrated `dev` commit.

The normalized RGB regression test exposed a constant-evaluation failure on
Clang/libc++ and MSVC when the implementation used `std::floor`. The guarded
positive-range cast preserves the quantization and supports constant evaluation
on all tested toolchains. Keep the compile-time regression check.

The MeasureWrap candidate at `3e59821` passed all 24 local CTest entries
with MSYS2 GCC 16.2. The standalone test checks that file printing suppresses
SGR from style values, styled arguments, styled text, and wrapped text when
the default writer is active. String-stream tests exercise the selected
writers and stream formatting settings. The package test installs and
relocates the archive and builds installed-package consumers.

The Ubuntu and Windows runners used CMake 3.31.6 when a 4.0 minimum blocked
configuration. The current 3.31 minimum works with their preinstalled CMake.

## StringUtil candidate validation

The manually dispatched runs below used `try/StringUtil` commit
`d85616e0d1341050c8a8388817fcd0a11e9d6cdd`. All nine platform jobs and the
guide build passed.

| Workflow                                                                  | Configurations                                                             | Passed jobs |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------------- | ----------: |
| [Linux](https://github.com/tjgolubi/color/actions/runs/48684275897)       | GCC 14 and Clang 20/libc++ Debug and Release, plus GCC 14 Debug ASan/UBSan |           5 |
| [macOS](https://github.com/tjgolubi/color/actions/runs/48684279577)       | LLVM 20/libc++ Debug and Release                                           |           2 |
| [Windows](https://github.com/tjgolubi/color/actions/runs/48684284048)     | MSVC v143 x64 Debug and Release                                            |           2 |
| [Color guide](https://github.com/tjgolubi/color/actions/runs/48684288233) | Python 3.14 guide build                                                    |           1 |

The branch guide run skipped Pages publication as expected. On `06d63e1`,
both Windows configurations stopped at MSVC C5321 in
`test/strutil-test.cc`. The candidate fix spells malformed UTF-8 fixtures as
explicit `char8_t` code units, preserving the bytes under test.

The local GCC 14 Debug build of the styled utility implementation passed all
25 CTest entries, including installation and relocation of the package. The
strict guide build passed, both guide examples compiled and ran, and Doxygen
emitted all 15 styled overloads. A local data check passed 65,305 Unicode 18
casing, folding, and normalization cases for both plain and styled text in
each UTF encoding. The focused `strutil-test` passed locally with the final
fixture fix. The workflow table above records validation for the exact
pushed tip.

## Focused word-wrap validation

Run the wrapping tests with the following commands.

```sh
cmake --build build --target word-wrap-test --parallel 4
ctest --test-dir build -R '^word-wrap-test$' --output-on-failure
```

Tests cover the four-column minimum and hanging indent. The code-unit cases
exercise ASCII break rules. The Unicode cases cover grapheme widths, soft
hyphens, ideographic breaks, and U+00A0 preservation and fallback. The wrap
measurement tests compare all four result fields across UTF-8, UTF-16, and
UTF-32. The formatter tests cover field padding, precision, and wide output.
The tagged tests cover literal recovery, nested styles, and UTF-32 tag names.

Unicode table regeneration is separate from the normal build. See
`support/unicode/README.md` for downloading missing inputs and regenerating
the display-width, printability, and wrap tables. The wrap table uses Unicode
18.0.0 `LineBreak.txt` for the Ideographic (`ID`) class. The same generated
file supplies Letter, Number, and Mark ranges for shorthand boundaries.

The runtime refactor introduced an unconditional `constinit` test for default
styled text. GCC 14 rejected the initializer and MSVC Debug reported storage
allocated during constant evaluation. Both failures preceded wrapping.
Commit `0166d32` removed that test. The default constructor retains
`constexpr` and `noexcept`. Tests check nonthrowing construction and empty
values for both character types. Portable `constinit` is outside the
guarantees tested for this owning type. Both local allocation-policy targets
passed after the change.

During the preceding archive refactor, the full local build passed all 22
then-registered CTest entries. A separate archive build with
`-fno-exceptions -DTJG_NOEXCEPT_UNLESS_BAD_ALLOC=noexcept` linked and ran
`test/noexception-test.cc`. Use matching flags for library and consumer
when verifying that configuration. No wrapping benchmark was recorded.

## API reference baseline and source links

The API reference is maintained in `doc/ref/` on `dev`.

The strict MkDocs builds use the following command from the MSYS2 shell
with `/usr/bin` on PATH:

```sh
PYTHONPATH="$PWD/support/python" \
TJG_DOXYGEN="$(command -v doxygen)" \
TJG_DOXYXML="$PWD/build/doxyxml" \
build/doc-venv/bin/python -m mkdocs build --strict \
  --config-file support/mkdocs-pages.yml \
  --site-dir "$PWD/build/doc-html" --no-directory-urls
```

`PYTHONPATH` supplies the repository's custom C++ mkdocstrings handler.
Installing base `mkdocstrings` alone does not supply that handler. Use the
pinned documentation environment and the configured build target or the
environment above; see `support/color-pages.md` for troubleshooting.

At the API reference baseline, the source-title check passed for 173 linked
declaration titles, with four topic titles unchanged and no updates needed:

```sh
python support/reference-source-links.py \
  --revision 92039b88e7f226935de41ed533b8601ddeff5517 --check
```

That SHA is the committed source revision used by the existing permalinks,
not the current runtime-library commit. This is a recorded baseline check;
do not use that command with XML generated from the refactored source as
proof that the older revision matches. Do not regenerate the links against
a new revision without refreshing and matching the Doxygen XML first.
The earlier temporary generated-HTML audit script is no longer present;
the final pre-commit check established source-title mappings and strict
generation, not a fresh exhaustive HTML-link or visual review.

To preview locally, use the same handler environment and replace the MkDocs
`build` command with `serve --config-file support/mkdocs-pages.yml`. Follow
the URL printed by MkDocs.

Build a feature-branch guide locally or by manually running the Color guide
workflow for that branch. GitHub Pages publishes from pushes to `dev`.

## Demo comparisons

From the library checkout root, `make -C demo WrapTable && ./demo/WrapTable`
builds and runs the wrapping demo. `make -C demo run` builds and runs all
eleven demos. `make -C demo TableDemoAuto && ./demo/TableDemoAuto` runs
the automatically formatted dashboard.
`make -C demo Tagged && ./demo/Tagged` runs the tagged-prose
demo. `Result42Compare`
and `TableDemoFmt` require a built copy of {fmt}. The Makefile builds and links the
color archive, using `TJG_BUILD=../build` and `TJG_LIB=$(TJG_BUILD)/libcolor.a`
by default. Use a matching compiler and standard library for archive and demos.
The individual standalone targets use the C++ standard library, with {color}
where applicable. The dashboard examples include the final cyan Request ID
and plain suffix, and the original
cropped screenshot is `demo/TableDemo.png` (1480 × 440). Keep comparisons clear
and idiomatic, with corresponding style names and sections where appropriate.

## User-guide publication

The GitHub Pages guide is published by `.github/workflows/doc.yml`. The
workflow builds on pushes to `dev` and manual dispatch. Pushes to `dev`
also upload the guide artifact and run the dependent Pages deployment.
Deployments are serialized without cancelling an active publication.

The guide build, artifact upload, and Pages deployment succeeded for the
current `dev` commit. The published
[`println()` reference](https://tjgolubi.github.io/color/ref/color/println.html)
covers all three destinations, including the ostream overload without a
whole-message style. The [styled output guide](https://tjgolubi.github.io/color/print.html)
explains terminal detection, encoding selection, and qualified `tjg::println()`
calls to an ostream.
Publication instructions are in `support/color-pages.md`.

## Workflow triggers

Linux, macOS, Windows, and Color guide run automatically on pushes to
`dev`. To test a feature branch, choose the workflow in GitHub Actions,
select **Run workflow**, and choose the branch. Existing branches need the
updated workflow definitions to inherit the manual trigger and the narrower
push scope. Check the run's head SHA against the candidate being verified.

CodeQL and lint use manual dispatch. Scorecard retains manual dispatch,
its schedule, and its branch-protection trigger. These checks are outside
the platform and guide results above.

## Maintaining this document

Keep the current build procedure, verified baseline, and relevant limitations
here. When a failure is investigated, retain the actionable cause, remedy, and
reason where they remain useful. Replace superseded results rather than
accumulating a chronological history. Match local, GitHub, and workflow full
SHAs before citing CI; inspect every applicable job and record intentional
coverage gaps. Check CI on demand.
