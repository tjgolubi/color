# [`operator==` for `tjg::color::basic_styled_text`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L156)

Type: [`tjg::color::basic_styled_text`](index.md).

Header: [`<tjg/color/styled_text.hpp>`](../index.md).

## Synopsis

```cpp
bool operator==(const basic_styled_text&, const basic_styled_text&);
```

## Description

Returns true when both values contain the same text with the same effective
style at every position. Grouping and the boundaries between runs with equal
styles do not affect the result.

Effective styles preserve whether they inherit from an enclosing style or
start from terminal defaults. Colors compare by their stored representation.
Values with no text compare equal. Comparing nested values may allocate
temporary traversal state.

## Compare the outermost style

```cpp
template<CharType Char>
auto equal_with_outer_style(const basic_styled_text<Char>& lhs,
                            const basic_styled_text<Char>& rhs) -> bool;
```

Returns false if the outermost styles differ. Otherwise, returns
`lhs == rhs`. Use this when the outermost style matters, such as when
formatting adds padding.

```cpp
using namespace tjg::color;
const auto red = bg(rgb::red);
const auto a = styled_text{"ab", red};
const auto b = styled_text{"a", red} + styled_text{"b", red};

bool same_content = a == b;                        // true
bool same_outer_style = equal_with_outer_style(a, b); // false
```

Both values format as `..ab` with `"{:.>4}"`. For `a`, the red background
covers all four characters. For `b`, only the letters have a red background
because the outermost group has no background of its own.

## Compare the tree

```cpp
template<CharType Char>
auto strictly_equal(const basic_styled_text<Char>& lhs,
                    const basic_styled_text<Char>& rhs) noexcept -> bool;
```

Compares the stored style and leaf text at each node and compares its
children in order using the same rule. This comparison requires matching
grouping, including the boundaries between leaves. It does not allocate.
