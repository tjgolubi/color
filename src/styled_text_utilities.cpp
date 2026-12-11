/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/styled_text.hpp>

#include <algorithm>
#include <memory>
#include <span>

namespace tjg::color::detail {

template<StyledChar Char>
template<typename Node, typename Visit>
void styled_text_utilities<Char>::visit_nodes(Node& root, Visit visit) {
  auto pending = std::vector<std::span<Node>>{};
  auto nodes = std::span<Node>{&root, 1};
  for (;;) {
    if (nodes.empty()) {
      if (pending.empty()) return;
      nodes = pending.back();
      pending.pop_back();
      continue;
    }
    auto& current = nodes.front();
    nodes = nodes.subspan(1);
    visit(current);
    if (!current._children.empty()) {
      if (!nodes.empty()) pending.push_back(nodes);
      nodes = current._children;
    }
  }
} // visit_nodes

template<StyledChar Char>
auto styled_text_utilities<Char>::symbols(const text_type& text,
                                          view_type source)
  -> std::vector<display_symbol<Char>>
{
  auto result = std::vector<display_symbol<Char>>{};
  auto offset = std::size_t{0};
  visit_nodes(text, [&](const text_type& node) {
    if (!node._text) return;
    const auto length = node._text->size();
    const auto span = source.substr(offset, length);
    for (const auto symbol : tjg::make_display_symbols(span))
      result.push_back(symbol);
    offset += length;
  });
  return result;
} // symbols

template<StyledChar Char>
struct styled_text_utilities<Char>::slice_index {
  struct record {
    const text_type* source;
    std::size_t first;
    std::size_t last{};
    std::vector<std::size_t> children{};
  };
  std::vector<record> nodes;

  explicit slice_index(const text_type& text) : nodes{{&text, 0}} {
    struct frame { std::size_t node, next; };
    auto pending = std::vector<frame>{{0, 0}};
    auto offset  = std::size_t{0};
    while (!pending.empty()) {
      const auto index  = pending.back().node;
      const auto& value = *nodes[index].source;
      if (value._text) offset += value._text->size();
      if (pending.back().next == value._children.size()) {
        nodes[index].last = offset;
        pending.pop_back();
      }
      else {
        const auto& child = value._children[pending.back().next++];
        const auto child_index = nodes.size();
        nodes[index].children.push_back(child_index);
        nodes.push_back({&child, offset});
        pending.push_back({child_index, 0});
      }
    }
  } // slice_index

  auto select(std::size_t first, std::size_t length) const -> text_type {
    const auto last = first + length;
    if (first == 0 && last == nodes.front().last)
      return *nodes.front().source;
    auto result = text_type{};
    result._style = nodes.front().source->_style;
    if (length == 0) return result;

    struct frame { std::size_t node; text_type* output; };
    auto pending = std::vector<frame>{{0, &result}};
    while (!pending.empty()) {
      const auto [index, output] = pending.back();
      pending.pop_back();
      const auto& node = nodes[index];
      output->_style = node.source->_style;
      if (node.source->_text) {
        if (first <= node.first && node.last <= last) {
          output->_text = node.source->_text;
        }
        else {
          const auto start = std::max(first, node.first);
          const auto stop = std::min(last, node.last);
          using string_type = typename text_type::string_type;
          output->_text = std::make_shared<const string_type>(
            node.source->_text->substr(start - node.first, stop - start));
        }
        continue;
      }

      // Child ranges are sorted by source position. Only visit intersecting
      // children, even when splitting a value with many sibling spans.
      const auto begin = std::ranges::upper_bound(node.children, first, {},
        [&](std::size_t child) { return nodes[child].last; });
      const auto end = std::ranges::lower_bound(node.children, last, {},
        [&](std::size_t child) { return nodes[child].first; });
      output->_children.reserve(static_cast<std::size_t>(end - begin));
      for (auto child = begin; child != end; ++child) {
        const auto& selected = nodes[*child];
        if (selected.first != selected.last)
          pending.push_back({*child, &output->_children.emplace_back()});
      }
    }
    return result;
  } // select
}; // slice_index

template<StyledChar Char>
auto styled_text_utilities<Char>::slices(const text_type& text, view_type source,
                                         std::span<const view_type> fields)
  -> std::vector<text_type>
{
  auto result = std::vector<text_type>{};
  result.reserve(fields.size());
  if (fields.empty()) return result;
  const auto index = slice_index{text};
  for (const auto field : fields) {
    const auto offset = field.empty() ? 0
      : static_cast<std::size_t>(field.data() - source.data());
    result.push_back(index.select(offset, field.size()));
  }
  return result;
} // slices

template<StyledChar Char>
auto styled_text_utilities<Char>::slice(const text_type& text,
                                        std::size_t offset, std::size_t length)
  -> text_type
{ return slice_index{text}.select(offset, length); }

template<StyledChar Char>
auto styled_text_utilities<Char>::change_case(const text_type& text,
                                               tjg::detail::case_operation op)
  -> text_type
{
  const auto source = text.text_view();
  if (source.empty()) return text;
  auto spans = std::vector<view_type>{};
  auto offset = std::size_t{0};
  visit_nodes(text, [&](const text_type& node) {
    if (!node._text) return;
    spans.push_back(source.substr(offset, node._text->size()));
    offset += node._text->size();
  });
  const auto words = op == tjg::detail::case_operation::capitalize
                   ? tjg::detail::word_views(source, symbols(text, source))
                   : std::vector<view_type>{};
  auto changed = std::vector<typename text_type::string_type>(spans.size());
  tjg::detail::convert_case_spans<Char>(spans, changed, words, op);

  auto output = text;
  auto index  = std::size_t{0};
  visit_nodes(output, [&](text_type& node) {
    node._flat_text.reset();
    if (!node._text) return;
    if (*node._text != changed[index]) {
      node._text = std::make_shared<const typename text_type::string_type>(
                                                    std::move(changed[index]));
    }
    ++index;
  });
  return output;
} // change_case

template<StyledChar Char>
auto styled_text_utilities<Char>::justify(const text_type& text,
                                          std::size_t width,
                                          tjg::detail::strutil_unit<Char> pad,
                                          tjg::detail::justification align)
  -> text_type
{
  tjg::detail::validate_pad<Char>(pad);
  const auto columns = display_width(text);
  if (columns >= width) return text;
  const auto padding = width - columns;
  const auto left    = tjg::detail::left_padding(align, padding);
  const auto right   = padding - left;

  auto result = text;
  result._flat_text.reset();
  if (result._text) {
    auto& content = result._children.emplace_back();
    content._text = std::move(result._text);
  }
  if (left != 0) {
    result._children.insert(result._children.begin(),
                         text_type{tjg::detail::padding_text<Char>(left, pad)});
  }
  if (right != 0)
    result._children.emplace_back(tjg::detail::padding_text<Char>(right, pad));
  return result;
} // justify

template struct styled_text_utilities<char>;
template struct styled_text_utilities<wchar_t>;
template struct styled_text_utilities<char8_t>;
template struct styled_text_utilities<char16_t>;
template struct styled_text_utilities<char32_t>;

} // tjg::color::detail
