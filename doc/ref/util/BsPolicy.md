# `tjg::BsPolicy`

Header: [`<tjg/bs_codec.hpp>`](index.md#tjgbs_codechpp).

## Synopsis

```cpp
template<typename Policy>
concept BsPolicy = requires {
  typename std::integral_constant<bs_kind, Policy::kinds>;
  typename std::integral_constant<bs_encoding, Policy::encoding>;
  typename std::integral_constant<bs_error, Policy::on_error>;
};
```

## Description

Constrains policy types used by [`bs_decode_to()`](bs_decode_to.md) and
[`bs_decode()`](bs_decode.md). A policy supplies compile-time constants
for `kinds`, `encoding`, and `on_error`, of the corresponding enumeration
types. The provided [`bs_policy`](bs_policy/index.md) template and
[`DefaultBsPolicy`](DefaultBsPolicy.md) alias satisfy this concept.
[`BsEncodePolicy`](BsEncodePolicy.md) extends it with an escape predicate.

## Template parameters

| Parameter | Description                       |
| --------- | --------------------------------- |
| `Policy`  | Type tested for policy settings.  |
