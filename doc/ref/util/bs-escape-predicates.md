# Backslash escape predicates

The following constexpr functions from `<tjg/bs_codec.hpp>` can be passed to
[`bs_encode_policy`](bs_encode_policy/index.md).

```cpp
constexpr auto bs_escape_controls(char32_t cp) noexcept -> bool;
constexpr auto bs_escape_default(char32_t cp) noexcept -> bool;
constexpr auto bs_escape_single_quoted(char32_t cp) noexcept -> bool;
constexpr auto bs_escape_ascii(char32_t cp) noexcept -> bool;
```

| Predicate                 | Selects                                             |
| ------------------------- | --------------------------------------------------- |
| `bs_escape_controls`      | C0 and C1 control characters, including DEL.        |
| `bs_escape_default`       | Controls, double quotes, and backslashes.           |
| `bs_escape_single_quoted` | Controls, apostrophes, and backslashes.              |
| `bs_escape_ascii`         | Controls, backslashes, and non-ASCII characters.   |

An application can instead supply its own non-throwing predicate accepting
`char32_t` and returning `bool`. A predicate returning `false` for a literal
backslash allows the encoder to retain it unchanged. Such a choice may
affect round-trip decoding.
