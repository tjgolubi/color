/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/styled_text.hpp>
#include <tjg/color/bits/strip_ansi-style_text.hpp>
#include <tjg/strip_ansi.hpp>

#include <mutex>
#include <algorithm>
#include <span>

namespace tjg::color {

template<CharType Char>
auto basic_styled_text<Char>::cached_text(leaf candidate) const -> leaf {
  // Publish one buffer for concurrent readers. Build it outside the lock.
  static std::mutex mutex;
  const std::lock_guard lock{mutex};
  if (!_flat_text && candidate)
    _flat_text = std::move(candidate);
  return _flat_text;
}

// The inline copy constructor calls these from other translation units.
template auto basic_styled_text<char>::cached_text(leaf) const -> leaf;
template auto basic_styled_text<wchar_t>::cached_text(leaf) const -> leaf;

template<CharType Char>
void basic_styled_text<Char>::append_plain_text(string_type& result) const {
  if (_text) {
    result.append(*_text);
  } else if (const auto cached = cached_text()) {
    result.append(*cached);
  } else {
    for (const auto& child : _children)
      child.append_plain_text(result);
  }
}

template<CharType Char>
auto basic_styled_text<Char>::overlay(const text_style& overrides) noexcept
  -> basic_styled_text&
{
  if (_style.is_absolute()) return *this;
  _style.overlay(overrides);
  for (auto& child : _children)
    child.overlay(overrides);
  return *this;
}

template<CharType Char>
auto basic_styled_text<Char>::text_view() const -> view_type {
  if (_text) return *_text;
  if (_children.empty()) return {};

  if (const auto cached = cached_text()) return *cached;

  auto buffer = std::make_shared<string_type>();
  for (const auto& child : _children)
    child.append_plain_text(*buffer);
  return *cached_text(std::move(buffer));
}

template<CharType Char>
auto basic_styled_text<Char>::plain_text() const -> string_type {
  return string_type{text_view()};
}

template<CharType Char>
auto basic_styled_text<Char>::operator+=(basic_styled_text rhs)
  -> basic_styled_text&
{
  if (rhs.empty()) return *this;
  if (empty()) return *this = std::move(rhs);
  if (!_children.empty() && _style.empty()) {
    _children.push_back(std::move(rhs));
    _flat_text.reset();
    return *this;
  }
  auto children = branch{};
  // Allocate before moving either operand. The following moves cannot throw.
  children.reserve(2);
  children.push_back(std::move(*this));
  children.push_back(std::move(rhs));
  _children = std::move(children);
  return *this;
}

template auto basic_styled_text<char>::text_view() const -> std::string_view;

template<CharType Char>
auto basic_styled_text<Char>::equal_runs(const basic_styled_text& other) const
  TJG_NOEXCEPT_UNLESS_BAD_ALLOC -> bool
{
  if (this == &other) return true;

  struct run {
    view_type text;
    text_style style;
  };
  struct traversal {
    struct frame {
      std::span<const basic_styled_text> children;
      text_style style;
    };

    const basic_styled_text* root;
    std::vector<frame> parents{};

    auto next() -> run {
      auto node = std::exchange(root, nullptr);
      auto enclosing = text_style{};
      for (;;) {
        if (!node) {
          while (!parents.empty() && parents.back().children.empty())
            parents.pop_back();
          if (parents.empty()) return {};
          auto& parent = parents.back();
          node = &parent.children.front();
          parent.children = parent.children.subspan(1);
          enclosing = parent.style;
        }

        auto style = node->_style;
        if (!style.is_absolute())
          style.underlay(enclosing);
        if (node->_text)
          return {*node->_text, style};
        if (!node->_children.empty())
          parents.push_back({node->_children, style});
        node = nullptr;
      }
    } // next
  }; // traversal

  auto left  = traversal{this};
  auto right = traversal{&other};
  auto lhs = left.next();
  auto rhs = right.next();
  while (!lhs.text.empty() && !rhs.text.empty()) {
    if (lhs.style != rhs.style) return false;
    const auto size = std::min(lhs.text.size(), rhs.text.size());
    if (lhs.text.substr(0, size) != rhs.text.substr(0, size)) return false;
    lhs.text.remove_prefix(size);
    rhs.text.remove_prefix(size);
    if (lhs.text.empty()) lhs = left.next();
    if (rhs.text.empty()) rhs = right.next();
  }
  return lhs.text.empty() && rhs.text.empty();
} // equal_runs

template auto basic_styled_text<char>::equal_runs(const styled_text&) const
  TJG_NOEXCEPT_UNLESS_BAD_ALLOC -> bool;
template auto basic_styled_text<wchar_t>::equal_runs(const wstyled_text&) const
  TJG_NOEXCEPT_UNLESS_BAD_ALLOC -> bool;

template
auto basic_styled_text<char>::overlay(const text_style&) noexcept
  -> styled_text&;

template auto basic_styled_text<char>::plain_text() const -> std::string;

template auto basic_styled_text<char>::operator+=(styled_text) -> styled_text&;

template auto basic_styled_text<wchar_t>::text_view() const -> std::wstring_view;

template
auto basic_styled_text<wchar_t>::overlay(const text_style&) noexcept
  -> wstyled_text&;

template auto basic_styled_text<wchar_t>::plain_text() const -> std::wstring;

template
auto basic_styled_text<wchar_t>::operator+=(wstyled_text) -> wstyled_text&;

namespace detail {

struct styled_text_ansi_stripper {

  template<CharType Char>
  static auto strip(basic_styled_text<Char>& text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    -> bool
  {
    if (!text._children.empty()) {
      bool changed = false;
      for (auto& child : text._children)
        changed |= strip(child);
      if (changed) text._flat_text.reset();
      return changed;
    }
    if (!text._text) return false;
    auto stripped =
      tjg::strip_ansi<Char>(std::basic_string_view<Char>{*text._text});
    if (stripped == *text._text) return false;
    if (stripped.empty()) {
      text._text.reset();
    } else {
      text._text =
        std::make_shared<const std::basic_string<Char>>(std::move(stripped));
    }
    return true;
  }
}; // styled_text_ansi_stripper

void strip_styled_ansi(styled_text& text)
{ styled_text_ansi_stripper::strip(text); }

void strip_styled_ansi(wstyled_text& text)
{ styled_text_ansi_stripper::strip(text); }

} // detail

} // tjg::color
