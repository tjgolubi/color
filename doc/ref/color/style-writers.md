# Style writers

Header: [`<tjg/color.hpp>`](index.md).

The installed writer determines how styled formatting, printing, and stream
insertion encode text styles. Narrow and wide output have separate writer
selections. Both initially emit SGR and share a process-wide mutex.

## `scoped_style_writer`

```cpp
template<CharType Char>
class scoped_style_writer {
public:
  explicit scoped_style_writer(detail::style_writer<Char>& writer);
  ~scoped_style_writer();
};
```

Installs the borrowed writer and restores the previous selection on
destruction. The writer must outlive the guard. Destroy the guard on the
thread that constructed it, in reverse order of construction for nested
guards. The guard holds the writer mutex for its entire lifetime. It
cannot be copied or moved.

## `sgr_writer_adapter`

```cpp
template<typename Destination>
class sgr_writer_adapter {
public:
  explicit sgr_writer_adapter(Destination destination);
  operator Destination() const noexcept;
};
```

Class template argument deduction accepts `std::ostream&` or `std::FILE*`.
The constructor borrows the destination and installs a narrow SGR writer
for the adapter's lifetime. The conversion returns the borrowed destination,
which must outlive the adapter. Automatic suppression for redirected output
applies only to the initial SGR writer, so this adapter enables SGR
even when the destination is redirected.

## `html_writer_adapter`

```cpp
template<typename Destination>
class html_writer_adapter {
public:
  explicit html_writer_adapter(Destination destination);
  ~html_writer_adapter();
  operator Destination() const noexcept;
};
```

Class template argument deduction accepts `std::ostream&` or `std::FILE*`.
The constructor borrows the destination, installs a narrow HTML writer,
and opens a monospace block with `white-space:pre-wrap`. Destruction attempts
to close the block and restores the previous writer. The destination must
outlive the adapter.

The writer uses fixed RGB equivalents for palette colors and preserves
spaces and newlines in the block. Use `styled_text` for content that needs
HTML escaping. Format-string literals and ordinary arguments pass through
as supplied.

## `tagged_writer`

```cpp
namespace detail {
template<CharType Char>
class tagged_writer;
} // detail
```

Default-construct a `detail::tagged_writer<char>` or
`detail::tagged_writer<wchar_t>` and select it with `scoped_style_writer`.
It emits markup for [`tagged()`](styled_text/tagged.md), escaping literal
markup delimiters in styled text and keeping shared outer tags open across
style changes. The markup represents the effective colors and emphasis of
rendered spans. Parsing it reproduces those spans under default styling.
The original tree shape and absolute-style boundaries may differ.

Named RGB colors use their preferred spelling, including `cyan`, `magenta`,
and `light_gray` for values with multiple names. Other RGB values use
`#RRGGBB`. Terminal, cube, and grayscale colors retain their palette types
through `term_` names, `cubeRGB`, and `grayN`. The writer emits tags for
emphasis, including `<b>`, `<i>`, `<u>`, and `<s>`. Standalone
`text_style` values produce no tagged output.

See the [writer selection example](../../print.md#select-an-output-writer).
