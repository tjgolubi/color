/// @file
/// ANSI SGR style writer.
/// @copyright 2026 Terry Golubiewski, all rights reserved.

#pragma once

#include "style_writer.hpp"
#include "sgr-support.hpp"

#include <iosfwd>
#include <concepts>
#include <cstdio>

namespace tjg::color::detail {

/**
 * Emits ANSI SGR sequences for standalone style values and style transitions.
 * Text and repeated fill use the unchanged output provided by style_writer.
 * @tparam Char Output character type, either char or wchar_t.
 */
template<CharType Char>
class sgr_writer : public style_writer<Char> {
  /**
   * Writes a standalone SGR sequence for `style`. An empty style emits
   * nothing. The tracked style is unchanged.
   * Exceptions from the sink propagate.
   */
  void write_style(render_context<Char>& out,
                   const text_style& style) const override
  {
    auto sgr = basic_sgr_buffer<Char>{};
    append_sgr(sgr, style);
    if (!sgr.empty()) out.write(sgr.view());
  }

  /**
   * Writes the SGR sequence that changes the tracked style to `style`.
   * An absolute style starts by resetting terminal styles to their defaults.
   * The sink is called only when the transition produces a sequence.
   * Exceptions from the sink propagate.
   */
  void transition_style(render_context<Char>& out,
                        const text_style& style) const override
  {
    auto sgr = basic_sgr_buffer<Char>{};
    append_sgr_transition(sgr, style, this->style());
    if (!sgr.empty()) out.write(sgr.view());
  }
}; // sgr_writer

} // tjg::color::detail

namespace tjg::color {

/**
 * Selects SGR output while forwarding to an existing stream or file.
 * A temporary adapter can be passed directly to `std::print()`. The borrowed
 * destination must remain valid for the adapter's lifetime.
 */
template<typename Destination>
  requires (std::same_as<Destination, std::ostream&>
         || std::same_as<Destination, std::FILE*>)
class sgr_writer_adapter {
  Destination _destination;
  detail::sgr_writer<char> _writer;
  scoped_style_writer<char> _scope;

public:
  /// Borrows `destination` and installs the adapter's SGR writer.
  explicit sgr_writer_adapter(Destination destination)
    : _destination{destination}, _scope{_writer} {}

  /// Returns the borrowed destination to the output function.
  operator Destination() const noexcept { return _destination; }
}; // sgr_writer_adapter

sgr_writer_adapter(std::ostream&) -> sgr_writer_adapter<std::ostream&>;
sgr_writer_adapter(std::FILE*) -> sgr_writer_adapter<std::FILE*>;

} // tjg::color
