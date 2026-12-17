# `tjg::bs_encode_policy`

Header: [`<tjg/bs_codec.hpp>`](../index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<BsPolicy Base, auto ShouldEscape = bs_escape_default>
struct bs_encode_policy : Base {
  static constexpr auto should_escape = ShouldEscape;
};
```

## Description

Extends a common [`bs_policy`](../bs_policy/index.md) with an encoder-specific
predicate. The resulting type satisfies [`BsEncodePolicy`](../BsEncodePolicy.md)
if the predicate is non-throwing, accepts `char32_t` and returns `bool`.

The common policy still controls available escape kinds, encoding and error
handling. A custom predicate selects representable characters to escape,
including whether literal backslashes are protected. Characters that cannot
be represented in the selected output encoding also require an escape.

## Template parameters

| Parameter      | Description                                |
| -------------- | ------------------------------------------ |
| `Base`         | Common policy satisfying `BsPolicy`.      |
| `ShouldEscape` | Escape predicate (default `bs_escape_default`). |

## Data members

| Name            | Description                               |
| --------------- | ----------------------------------------- |
| `should_escape` | Predicate accepting a Unicode code point. |

## Example

```cpp
using namespace tjg;
using policy = bs_encode_policy<DefaultBsPolicy<char>, bs_escape_controls>;
auto result = bs_encode<char, policy>("\\_\n"); // "\\_\\n"
```
