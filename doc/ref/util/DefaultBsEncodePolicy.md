# `tjg::DefaultBsEncodePolicy`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<TextCodeUnit OChar>
using DefaultBsEncodePolicy = bs_encode_policy<DefaultBsPolicy<OChar>>;
```

## Description

Combines the escape kinds, encoding and error mode from
[`DefaultBsPolicy`](DefaultBsPolicy.md) with the default encoder predicate.
The predicate selects control characters, double quotes and backslashes.

## Template parameters

| Parameter | Description            |
| --------- | ---------------------- |
| `OChar`   | Output code-unit type. |
