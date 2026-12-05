/// @file
/// Non-owning display symbol iteration and column measurement.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/utility.hpp>

#include <algorithm>
#include <iterator>
#include <ranges>
#include <string_view>
#include <utility>

#include <cstddef>

namespace tjg::color {

namespace detail {

auto grapheme_prefix(std::u8string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;
auto grapheme_prefix(std::u16string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;
auto grapheme_prefix(std::u32string_view text) noexcept
  -> std::pair<std::size_t, std::size_t>;
auto grapheme_prefix(std::wstring_view text) noexcept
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
}

} // detail

/// A byte for char input, or one extended grapheme cluster for Unicode input.
template<TextCodeUnit Char>
struct display_symbol {
  std::basic_string_view<Char> text;
  std::size_t columns;
};

template<TextCodeUnit Char>
constexpr auto display_width(display_symbol<Char> symbol) noexcept
  -> std::size_t
{ return symbol.columns; }

constexpr auto display_width(const char* first, const char* last) noexcept
  -> std::size_t
{ return first == last ? 0 : static_cast<std::size_t>(last - first); }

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
class display_symbols : public std::ranges::view_interface<display_symbols<Char, SkipSgr>> {
  std::basic_string_view<Char> _text;

public:
  class iterator {
    std::basic_string_view<Char> _rest;
    display_symbol<Char> _symbol{};

    constexpr void read() noexcept {
      if constexpr (SkipSgr) {
        while (const auto size = detail::sgr_prefix(_rest))
          _rest.remove_prefix(size);
      }
      if (_rest.empty()) {
        _symbol = {};
        return;
      }
      if constexpr (std::same_as<Char, char>) {
        _symbol = {_rest.substr(0, 1), 1};
      } else {
        const auto [size, width] = detail::grapheme_prefix(_rest);
        _symbol = {_rest.substr(0, size), width};
      }
    }

  public:
    using iterator_concept = std::forward_iterator_tag;
    using iterator_category = std::input_iterator_tag;
    using value_type = display_symbol<Char>;
    using difference_type = std::ptrdiff_t;

    constexpr iterator() noexcept = default;
    explicit constexpr iterator(std::basic_string_view<Char> text) noexcept
      : _rest{text}
    { read(); }

    constexpr auto operator*() const noexcept -> value_type { return _symbol; }

    constexpr auto operator++() noexcept -> iterator& {
      _rest.remove_prefix(_symbol.text.size());
      read();
      return *this;
    }

    constexpr auto operator++(int) noexcept -> iterator {
      auto previous = *this;
      ++*this;
      return previous;
    }

    friend constexpr bool operator==(const iterator& lhs,
                                     const iterator& rhs) noexcept
    { return lhs._rest.data() == rhs._rest.data()
          && lhs._rest.size() == rhs._rest.size(); }
  };

  constexpr display_symbols() noexcept = default;
  explicit constexpr display_symbols(std::basic_string_view<Char> text) noexcept
    : _text{text} {}

  constexpr auto begin() const noexcept -> iterator { return iterator{_text}; }
  constexpr auto end() const noexcept -> iterator
  { return iterator{_text.substr(_text.size())}; }
};

namespace detail {

/// Returns the code units consumed and the columns used by the fitting prefix.
template<StyledChar Char>
auto text_prefix(std::basic_string_view<Char> text, std::size_t limit) noexcept
  -> std::pair<std::size_t, std::size_t>
{
  if constexpr (std::same_as<Char, char>) {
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
}

} // detail

} // tjg::color

template<tjg::TextCodeUnit Char, bool SkipSgr>
inline constexpr bool
  std::ranges::enable_borrowed_range<tjg::color::display_symbols<Char, SkipSgr>> = true;
