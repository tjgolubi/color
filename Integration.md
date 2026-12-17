# Using {color} styling from Make and CMake

{color} is a standalone C++23 library with a static archive. It uses
`std::format` and `std::print`, with styling APIs in `tjg::color` and
plain-text utilities in `tjg`. Headers live under
`include/tjg/` and are included as `<tjg/...>`. Use a C++23 compiler and
standard library with working `<format>` and `<print>`.

## Select the headers

| Header | Use |
| --- | --- |
| `<tjg/color/colors.hpp>` | RGB, terminal, cube, and grayscale colors, plus conversions and blending. |
| `<tjg/color/text_style.hpp>` | Combine colors and emphasis into a style. |
| `<tjg/color.hpp>` | Formatting, printing, stream insertion, selectable writers, and SGR tools. |
| `<tjg/color/styled_text.hpp>` | Compose, edit, align, measure, and wrap styled text. |
| `<tjg/strutil.hpp>` | Classify, split, trim, match, case-convert, or align plain text. |
| `<tjg/display_width.hpp>` | Measure plain-text display columns and iterate over display symbols. |
| `<tjg/word_wrap.hpp>` | Measure and wrap plain text. |
| `<tjg/utf_transcode.hpp>` | Convert between Latin-1 and UTF encodings. |
| `<tjg/strip_ansi.hpp>` | Strip ANSI escape sequences from strings. |
| `<tjg/bs_codec.hpp>` | Encode and decode backslash escapes with optional encoding and error policies. |
| `<tjg/inline_buffer.hpp>` | Fixed-capacity character buffers with inline storage. |

See the [utility reference](doc/ref/util/index.md) for the plain-text APIs
and the [styled-text reference](doc/ref/color/styled_text/index.md) for
their styled counterparts.

## Example application

```cpp
#include <tjg/strip_ansi.hpp>
#include <tjg/color.hpp>

#include <print>

int main() {
  const auto green = tjg::color::fg(tjg::color::term_color::green);
  tjg::println(tjg::color::bold(), "Hello, {:>8}!", tjg::color::styled("world", green));

  const auto message = tjg::color::format(green, "Result: {}", 42);
  std::println("{}", tjg::strip_ansi(message));
}
```

The first line is bold, with the aligned field in green. The second line is
plain text. `tjg::color::styled(value, style)` uses the wrapped value's formatter,
so width, alignment, and precision work as they do for the value on its own.
It borrows the value, which must remain alive whenever the argument is
formatted.

Style-taking `tjg::color::format`, `format_to`, `print`, and `println` accept
standard format strings. The runtime variants take argument packs from
`std::make_format_args` or, for wide formatting, `std::make_wformat_args`.
Keep the referenced arguments alive while using the pack. Use positional
arguments for dynamic width and precision, as in `"{0:>{1}.{2}}"`.

Invalid runtime format strings throw `std::format_error`. Backslash decoding
with `tjg::bs_decode()` preserves undecodable escapes. Use `tjg::bs_decode_to()`
with a strict policy to throw on malformed or out-of-range escapes. See the
[codec reference](doc/ref/util/index.md#tjgbs_codechpp) for details.

## SGR output

An ANSI-capable terminal interprets SGR sequences. The default writer
emits SGR for terminal print destinations. {color}'s print functions use
plain text for non-terminal destinations when the default writer is active.
Formatting and direct stream insertion use the selected writer.
Use `tjg::strip_ansi` on an already formatted SGR string to get plain text.
See the [styled output guide](doc/print.md) for writer selection and
concurrent output.

## Use Make

Build the archive with CMake. Save the example as `hello.cpp` and point
`TJG_ROOT` and `TJG_LIB` at the source checkout and the built archive.

```makefile
CXX = g++
TJG_ROOT ?= /path/to/checkout
TJG_LIB ?= $(TJG_ROOT)/build/libcolor.a
CPPFLAGS += -I$(TJG_ROOT)/include
CXXFLAGS += -O2 -std=c++23
LDLIBS += "$(TJG_LIB)"

hello: hello.cpp $(TJG_LIB)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@
```

On MSYS, use `make CXXFLAGS='-O2 -std=gnu++23'` with GCC so libstdc++'s
`<print>` has the stdio declarations it needs. See the
[demo README](demo/README.md) for the example programs.

## Build and install the standalone package

Use the repository root as the CMake source directory.

```bash
cmake -S . -B build/color-install \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local/tjg"
cmake --build build/color-install
cmake --install build/color-install
```

The package installs the static archive, `include/tjg/` headers, license notices, and package
configuration under `lib/cmake/tjg/` or the platform's configured library
directory. `TJG_INSTALL=OFF` disables installation rules.

## Use the installed package with CMake

Save the example as `hello.cpp` next to this `CMakeLists.txt`.

```cmake
cmake_minimum_required(VERSION 3.31)
project(tjg_hello LANGUAGES CXX)
find_package(tjg CONFIG REQUIRED)
add_executable(hello hello.cpp)
target_link_libraries(hello PRIVATE tjg::tjg)
```

Build against the installed headers and package.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/.local/tjg"
cmake --build build
./build/hello
```

`tjg::tjg` supplies the include directory and C++23 requirement. Use
`PUBLIC` when a library exposes TJG through its public headers. The
installed package can be moved to a different prefix without rebuilding it.

## Use TJG directly from a checkout

A parent CMake project can add the standalone project as a subdirectory.

```cmake
add_subdirectory(/path/to/checkout color-build)
add_executable(hello hello.cpp)
target_link_libraries(hello PRIVATE tjg::tjg)
```

With FetchContent, use `FetchContent_MakeAvailable` and link the same target.

## Run the tests

Run `./build.bash` from the checkout to build with GCC in Debug mode and run
the tests with warnings treated as errors. It uses `build/`.

To select a different compiler or generator, configure the project directly.

```bash
cmake -S . -B build/color-tests \
  -DTJG_TEST=ON -DTJG_WERROR=ON \
  -DCMAKE_CXX_STANDARD=23 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build/color-tests --parallel 4
ctest --test-dir build/color-tests --output-on-failure
```

`TJG_TEST` defaults to `OFF`. The test sources are in `test/`.
They use the Google Test submodule in `ext/gtest/`. Initialize it with
`git submodule update --init -- ext/gtest`. An installed `GTest` CMake
package can also supply Google Test when the submodule is unavailable. The
package test installs and relocates TJG, then builds a separate consumer with
`find_package(tjg)`.

The Linux, Windows, and macOS workflows build the standalone project in
C++23 Debug and Release configurations. Linux also runs an address and
undefined-behavior sanitizer build. Test configuration checks support for
`<format>`, `std::formattable`, and `<print>` by compiling a small program.
Pushes to `dev` trigger these jobs automatically. Use **Run workflow**
in GitHub Actions to test another branch.

## User guide sources

The [color user guide source](doc/index.md) lives in `doc/`. MkDocs builds
the guide directly from that directory and uses its index as the site's home
page.
