/// @file
/// Style writer for tagged() markup.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include "style_writer.hpp"
#include <tjg/inline_buffer.hpp>

#include <concepts>
#include <iosfwd>
#include <string>
#include <string_view>

#include <cstdio>

namespace tjg::color {

namespace detail {

void append_tagged_transition(basic_inline_buffer<char>& out,
                              const text_style& before, const text_style& after);

} // detail

/**
 * Writes tagged() markup for the colors and emphasis applied to text.
 * The output represents rendered spans with terminal defaults as the
 * outer style. Shared outer tags stay open across style changes.
 * Restore the entry style through flush() to close the final tags.
 * Standalone style values produce no markup.
 */
template<CharType Char>
class tagged_writer : public detail::style_writer<Char> {
  void transition_style(detail::render_context<Char>& out,
                        const text_style& style) const override
  {
    auto tag = basic_inline_buffer<char>{};
    detail::append_tagged_transition(tag, this->style(), style);
    if (tag.empty()) return;

    if constexpr (std::same_as<Char, char>) {
      out.write(tag.view());
    } else {
      auto wide = basic_inline_buffer<Char>{};
      wide.append(tag.view());
      out.write(wide.view());
    }
  } // transition_style

  void write_text(detail::render_context<Char>& out,
                  std::basic_string_view<Char> text,
                  std::size_t count) const override
  {
    constexpr std::basic_string_view<Char> delimiters = [] {
      if constexpr (std::same_as<Char, char>) return "\\<>*_`~";
      else return L"\\<>*_`~";
    }();
    const auto first = text.find_first_of(delimiters);
    if (first == text.npos) {
      out.write(text, count);
      return;
    }

    auto escaped = std::basic_string<Char>{text.substr(0, first)};
    for (const auto ch : text.substr(first)) {
      if (delimiters.find(ch) != delimiters.npos) escaped.push_back(Char{'\\'});
      escaped.push_back(ch);
    }
    out.write(escaped, count);
  } // write_text
}; // tagged_writer

/**
 * Selects tagged markup while forwarding to a borrowed stream or file.
 * The destination must outlive the adapter.
 */
template<typename Destination>
  requires (std::same_as<Destination, std::ostream&>
         || std::same_as<Destination, std::FILE*>)
class tagged_writer_adapter {
  Destination               _destination;
  tagged_writer<char>       _writer;
  scoped_style_writer<char> _scope;

public:
  /// Borrows `destination` and installs the adapter's tagged writer.
  explicit tagged_writer_adapter(Destination destination)
    : _destination{destination}, _scope{_writer} {}

  /// Returns the borrowed destination to the output function.
  operator Destination() const noexcept { return _destination; }
}; // tagged_writer_adapter

tagged_writer_adapter(std::ostream&) -> tagged_writer_adapter<std::ostream&>;
tagged_writer_adapter(std::FILE*)    -> tagged_writer_adapter<std::FILE*>;

} // tjg::color
