/// @file
/// Owned structured styled text.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/display_width.hpp>
#include <tjg/color/text_style.hpp>
#include <tjg/strutil.hpp>
#include <tjg/word_wrap.hpp>
#include <tjg/utf_transcode.hpp>
#include <tjg/utility.hpp>

#include <string>
#include <string_view>
#include <span>

#include <vector>
#include <memory>

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

#include <cstddef>

namespace tjg::color {

template<StyledChar Char> class basic_styled_text;

template<StyledChar To, StyledChar From>
auto utf_transcode(const basic_styled_text<From>& text) -> basic_styled_text<To>;

namespace detail {

struct styled_text_ansi_stripper;
struct styled_text_word_wrapper;
inline constexpr std::size_t min_wrap_width = 4;
template<StyledChar Char, typename To = void> class styled_text_renderer;
template<StyledChar Char> class tagged_parser;
template<StyledChar Char> struct styled_text_utilities;

template<typename F, typename Char,
         typename Unit = tjg::detail::strutil_unit<Char>, typename... Args>
concept StyledTextTransform = std::invocable<F&, Unit, Args...>
  && (std::convertible_to<std::invoke_result_t<F&, Unit, Args...>, Char>
   || std::convertible_to<std::invoke_result_t<F&, Unit, Args...>,
                          std::basic_string_view<Char>>);

template<typename F, typename Char,
         typename Unit = tjg::detail::strutil_unit<Char>, typename... Args>
concept StyledTextVisitor = std::invocable<F&, Unit, Args...>
  && std::same_as<std::invoke_result_t<F&, Unit, Args...>, void>;

template<typename F, typename Char,
         typename Unit = tjg::detail::strutil_unit<Char>>
concept StyledTransform = StyledTextTransform<F, Char, Unit, const text_style&>
                       || StyledTextTransform<F, Char, Unit>;

template<typename F, typename Char,
         typename Unit = tjg::detail::strutil_unit<Char>>
concept StyledVisitor = StyledTextVisitor<F, Char, Unit, const text_style&>
                     || StyledTextVisitor<F, Char, Unit>;

} // detail

/// An owned string or sequence of styled children, with a style for this node.
template<StyledChar Char>
class basic_styled_text {
public:
  using char_type   = Char;
  using string_type = std::basic_string<Char>;
  using view_type   = std::basic_string_view<Char>;

private:
  using leaf   = std::shared_ptr<const string_type>;
  using branch = std::vector<basic_styled_text>;
  template<StyledChar, typename> friend class detail::styled_text_renderer;
  friend struct detail::styled_text_utilities<Char>;
  friend struct detail::styled_text_ansi_stripper;
  friend struct detail::styled_text_word_wrapper;
  template<StyledChar> friend class detail::tagged_parser;
  template<StyledChar C>
  friend auto display_width(const basic_styled_text<C>& text) noexcept
    -> std::size_t;
  template<StyledChar To, StyledChar From>
  friend auto utf_transcode(const basic_styled_text<From>& text)
    -> basic_styled_text<To>;

  text_style   _style{};
  leaf         _text{};
  branch       _children{}; // A node is a leaf when this is empty.
  mutable leaf _flat_text{};

  auto cached_text(leaf candidate = {}) const -> leaf;
  void append_plain_text(string_type& result) const;
  auto equal_runs(const basic_styled_text& other) const
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC -> bool;

 public:
  constexpr basic_styled_text() noexcept = default;

  basic_styled_text(string_type text, const text_style& style = {})
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    : _style{style}
    , _text{text.empty() ? leaf{}
                         : std::make_shared<const string_type>(std::move(text))}
    {}

  basic_styled_text(const Char* text, const text_style& style = {})
    : basic_styled_text{string_type{text}, style} {}

  /// Copies the view into owned text, preserving embedded nulls and applying
  /// the optional style.
  basic_styled_text(view_type sv, const text_style& style = {})
    : basic_styled_text{string_type{sv}, style} {}

  /// Constructs Unicode styled text from plain text in another encoding.
  template<StyledChar From, typename Traits>
    requires (!std::same_as<Char, char> && !std::same_as<Char, From>)
  basic_styled_text(std::basic_string_view<From, Traits> text,
                    const text_style& style = {})
    : basic_styled_text{tjg::utf_transcode<Char>(
                std::basic_string_view<From>{text.data(), text.size()}), style}
    {}

  template<StyledChar From, typename Traits, typename Allocator>
    requires (!std::same_as<Char, char> && !std::same_as<Char, From>)
  basic_styled_text(const std::basic_string<From, Traits, Allocator>& text,
                    const text_style& style = {})
    : basic_styled_text{std::basic_string_view<From, Traits>{
                                                      text.data(), text.size()},
                        style}
    {}

  template<StyledChar From>
    requires (!std::same_as<Char, char> && !std::same_as<Char, From>)
  basic_styled_text(const From* text, const text_style& style = {})
    : basic_styled_text{std::basic_string_view<From>{text}, style} {}

  /// Copies styled text in another encoding, preserving its style tree.
  template<StyledChar From>
    requires (!std::same_as<Char, char> && !std::same_as<Char, From>)
  basic_styled_text(const basic_styled_text<From>& other)
    : basic_styled_text{tjg::color::utf_transcode<Char>(other)} {}

  basic_styled_text(const basic_styled_text& other) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    : _style{other._style}
    , _text{other._text}
    , _children{other._children}
    , _flat_text{_children.empty() ? leaf{} : other.cached_text()}
    {}

  basic_styled_text(basic_styled_text&& other) noexcept
    : _style{std::exchange(other._style, text_style{})}
    , _text{std::move(other._text)}
    , _children{std::move(other._children)}
    , _flat_text{std::move(other._flat_text)}
  { other._children.clear(); }

  auto operator=(const basic_styled_text& other) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
    -> basic_styled_text&
  {
    if (this == &other) return *this;
    auto copy = basic_styled_text{other};
    return *this = std::move(copy);
  }

  auto operator=(basic_styled_text&& other) noexcept -> basic_styled_text& {
    if (this == &other) return *this;
    _style    = std::exchange(other._style, text_style{});
    _text     = std::move(other._text);
    _children = std::move(other._children);
    _flat_text = std::move(other._flat_text);
    return *this;
  }

  /// Returns the outermost style.
  [[nodiscard]] constexpr auto style() const noexcept -> text_style
  { return _style; }

  constexpr auto style(const text_style& value) noexcept -> basic_styled_text& {
    _style = value;
    return *this;
  }

  /**
   * Applies `overrides` recursively in place, skipping absolute nodes and
   * their entire subtrees. Preserves text and tree structure. Specified
   * colors replace matching channels; emphasis attributes are combined.
   * Returns this node for chaining.
   * To overlay only this node, use style(style().overlay(overrides)).
   */
  auto overlay(const text_style& overrides) noexcept -> basic_styled_text&;

  /**
   * Underlays this node's style in place, leaving its text and children intact.
   * Specified colors replace unspecified matching channels; emphasis attributes
   * are combined. Returns a reference to this node for chaining.
   */
  constexpr auto underlay(const text_style& style) noexcept
    -> basic_styled_text&
  {
    _style.underlay(style);
    return *this;
  }

  /// Tests whether this value is an empty text span.
  [[nodiscard]] auto empty() const noexcept -> bool
  { return _children.empty() && !_text; }

  /// Returns the total number of stored text code units.
  [[nodiscard]] auto size() const noexcept -> std::size_t;

  /**
   * Returns a view of the leaf text in order. A branch builds a contiguous
   * buffer on first access and may allocate. Embedded nulls and escapes are
   * preserved. The view is valid until the value is destroyed, moved from,
   * assigned to, or its text changes. Style changes preserve the view.
   */
  [[nodiscard]] auto text_view() const -> view_type;

  /**
   * Returns an independent string containing all leaf text in order, without
   * applying styles. Preserves embedded nulls and escapes without interpreting
   * them. Does not modify this value. Allocation can throw.
   */
  [[nodiscard]] auto plain_text() const -> string_type;

  /**
   * Replaces the text in place and returns this value for chaining.
   *
   * Calls `function` in text order on each char or wchar_t code unit, or on
   * a string view of each UTF grapheme within a text span. The result is a
   * code unit or a string convertible to view_type. Empty results remove
   * the input unit. Replacements inherit the source span's style.
   * An optional second argument is a const reference to the effective style,
   * resolved within this styled text. If both signatures are valid, the
   * two-argument form is used. The reference is valid during the call.
   *
   * If the function or allocation throws, the styled text is unchanged.
   * The callback must leave this value untouched and keep returned views
   * valid until their replacement text is copied.
   * @pre Each UTF grapheme cluster fits within one styled text span.
   */
  template<typename F>
    requires detail::StyledTransform<F, Char>
  auto transform(F&& function) -> basic_styled_text&;

  /**
   * Calls a void-returning function on every text unit in order.
   *
   * The argument is a char or wchar_t code unit, or a read-only view of one
   * UTF grapheme within a text span. The callback may accumulate results
   * in captured state and must leave this value untouched.
   * An optional second argument is a const reference to the effective style,
   * resolved within this styled text. If both signatures are valid, the
   * two-argument form is used. The reference is valid during the call.
   * @pre Each UTF grapheme cluster fits within one styled text span.
   */
  template<typename F>
    requires detail::StyledVisitor<F, Char>
  void for_each(F&& function) const;

  /**
   * Replaces entire text spans in place and returns this value for chaining.
   * Calls the function in text order with a view of each nonempty span.
   * An optional second argument is a const reference to the effective style,
   * resolved within this styled text. If both signatures are valid, the
   * two-argument form is used. The reference is valid during the call.
   * The result is a code unit or a string convertible to view_type.
   * Replacements keep the source span's style. An empty result removes it.
   * Unchanged spans retain their shared text storage.
   * If the function or allocation throws, the styled text is unchanged.
   * The callback must leave this value untouched and keep returned views
   * valid until their replacement text is copied.
   */
  template<typename F>
    requires detail::StyledTransform<F, Char, std::basic_string_view<Char>>
  auto transform_spans(F&& function) -> basic_styled_text&;

  /**
   * Calls a void-returning function in text order with a read-only view of
   * each nonempty text span. The callback must leave this value untouched.
   * An optional second argument is a const reference to the effective style,
   * resolved within this styled text. If both signatures are valid, the
   * two-argument form is used. The reference is valid during the call.
   */
  template<typename F>
    requires detail::StyledVisitor<F, Char, std::basic_string_view<Char>>
  void for_each_span(F&& function) const;

  auto operator+=(basic_styled_text rhs) -> basic_styled_text&; // operator+=

  /// Compares the text and effective styles independently of grouping.
  friend
  bool operator==(const basic_styled_text& lhs, const basic_styled_text& rhs)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  { return lhs.equal_runs(rhs); }

  friend
  bool operator!=(const basic_styled_text& lhs, const basic_styled_text& rhs)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  { return !(lhs == rhs); }

  template<StyledChar C>
  friend auto strictly_equal(const basic_styled_text<C>& lhs,
                             const basic_styled_text<C>& rhs) noexcept -> bool;

  friend auto operator+(basic_styled_text lhs, basic_styled_text rhs)
    -> basic_styled_text
  {
    lhs += std::move(rhs);
    return lhs;
  }

  template<StyledChar From>
    requires (!std::same_as<Char, char> && !std::same_as<Char, From>)
  friend
  auto operator+(basic_styled_text lhs, const basic_styled_text<From>& rhs)
    -> basic_styled_text
  {
    lhs += rhs;
    return lhs;
  }

  // A converting constructor on the RHS type must not change a Latin-1
  // left operand into Unicode as a side effect of overload resolution.
  template<StyledChar From>
    requires (std::same_as<Char, char> && !std::same_as<Char, From>)
  friend auto operator+(basic_styled_text, const basic_styled_text<From>&)
    -> basic_styled_text = delete;

  /// Concatenating a plain Unicode LHS and a differently encoded styled RHS
  /// produces styled text in the LHS encoding.
  template<tjg::detail::StringInput Text>
    requires (!std::same_as<tjg::detail::strutil_char<Text>, char>
           && !std::same_as<Char, tjg::detail::strutil_char<Text>>)
  friend auto operator+(const Text& lhs, const basic_styled_text& rhs)
    -> basic_styled_text<tjg::detail::strutil_char<Text>>
  {
    using To = tjg::detail::strutil_char<Text>;
    const auto view = std::basic_string_view{lhs};
    auto result = basic_styled_text<To>{
                          std::basic_string_view<To>{view.data(), view.size()}};
    result += rhs;
    return result;
  }

  template<tjg::detail::StringInput Text>
    requires (std::same_as<tjg::detail::strutil_char<Text>, char>
          && !std::same_as<Char, char>)
  friend auto operator+(const Text&, const basic_styled_text&)
    -> basic_styled_text<char> = delete;
}; // basic_styled_text

/// Measures the text fragments separately, as the formatter does for padding.
template<StyledChar Char>
[[nodiscard]]
auto display_width(const basic_styled_text<Char>& text) noexcept -> std::size_t
{
  if (text._text)
    return tjg::display_width(*text._text);
  auto columns = std::size_t{0};
  for (const auto& child : text._children)
    columns += display_width(child);
  return columns;
} // display_width

namespace detail {

template<StyledChar Char>
struct styled_text_utilities {
  using text_type = basic_styled_text<Char>;
  using view_type = typename text_type::view_type;

  static auto symbols(const text_type& text, view_type source)
    -> std::vector<display_symbol<Char>>;

  static auto slices(const text_type& text, view_type source,
                     std::span<const view_type> fields)
    -> std::vector<text_type>;

  static auto slice(const text_type& text, std::size_t offset,
                    std::size_t length)
    -> text_type;

  static auto change_case(const text_type& text, tjg::detail::case_operation op)
    -> text_type;

  static auto justify(const text_type& text, std::size_t width,
                      tjg::detail::strutil_unit<Char> pad,
                      tjg::detail::justification align)
    -> text_type;

  template<typename F>
  static void transform_spans(text_type& text, F& function);

  template<typename F>
  static void for_each_span(const text_type& text, F& function);

private:
  struct slice_index;
  template<bool WithStyle = false, typename Node, typename Visit>
  static void visit_nodes(Node& root, Visit visit);
}; // styled_text_utilities

template<StyledChar Char>
template<bool WithStyle, typename Node, typename Visit>
void styled_text_utilities<Char>::visit_nodes(Node& root, Visit visit) {
  struct no_style {};
  using style_type = std::conditional_t<WithStyle, text_style, no_style>;
  using node_span = std::span<Node>;
  using frame = std::conditional_t<WithStyle,
                                   std::pair<node_span, text_style>, node_span>;
  auto pending = std::vector<frame>{};
  auto nodes = node_span{&root, 1};
  auto enclosing = style_type{};
  for (;;) {
    if (nodes.empty()) {
      if (pending.empty()) return;
      if constexpr (WithStyle) {
        nodes = pending.back().first;
        enclosing = pending.back().second;
      } else {
        nodes = pending.back();
      }
      pending.pop_back();
      continue;
    }
    auto& current = nodes.front();
    nodes = nodes.subspan(1);
    auto effective = style_type{};
    if constexpr (WithStyle) {
      effective = current._style;
      effective.underlay(enclosing);
      visit(current, std::as_const(effective));
    } else {
      visit(current);
    }
    if (!current._children.empty()) {
      if constexpr (WithStyle) {
        if (!nodes.empty()) pending.emplace_back(nodes, enclosing);
        enclosing = effective;
      } else {
        if (!nodes.empty()) pending.push_back(nodes);
      }
      nodes = current._children;
    }
  }
} // visit_nodes

template<StyledChar Char>
template<typename F>
void styled_text_utilities<Char>::for_each_span(const text_type& text,
                                               F& function)
{
  constexpr bool with_style = StyledTextVisitor<F, Char, view_type,
                                                const text_style&>;
  visit_nodes<with_style>(text, [&](const text_type& node,
                                   const auto&... style) {
    if (node._text)
      std::invoke(function, view_type{*node._text}, style...);
  });
} // for_each_span

template<StyledChar Char>
template<typename F>
void styled_text_utilities<Char>::transform_spans(text_type& text,
                                                 F& function)
{
  using leaf = typename text_type::leaf;
  using string_type = typename text_type::string_type;
  auto replacements = std::vector<std::pair<text_type*, leaf>>{};
  auto branches     = std::vector<text_type*>{};
  auto removed_span = false;

  // Keep the source strings and cached views alive until every call succeeds.
  constexpr bool with_style = StyledTextTransform<F, Char, view_type,
                                                  const text_style&>;
  visit_nodes<with_style>(text, [&](text_type& node, const auto&... style) {
    if (!node._children.empty()) {
      branches.push_back(&node);
      return;
    }
    if (!node._text) return;

    auto replace = [&](auto&& output) {
      const auto view = view_type{output};
      if (view == *node._text) return;
      auto replacement = leaf{};
      if (view.empty()) {
        removed_span = true;
      } else if constexpr (std::same_as<std::remove_cvref_t<decltype(output)>,
                                        string_type>) {
        replacement = std::make_shared<const string_type>(
                                   std::forward<decltype(output)>(output));
      } else {
        replacement = std::make_shared<const string_type>(view);
      }
      replacements.emplace_back(&node, std::move(replacement));
    };

    decltype(auto) result =
                     std::invoke(function, view_type{*node._text}, style...);
    if constexpr (std::convertible_to<decltype(result), Char>) {
      const auto unit = static_cast<Char>(
                                   std::forward<decltype(result)>(result));
      replace(view_type{&unit, 1});
    } else if constexpr (std::same_as<std::remove_cvref_t<decltype(result)>,
                                      string_type>) {
      replace(std::forward<decltype(result)>(result));
    } else {
      replace(view_type{std::forward<decltype(result)>(result)});
    }
  });

  if (replacements.empty()) return;
  for (auto& [node, replacement] : replacements)
    node->_text = std::move(replacement);

  // Children can be removed after their own branches have been processed.
  for (auto it = branches.rbegin(); it != branches.rend(); ++it) {
    auto& node = **it;
    node._flat_text.reset();
    if (removed_span)
      std::erase_if(node._children, [](const text_type& child) {
                                      return child.empty();
                                    });
  }
} // transform_spans

template<StyledChar Char, typename Delimiter>
auto split_styled(const basic_styled_text<Char>& text, Delimiter delimiter,
                  bool keep_empty) -> std::vector<basic_styled_text<Char>>
{
  using utilities = styled_text_utilities<Char>;
  const auto source  = text.text_view();
  const auto symbols = utilities::symbols(text, source);
  const auto fields  = tjg::detail::split_at(source, symbols,
                                             std::move(delimiter), keep_empty);
  return utilities::slices(text, source, fields);
} // split_styled

template<bool Left, bool Right, StyledChar Char, typename Predicate>
auto trim_styled(const basic_styled_text<Char>& text, Predicate& predicate)
  -> basic_styled_text<Char>
{
  using utilities = styled_text_utilities<Char>;
  const auto source = text.text_view();
  if (source.empty()) return text;
  const auto symbols = utilities::symbols(text, source);
  auto first = symbols.begin();
  auto last  = symbols.end();
  if constexpr (Left) {
    while (first != last && predicate(tjg::detail::predicate_unit(*first)))
      ++first;
  }
  if constexpr (Right) {
    while (first != last && predicate(tjg::detail::predicate_unit(*(last - 1))))
      --last;
  }
  if (first == last)
    return basic_styled_text<Char>{source.substr(0, 0), text.style()};
  if (first == symbols.begin() && last == symbols.end()) return text;
  const auto start = first->text.data();
  const auto end = (last - 1)->text.data() + (last - 1)->text.size();
  return utilities::slice(text, static_cast<std::size_t>(start - source.data()),
                                static_cast<std::size_t>(end - start));
} // trim_styled

} // detail

template<StyledChar Char>
template<typename F>
  requires detail::StyledTransform<F, Char>
auto basic_styled_text<Char>::transform(F&& function) -> basic_styled_text& {
  return transform_spans([&](view_type span, const auto&... style)
    requires detail::StyledTextTransform<F, Char, tjg::detail::strutil_unit<Char>,
                                         decltype(style)...>
  {
    auto output = string_type{};
    output.reserve(span.size());
    for (const auto symbol : tjg::make_display_symbols(span)) {
      decltype(auto) result =
        std::invoke(function, tjg::detail::predicate_unit(symbol), style...);
      if constexpr (std::convertible_to<decltype(result), Char>)
        output.push_back(static_cast<Char>(
                                   std::forward<decltype(result)>(result)));
      else
        output.append(view_type{std::forward<decltype(result)>(result)});
    }
    return output;
  });
} // transform

template<StyledChar Char>
template<typename F>
  requires detail::StyledVisitor<F, Char>
void basic_styled_text<Char>::for_each(F&& function) const {
  for_each_span([&](view_type span, const auto&... style)
    requires detail::StyledTextVisitor<F, Char, tjg::detail::strutil_unit<Char>,
                                       decltype(style)...>
  {
    for (const auto symbol : tjg::make_display_symbols(span))
      std::invoke(function, tjg::detail::predicate_unit(symbol), style...);
  });
}

template<StyledChar Char>
template<typename F>
  requires detail::StyledTransform<F, Char, std::basic_string_view<Char>>
auto basic_styled_text<Char>::transform_spans(F&& function)
  -> basic_styled_text&
{
  detail::styled_text_utilities<Char>::transform_spans(*this, function);
  return *this;
}

template<StyledChar Char>
template<typename F>
  requires detail::StyledVisitor<F, Char, std::basic_string_view<Char>>
void basic_styled_text<Char>::for_each_span(F&& function) const {
  detail::styled_text_utilities<Char>::for_each_span(*this, function);
}

/// Splits styled text on breakable whitespace and omits empty fields.
/// The returned values own their text and preserve enclosing styles.
template<StyledChar Char>
[[nodiscard]] auto split(const basic_styled_text<Char>& text)
  -> std::vector<basic_styled_text<Char>>
{
  return detail::split_styled(text,
        [](auto it, auto) { return tjg::detail::breakable_space(*it); }, false);
}

/// Splits styled text wherever `predicate` selects a code unit or grapheme.
/// Graphemes stay within individual spans. Empty fields are omitted.
template<StyledChar Char, typename Predicate>
  requires std::predicate<Predicate&, tjg::detail::strutil_unit<Char>>
[[nodiscard]] auto split(const basic_styled_text<Char>& text,
                         Predicate predicate)
  -> std::vector<basic_styled_text<Char>>
{
  return detail::split_styled(text,
    [&](auto it, auto) { return predicate(tjg::detail::predicate_unit(*it)); },
    false);
}

/// Splits on an exact code unit or grapheme and retains empty fields.
/// Each result preserves the original outermost style.
template<StyledChar Char>
[[nodiscard]] auto split(const basic_styled_text<Char>& text,
                         tjg::detail::strutil_unit<Char> delimiter)
  -> std::vector<basic_styled_text<Char>>
{
  return detail::split_styled(text,
                  [=](auto it, auto)
                     { return tjg::detail::predicate_unit(*it) == delimiter; },
                  true);
}

/// Splits into owning styled words using the rules of tjg::split_words().
/// Words can span styles, and graphemes stay within individual text spans.
template<StyledChar Char>
[[nodiscard]] auto split_words(const basic_styled_text<Char>& text)
  -> std::vector<basic_styled_text<Char>>
{
  using utilities = detail::styled_text_utilities<Char>;
  const auto source  = text.text_view();
  const auto symbols = utilities::symbols(text, source);
  const auto fields  = tjg::detail::word_views(source, symbols);
  return utilities::slices(text, source, fields);
}

/// Removes leading units selected by `predicate`, preserving retained styles.
/// The default predicate selects whitespace.
template<StyledChar Char, typename Predicate = tjg::detail::trim_space<Char>>
  requires std::predicate<Predicate&, tjg::detail::strutil_unit<Char>>
[[nodiscard]] auto ltrim(const basic_styled_text<Char>& text,
                         Predicate predicate = {}) -> basic_styled_text<Char>
{ return detail::trim_styled<true, false>(text, predicate); }

/// Removes trailing units selected by `predicate`, preserving retained styles.
/// The default predicate selects whitespace.
template<StyledChar Char, typename Predicate = tjg::detail::trim_space<Char>>
  requires std::predicate<Predicate&, tjg::detail::strutil_unit<Char>>
[[nodiscard]] auto rtrim(const basic_styled_text<Char>& text,
                         Predicate predicate = {}) -> basic_styled_text<Char>
{ return detail::trim_styled<false, true>(text, predicate); }

/// Removes units selected at either edge, preserving the original styles.
/// The default predicate selects whitespace, including U+00A0 in UTF text.
template<StyledChar Char, typename Predicate = tjg::detail::trim_space<Char>>
  requires std::predicate<Predicate&, tjg::detail::strutil_unit<Char>>
[[nodiscard]] auto trim(const basic_styled_text<Char>& text,
                        Predicate predicate = {}) -> basic_styled_text<Char>
{ return detail::trim_styled<true, true>(text, predicate); }

/// Counts matching prefix units without comparing styles.
/// Offsets address the corresponding text_view() results. UTF graphemes
/// are measured within each span, and `equal` receives two grapheme views.
template<StyledChar Char, typename Equal = std::equal_to<>>
  requires std::predicate<Equal&, tjg::detail::strutil_unit<Char>,
                                  tjg::detail::strutil_unit<Char>>
[[nodiscard]] auto match_length(const basic_styled_text<Char>& lhs,
                                const basic_styled_text<Char>& rhs,
                                Equal equal = {}) -> tjg::match_length_result
{
  using utilities = detail::styled_text_utilities<Char>;
  return tjg::detail::match_symbols(utilities::symbols(lhs, lhs.text_view()),
                                    utilities::symbols(rhs, rhs.text_view()),
                                    equal);
}

/// Returns uppercase styled text, preserving style on each replacement.
template<StyledChar Char>
[[nodiscard]] auto to_upper(const basic_styled_text<Char>& text)
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::change_case(
                                      text, tjg::detail::case_operation::upper);
}

/// Returns lowercase styled text. Unicode casing context spans style changes.
template<StyledChar Char>
[[nodiscard]] auto to_lower(const basic_styled_text<Char>& text)
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::change_case(
                                      text, tjg::detail::case_operation::lower);
}

/// Titlecases the first cased character of each styled word and preserves
/// the other characters and styles.
template<StyledChar Char>
[[nodiscard]] auto capitalize(const basic_styled_text<Char>& text)
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::change_case(
                                text, tjg::detail::case_operation::capitalize);
}

/// Orders the underlying text case-insensitively, without comparing styles.
template<StyledChar Char>
[[nodiscard]] auto compare_caseless(const basic_styled_text<Char>& lhs,
                                    const basic_styled_text<Char>& rhs)
  -> std::strong_ordering
{ return tjg::compare_caseless(lhs.text_view(), rhs.text_view()); }

/// Pads styled text on the right using its outermost style.
/// Width and pad validation follow tjg::left_justify().
template<StyledChar Char>
[[nodiscard]] auto left_justify(const basic_styled_text<Char>& text,
                                std::size_t width,
                                tjg::detail::strutil_unit<Char> pad
                                            = tjg::detail::default_pad<Char>())
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::justify(
                           text, width, pad, tjg::detail::justification::left);
}

/// Pads styled text on the left using its outermost style.
/// Width and pad validation follow tjg::right_justify().
template<StyledChar Char>
[[nodiscard]] auto right_justify(const basic_styled_text<Char>& text,
                                 std::size_t width,
                                 tjg::detail::strutil_unit<Char> pad
                                            = tjg::detail::default_pad<Char>())
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::justify(
                          text, width, pad, tjg::detail::justification::right);
}

/// Centers styled text using its outermost style for padding.
/// An odd extra pad goes on the right, as in the formatter.
template<StyledChar Char>
[[nodiscard]]
auto center(const basic_styled_text<Char>& text,
            std::size_t width,
            tjg::detail::strutil_unit<Char> pad
                                            = tjg::detail::default_pad<Char>())
  -> basic_styled_text<Char>
{
  return detail::styled_text_utilities<Char>::justify(
                         text, width, pad, tjg::detail::justification::center);
}

basic_styled_text() -> basic_styled_text<char>;

using styled_text    = basic_styled_text<char>;
using wstyled_text   = basic_styled_text<wchar_t>;
using u8styled_text  = basic_styled_text<char8_t>;
using u16styled_text = basic_styled_text<char16_t>;
using u32styled_text = basic_styled_text<char32_t>;

/**
 * Compares the outermost styles as well as the text and its effective styles.
 * Formatting uses the outermost style for padding. Grouping is ignored.
 */
template<StyledChar Char>
[[nodiscard]]
auto equal_with_outer_style(const basic_styled_text<Char>& lhs,
                            const basic_styled_text<Char>& rhs)
  TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> bool
{ return lhs.style() == rhs.style() && lhs == rhs; }

/// Compares stored styles, leaf text, and grouping at every level.
template<StyledChar Char>
[[nodiscard]]
auto strictly_equal(const basic_styled_text<Char>& lhs,
                    const basic_styled_text<Char>& rhs)
  noexcept -> bool
{
  if (&lhs == &rhs) return true;
  if (lhs._style != rhs._style || lhs._children.size() != rhs._children.size())
    return false;

  if (lhs._text != rhs._text
      && (!lhs._text || !rhs._text || *lhs._text != *rhs._text))
    return false;

  for (std::size_t i = 0; i < lhs._children.size(); ++i) {
    if (!strictly_equal(lhs._children[i], rhs._children[i]))
      return false;
  }
  return true;
} // strictly_equal

/**
 * Parses inline color and emphasis markup into styled text. Supports named
 * and shorthand style tags, Markdown-like emphasis on a single line, and
 * backtick-delimited literal text. Preserves unknown tags, malformed markup,
 * and unrecognized escapes.
 * The `absolute` keyword starts a style scope from the terminal defaults.
 */
[[nodiscard]]
auto tagged(std::string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> styled_text;

/// Parses wide inline markup using the same grammar as the narrow overload.
[[nodiscard]]
auto tagged(std::wstring_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> wstyled_text;

/// Parses UTF-8 inline markup with Unicode word boundaries and escapes.
[[nodiscard]]
auto tagged(std::u8string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u8styled_text;

/// Parses explicitly encoded UTF-16 inline markup.
[[nodiscard]]
auto tagged(std::u16string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u16styled_text;

/// Parses explicitly encoded UTF-32 inline markup.
[[nodiscard]]
auto tagged(std::u32string_view text) TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> u32styled_text;

/// Parses inline markup with an explicitly selectable character type.
template<StyledChar Char>
[[nodiscard]] auto tagged(std::basic_string_view<Char> text)
    TJG_NOEXCEPT_UNLESS_BAD_ALLOC
  -> basic_styled_text<Char>;

/**
 * Measures text using the normalization and break rules of word_wrap.
 * Longest word measures the widest span between ordinary or ideographic breaks.
 * Visible and soft hyphens stay within their words. Soft hyphens take zero
 * columns. Longest hyphenated measures the widest piece with hyphen breaks
 * allowed, including the rendered hyphen when breaking at a soft hyphen.
 * No-break spaces and forced splits do not create measurement boundaries.
 * Commas and periods between digits stay within the word.
 * Longest line and line count use explicit line breaks. Interior blank lines
 * count, and trailing spaces and blank lines are ignored. The optional
 * hanging indent contributes to widths where applicable.
 */
[[nodiscard]]
auto measure_wrap(const styled_text& text, std::size_t indent = 0)
  -> wrap_measurement;

/// Measures wide styled text using code-unit widths.
[[nodiscard]]
auto measure_wrap(const wstyled_text& text, std::size_t indent = 0)
  -> wrap_measurement;

/// Measures UTF-8 styled text using grapheme display widths.
[[nodiscard]]
auto measure_wrap(const u8styled_text& text, std::size_t indent = 0)
  -> wrap_measurement;

/// Measures UTF-16 styled text using grapheme display widths.
[[nodiscard]]
auto measure_wrap(const u16styled_text& text, std::size_t indent = 0)
  -> wrap_measurement;

/// Measures UTF-32 styled text using grapheme display widths.
[[nodiscard]]
auto measure_wrap(const u32styled_text& text, std::size_t indent = 0)
  -> wrap_measurement;

/**
 * Wraps text into unpadded display lines, preserving nested and absolute styles.
 * Width must be at least 4; otherwise throws std::invalid_argument, even for
 * empty input. Prepends `indent` spaces to each nonblank line after the first.
 * Indentation counts toward `width`, and `width - indent` must be at least 4.
 * Leaves the input unchanged. Removes ANSI sequences per span,
 * normalizes whitespace except newlines and no-break spaces (U+00A0), and
 * discards remaining C0/C1 controls. Newlines force breaks. Trailing whitespace
 * and trailing blank lines are removed.
 * Breaks after eligible Unicode punctuation or at whitespace. For oversized
 * words, a soft hyphen marks a preferred split and becomes a styled ASCII
 * hyphen when used. Breaks between ideographic characters need no hyphen.
 * If no preferred break fits, an oversized word can split at a no-break space
 * and consume it without adding a hyphen.
 * Falls back to splitting at a symbol boundary with an ASCII hyphen.
 * Narrow and wide text use code-unit widths and ASCII break rules.
 * UTF-8 text applies the Unicode rules above and keeps each grapheme
 * in one piece. Malformed Unicode code units each occupy one column.
 */
[[nodiscard]]
auto word_wrap(const styled_text& text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<styled_text>;

/// Wide-character overload with one column per code unit.
[[nodiscard]]
auto word_wrap(const wstyled_text& text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<wstyled_text>;

/// UTF-8 overload; graphemes are wholly contained within a leaf.
[[nodiscard]]
auto word_wrap(const u8styled_text& text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<u8styled_text>;

/// Wraps UTF-16 styled text by display columns.
[[nodiscard]]
auto word_wrap(const u16styled_text& text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<u16styled_text>;

/// Wraps UTF-32 styled text by display columns.
[[nodiscard]]
auto word_wrap(const u32styled_text& text, std::size_t width,
               std::size_t indent = 0)
  -> std::vector<u32styled_text>;

namespace detail {

template<StyledChar Char>
auto to_styled_text(basic_styled_text<Char> text) -> basic_styled_text<Char>
{ return text; }

template<typename S,
         StyledChar Char = typename decltype(
                       std::basic_string_view{std::declval<S&>()})::value_type>
  requires std::constructible_from<basic_styled_text<Char>, S&&>
auto to_styled_text(S&& text) -> basic_styled_text<Char>
{ return basic_styled_text<Char>{std::forward<S>(text)}; }

} // detail

/**
 * Returns styled text with `overrides` applied recursively, skipping absolute
 * nodes and their entire subtrees. Specified colors replace matching channels
 * and emphasis attributes are combined. Accepts styled text, null-terminated
 * character strings, std::basic_string, and std::basic_string_view.
 * String inputs become owned leaves. Styled-text lvalues copy their structure
 * and rvalues move it. Only the returned value is modified.
 */
template<typename T>
[[nodiscard]] auto overlay(const text_style& overrides, T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{
  auto result = detail::to_styled_text(std::forward<T>(text));
  result.overlay(overrides);
  return result;
}

/**
 * Returns styled text with `style` underlaid on its root. Accepts styled text,
 * null-terminated character strings, std::basic_string, and
 * std::basic_string_view. String inputs become owned leaves. Styled-text
 * lvalues copy their structure and rvalues move it. Children retain their
 * styles. Only the returned value is modified.
 */
template<typename T>
[[nodiscard]] auto underlay(const text_style& style, T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{
  auto result = detail::to_styled_text(std::forward<T>(text));
  result.underlay(style);
  return result;
}

/**
 * Returns styled text with an absolute root, preserving its style and children.
 * Accepts the same owning text inputs as overlay. Lvalues copy; rvalues move.
 * Only the returned value is modified.
 */
template<typename T>
[[nodiscard]] auto absolute(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{
  return tjg::color::underlay(
                    tjg::color::absolute(text_style{}), std::forward<T>(text));
}

/// Returns styled text with bold enabled on its root, preserving other style.
template<typename T>
[[nodiscard]] auto bold(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::bold(), std::forward<T>(text)); }

/// Returns styled text with faint enabled on its root, preserving other style.
template<typename T>
[[nodiscard]] auto faint(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::faint(), std::forward<T>(text)); }

/// Returns styled text with italic enabled on its root, preserving other style.
template<typename T>
[[nodiscard]] auto italic(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::italic(), std::forward<T>(text)); }

/// Enables underline on the returned root, preserving its other style.
template<typename T>
[[nodiscard]] auto underline(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::underline(), std::forward<T>(text)); }

/// Returns styled text with blink enabled on its root, preserving other style.
template<typename T>
[[nodiscard]] auto blink(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::blink(), std::forward<T>(text)); }

/// Enables reverse on the returned root, preserving its other style.
template<typename T>
[[nodiscard]] auto reverse(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::reverse(), std::forward<T>(text)); }

/// Enables conceal on the returned root, preserving its other style.
template<typename T>
[[nodiscard]] auto conceal(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::conceal(), std::forward<T>(text)); }

/// Returns styled text with strike enabled on its root, preserving other style.
template<typename T>
[[nodiscard]] auto strike(T&& text)
  -> decltype(detail::to_styled_text(std::forward<T>(text)))
{ return tjg::color::underlay(tjg::color::strike(), std::forward<T>(text)); }

/**
 * Converts each text span independently using tjg::utf_transcode().
 * Preserves text styles, nesting, absolute boundaries, and embedded NULs.
 * Leaves the source value unchanged.
 */
template<StyledChar To, StyledChar From>
auto utf_transcode(const basic_styled_text<From>& text) -> basic_styled_text<To>
{
  if constexpr (std::same_as<To, From>) {
    return text;
  } else {
    auto result = basic_styled_text<To>{};
    result._style = text._style;
    if (text._text) {
      result._text = std::make_shared<const std::basic_string<To>>(
                                   tjg::utf_transcode<To>(*text._text));
    }
    result._children.reserve(text._children.size());
    for (const auto& child : text._children)
      result._children.push_back(tjg::color::utf_transcode<To>(child));
    return result;
  }
} // utf_transcode

} // tjg::color

namespace tjg {

/// Appends text or a styled value using the destination's encoding.
template<StyledChar To, typename Rhs>
  requires requires(color::basic_styled_text<To>& lhs, Rhs&& rhs) {
    lhs += std::forward<Rhs>(rhs);
  }
auto append(color::basic_styled_text<To>& lhs, Rhs&& rhs)
  -> color::basic_styled_text<To>&
{ return lhs += std::forward<Rhs>(rhs); }

} // tjg
