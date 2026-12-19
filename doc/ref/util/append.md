# `tjg::append`

Headers: `<tjg/utf_transcode.hpp>` or `<tjg/strutil.hpp>` for plain text,
and `<tjg/color/styled_text.hpp>` for styled text.

## Description

Appends the right-hand text to a mutable left-hand string or styled value
and returns a reference to the left-hand object.

For a Unicode destination, the source may use any of the five standard
character types. A source string, string view, or NUL-terminated string
is accepted. String and view operands preserve embedded nulls. The source
is converted to the destination's encoding using
[`utf_transcode()`](../color/utf_transcode.md).
Same-type appends preserve the original code units, and a Latin-1
destination accepts text of the same character type.

```cpp
std::u8string text = u8"Hello ";
tjg::append(text, u"世界");
```

For a styled destination, the operation is equivalent to its
[`operator+=`](../color/styled_text/basic_styled_text/operator-addition-assignment.md).
An appended styled value retains its stored styles and groups.

```cpp
using namespace tjg::color;
auto line = bold(u8"Status: ");
tjg::append(line, underline(u"東京"));
```

The result uses the destination's original character type. Explicitly
transcode a Unicode source before appending to a Latin-1 destination.
