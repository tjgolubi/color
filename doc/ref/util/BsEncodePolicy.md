# `tjg::BsEncodePolicy`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<typename Policy>
concept BsEncodePolicy = BsPolicy<Policy> && requires(char32_t cp) {
  { Policy::should_escape(cp) } noexcept -> std::same_as<bool>;
};
```

## Description

Constrains encoder policy types. In addition to the settings required by
[`BsPolicy`](BsPolicy.md), the policy provides a non-throwing callable
`should_escape` which accepts a Unicode scalar and returns `bool`.

## Template parameters

| Parameter | Description                         |
| --------- | ----------------------------------- |
| `Policy`  | Type tested for encoder settings.  |
