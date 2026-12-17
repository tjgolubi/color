# [`tjg::color::styled_text`](https://github.com/tjgolubi/color/blob/92039b88e7f226935de41ed533b8601ddeff5517/include/tjg/color/styled_text.hpp#L175)

Header: [`<tjg/color/styled_text.hpp>`](index.md).

## Synopsis

```cpp
using styled_text = basic_styled_text<char>;
```

## Description

The narrow-character specialization of [`basic_styled_text`](basic_styled_text/index.md).
Use this type for Latin-1 text. It measures one column per code unit.
The standard narrow formatter passes its stored bytes through to the writer.
`tjg::format()` and the TJG print functions transcode the text according to
their format-string character type.
Use [`tagged`](tagged.md) to create styled text from inline markup.
