/// @file
/// Non-owning display symbol iteration and column measurement.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/utility.hpp>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

#include <cstddef>

namespace tjg {

namespace detail {

auto grapheme_prefix(std::u8string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;
auto grapheme_prefix(std::u16string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;
auto grapheme_prefix(std::u32string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;

template<TextCodeUnit Char>
constexpr auto sgr_prefix(std::basic_string_view<Char> text) noexcept
  -> std::size_t
{
  if (text.size() < 3 || text[0] != Char{'\x1b'} || text[1] != Char{'['})
    return 0;
  auto pos = std::size_t{2};
  while (pos < text.size() && text[pos] >= Char{'0'} && text[pos] <= Char{';'})
    ++pos;
  return pos < text.size() && text[pos] == Char{'m'} ? pos + 1 : 0;
} // sgr_prefix

} // detail

/// A code unit for char or wchar_t input, or one extended grapheme cluster
/// for UTF input.
template<TextCodeUnit Char>
struct display_symbol {
  std::basic_string_view<Char> text; ///< View of the symbol in the source text.
  std::size_t columns;               ///< Estimated display columns.
};

/// Returns the display width stored in a symbol.
template<TextCodeUnit Char>
constexpr auto display_width(display_symbol<Char> symbol) noexcept
  -> std::size_t
{ return symbol.columns; }

/// Counts code units in the narrow or wide range [first, last).
template<CharType Char>
constexpr auto display_width(const Char* first, const Char* last) noexcept
  -> std::size_t
{ return first == last ? 0 : static_cast<std::size_t>(last - first); }

/// Sums the display widths of the elements in [first, last).
template<std::input_iterator Iter, std::sentinel_for<Iter> Sentinel>
  requires requires(Iter it) { display_width(*it); }
constexpr auto display_width(Iter first, Sentinel last) -> std::size_t {
  auto columns = std::size_t{0};
  for (; first != last; ++first)
    columns += display_width(*first);
  return columns;
}

/**
 * Iterates over the original text without allocation. When SkipSgr is true,
 * complete SGR sequences are skipped between symbols. The input must outlive
 * the view and its iterators. For Unicode input,
 * any SGR must occur at a grapheme boundary.
 */
template<TextCodeUnit Char, bool SkipSgr = false>
class display_symbols
            : public std::ranges::view_interface<display_symbols<Char, SkipSgr>>
{
  std::basic_string_view<Char> _text;

public:
  /// Forward iterator over the display symbols in borrowed text.
  class iterator {
    std::basic_string_view<Char> _rest;
    display_symbol<Char>         _symbol{};

    constexpr void read() noexcept {
      if constexpr (SkipSgr) {
        while (const auto size = detail::sgr_prefix(_rest))
          _rest.remove_prefix(size);
      }
      if (_rest.empty()) {
        _symbol = {};
        return;
      }
      if constexpr (CharType<Char>) {
        _symbol = {_rest.substr(0, 1), 1};
      } else {
        const auto [size, width] = detail::grapheme_prefix(_rest);
        _symbol = {_rest.substr(0, size), width};
      }
    } // read

  public:
    using iterator_concept  = std::forward_iterator_tag; ///< Ranges category.
    using iterator_category = std::input_iterator_tag;   ///< Legacy category.
    using value_type        = display_symbol<Char>;      ///< Symbol value.
    using difference_type   = std::ptrdiff_t;            ///< Signed distance.

    /// Constructs a default iterator.
    constexpr iterator() noexcept = default;

    /// Starts at the first display symbol in the borrowed text.
    explicit constexpr iterator(std::basic_string_view<Char> text) noexcept
      : _rest{text}
    { read(); }

    /// Returns the current display symbol.
    constexpr auto operator*() const noexcept -> value_type { return _symbol; }

    /// Advances to the next symbol and returns this iterator.
    constexpr auto operator++() noexcept -> iterator& {
      _rest.remove_prefix(_symbol.text.size());
      read();
      return *this;
    }

    /// Advances to the next symbol and returns the previous iterator.
    constexpr auto operator++(int) noexcept -> iterator {
      auto previous = *this;
      ++*this;
      return previous;
    }

    /// Tests whether both iterators refer to the same remaining source range.
    friend constexpr bool operator==(const iterator& lhs,
                                     const iterator& rhs) noexcept
    {
      return lhs._rest.data() == rhs._rest.data()
          && lhs._rest.size() == rhs._rest.size();
    }
  }; // iterator

  /// Constructs an empty view.
  constexpr display_symbols() noexcept = default;

  /// Constructs a display-symbol view that borrows `text`.
  explicit constexpr display_symbols(std::basic_string_view<Char> text) noexcept
    : _text{text} {}

  /// Returns an iterator to the first display symbol.
  constexpr auto begin() const noexcept -> iterator { return iterator{_text}; }

  /// Returns the end iterator.
  constexpr auto end()   const noexcept -> iterator
  { return iterator{_text.substr(_text.size())}; }
}; // display_symbols

/// Borrows text and deduces its character type. Use <true> to skip SGR.
template<bool SkipSgr = false, TextCodeUnit Char>
[[nodiscard]] constexpr
auto make_display_symbols(std::basic_string_view<Char> text) noexcept
  -> display_symbols<Char, SkipSgr>
{ return display_symbols<Char, SkipSgr>{text}; }

/// Borrows a null-terminated string.
template<bool SkipSgr = false, TextCodeUnit Char>
[[nodiscard]] constexpr
auto make_display_symbols(const Char* text) noexcept
  -> display_symbols<Char, SkipSgr>
{ return make_display_symbols<SkipSgr>(std::basic_string_view<Char>{text}); }

/// Borrows the contents of an owning string.
template<bool SkipSgr = false, TextCodeUnit Char, typename Allocator>
[[nodiscard]] constexpr
auto make_display_symbols(
        const std::basic_string<Char, std::char_traits<Char>, Allocator>& text)
  noexcept
  -> display_symbols<Char, SkipSgr>
{ return make_display_symbols<SkipSgr>(std::basic_string_view<Char>{text}); }

/// Prevents a display-symbol view from borrowing a temporary owning string.
template<bool SkipSgr = false, TextCodeUnit Char, typename Allocator>
auto make_display_symbols(
            const std::basic_string<Char, std::char_traits<Char>, Allocator>&&)
  -> display_symbols<Char, SkipSgr> = delete;

/// Counts code units for char and wchar_t, and grapheme columns for UTF text.
template<TextCodeUnit Char, typename Traits>
[[nodiscard]] constexpr
auto display_width(std::basic_string_view<Char, Traits> text) noexcept
  -> std::size_t
{
  if constexpr (CharType<Char>) {
    return text.size();
  } else {
    const auto symbols = make_display_symbols(
      std::basic_string_view<Char>{text.data(), text.size()});
    return display_width(symbols.begin(), symbols.end());
  }
} // display_width

/// Measures the full string, including any embedded NULs.
template<TextCodeUnit Char, typename Traits, typename Allocator>
[[nodiscard]] constexpr
auto display_width(const std::basic_string<Char, Traits, Allocator>& text)
  noexcept
  -> std::size_t
{ return display_width(std::basic_string_view<Char, Traits>{text}); }

/// Measures a null-terminated string.
template<TextCodeUnit Char>
[[nodiscard]] constexpr
auto display_width(const Char* text) noexcept -> std::size_t
{ return display_width(std::basic_string_view<Char>{text}); }

namespace detail {

/// Returns the code units consumed and the columns used by the fitting prefix.
template<TextCodeUnit Char>
auto text_prefix(std::basic_string_view<Char> text, std::size_t limit) noexcept
  -> std::pair<std::size_t, std::size_t>
{
  if constexpr (CharType<Char>) {
    const auto size = std::min(text.size(), limit);
    return {size, size};
  } else {
    auto size = std::size_t{0};
    auto columns = std::size_t{0};
    for (const auto symbol : display_symbols{text}) {
      const auto width = display_width(symbol);
      if (width > limit - columns)
        break;
      size += symbol.text.size();
      columns += width;
    }
    return {size, columns};
  }
} // text_prefix

} // detail

} // tjg

/// Iterators borrow the underlying text directly and can outlive the view.
template<tjg::TextCodeUnit Char, bool SkipSgr>
inline constexpr
bool std::ranges::enable_borrowed_range<tjg::display_symbols<Char, SkipSgr>>
                                                                        = true;
