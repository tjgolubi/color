# Runtime formatting

Header: `<tjg/format.hpp>`.

## `make_format_args`

```cpp
template<tjg::TextCodeUnit Char = char, typename... Args>
auto make_format_args(Args&... args);
```

`tjg::make_format_args<Char>()` adapts the arguments for the selected
destination character type and stores the adapted wrappers. The store owns
those wrappers and borrows the original arguments. The arguments and text
they reference must remain alive while the store is used.

The store cannot be copied or moved because its native formatting argument
store may reference its own wrappers. Construct it directly in its final
location with `auto`. Its `get()` function returns a non-owning
`tjg::basic_format_args<Char>` view that is valid while the store remains alive.

The default character type is `char` (Latin-1). Specify `wchar_t`,
`char8_t`, `char16_t`, or `char32_t` for the corresponding Unicode result.

## `vformat`

```cpp
template<tjg::TextCodeUnit Char>
auto vformat(std::type_identity_t<std::basic_string_view<Char>> fmt,
             tjg::basic_format_args<Char> args)
  -> std::basic_string<Char>;
```

`tjg::vformat()` accepts either an argument store or its view. It validates
the runtime format string and returns a string whose character type matches
the store. Overloads with a leading `std::locale` use that locale.

```cpp
std::string name{"Caf\xe9"};
int count = 42;
auto args = tjg::make_format_args<char8_t>(name, count);

auto message = tjg::vformat(u8"{}: {}", args);
auto second = tjg::vformat(u8"{1}: {0}", args.get());
```

With `<tjg/color.hpp>`, the same argument store supports styled text,
`styled()`, and `wrapped()` alongside ordinary arguments.
Reuse the store with [`tjg::vprint()`](../color/vprint.md) to write the
formatted result using the appropriate output writer.
