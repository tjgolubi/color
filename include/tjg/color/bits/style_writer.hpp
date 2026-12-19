/// @file
/// Style writers and their output adapters.
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/text_style.hpp>
#include "error-support.hpp"
#include <tjg/utility.hpp>

#include <string_view>
#include <stdexcept>
#include <algorithm>
#include <iterator>
#include <mutex>
#include <utility>
#include <cstddef>

namespace tjg::color {

namespace detail {

/// Output sink for encoded text and style sequences.
template<typename Char>
class render_context {
public:
  virtual ~render_context() = default;

  /// Writes `count` complete copies of `text` in order.
  virtual void write(std::basic_string_view<Char> text, std::size_t count = 1)
    = 0;

  /// Writes `count` copies of `ch`.
  virtual void write(Char ch, std::size_t count = 1)
  { write(std::basic_string_view<Char>{&ch, 1}, count); }
}; // render_context

/// Adapts an output iterator to a render context.
template<typename Char, typename OutputIt>
class iterator_output final : public render_context<Char> {
  OutputIt _out;
  bool     _can_write = true;

public:
  /// Takes ownership of the iterator at its current position.
  explicit iterator_output(OutputIt out) : _out{std::move(out)} {}

  /// Copies the complete view `count` times and advances the iterator.
  void write(std::basic_string_view<Char> text, std::size_t count = 1) override
  {
    if (!_can_write)
      tjg::detail::Throw(std::runtime_error{"output iterator unavailable"});

    _can_write = false;
    for (std::size_t i = 0; i < count; ++i)
      _out = std::ranges::copy(text, std::move(_out)).out;
    _can_write = true;
  }

  /// Writes a repeated character without moving the stored iterator.
  void write(Char ch, std::size_t count = 1) override {
    if (!_can_write)
      tjg::detail::Throw(std::runtime_error{"output iterator unavailable"});

    for (std::size_t i = 0; i < count; ++i)
      *_out++ = ch;
  }

  /// Moves out the advanced iterator for the caller to continue writing.
  auto take_iterator() && -> OutputIt { return std::move(_out); }
}; // iterator_output

/**
 * Writes styled text to a render context. The base implementation copies text
 * unchanged and tracks style transitions without emitting style sequences.
 * Derived writers can encode transitions and transform text for their output
 * format.
 */
template<typename Char>
class style_writer {
  text_style _style{};

  using context = render_context<Char>;

  /// Emits the requested style.
  /// The default implementation succeeds without writing anything.
  virtual void write_style(context&, const text_style&) const {}

  /// Emits a transition from style() to the requested style.
  /// The default implementation succeeds without writing anything.
  virtual void transition_style(context&, const text_style&) const {}

  /// Writes `count` copies of `text` under the current style.
  /// The default implementation forwards the text to the sink.
  virtual void write_text(context& ctx, std::basic_string_view<Char> text,
                          std::size_t count) const
  {
    if (text.size() == 1) ctx.write(text.front(), count);
    else ctx.write(text, count);
  }

  /// Writes `count` copies of `ch` under the current style.
  /// The default implementation delegates to write_text().
  virtual void write_chars(context& ctx, std::size_t count, Char ch) const
  { write_text(ctx, std::basic_string_view<Char>{&ch, 1}, count); }

public:
  style_writer() = default;
  virtual ~style_writer() = default;

  /// Returns the tracked style with its absolute flag cleared.
  [[nodiscard]]
  const text_style& style() const noexcept { return _style; }

  /// Sets the tracked style without writing output, clearing its absolute flag.
  void reset(text_style ts = {}) noexcept { _style = ts.absolute(false); }

  /**
   * Writes a standalone style value without changing the tracked style.
   * The base writer emits nothing. Exceptions from the writer propagate.
   * @param ctx Output context that receives the encoded style.
   * @param ts Style value to encode.
   */
  void write(context& ctx, const text_style& ts) const
  { write_style(ctx, ts); }

  /**
   * Applies `ts` immediately, even when no text follows. The style hook sees
   * the absolute flag as supplied. On success, the stored style has that flag
   * cleared. If the transition throws, the tracked style is unchanged.
   */
  void flush(context& ctx, text_style ts) {
    if (ts == _style) return;
    transition_style(ctx, ts);
    reset(ts);
  }

  /// Applies a style through an iterator and returns its advanced position
  /// through `iter` on success.
  template<std::output_iterator<Char> OutputIt>
  void flush(OutputIt& iter, text_style ts) {
    auto out = iterator_output<Char, OutputIt>{std::move(iter)};
    flush(out, ts);
    iter = std::move(out).take_iterator();
  }

  /**
   * Applies `ts`, then writes `count` copies of the complete text view.
   * Empty text and a zero count succeed without applying the style.
   */
  void write(context& ctx, const text_style& ts,
             std::basic_string_view<Char> text, std::size_t count = 1)
  {
    if (text.empty() || count == 0) return;
    flush(ctx, ts);
    write_text(ctx, text, count);
  }

  /**
   * Applies `ts`, then writes `count` copies of `ch`.
   * A zero count succeeds without applying the style.
   */
  void write(context& ctx, const text_style& ts, std::size_t count, Char ch) {
    if (count == 0) return;
    flush(ctx, ts);
    write_chars(ctx, count, ch);
  }
}; // style_writer

/// Serializes writer selection and styled output across character types.
auto style_writer_mutex() -> std::recursive_mutex&;

/**
 * Returns the installed writer for `Char`. The initial writer emits SGR.
 * Hold style_writer_mutex() throughout access to the writer.
 */
template<CharType Char>
auto get_style_writer() noexcept -> style_writer<Char>&;

/**
 * Installs a process-wide writer for `Char` and returns the previous writer.
 * An installed writer must remain alive while selected.
 * The caller must hold style_writer_mutex().
 */
template<CharType Char>
auto exchange_style_writer(style_writer<Char>& writer) noexcept
  -> style_writer<Char>*;

} // detail

/**
 * Installs a writer for `Char` and restores the previous selection on
 * destruction. Holds the writer mutex for the guard's lifetime. The writer
 * must outlive the guard. Destroy guards on the constructing thread in
 * reverse nesting order.
 */
template<CharType Char>
class scoped_style_writer {
  std::lock_guard<std::recursive_mutex> _lock{detail::style_writer_mutex()};
  detail::style_writer<Char>*           _previous;

public:
  /// Selects `writer` for the lifetime of this guard.
  explicit scoped_style_writer(detail::style_writer<Char>& writer)
    : _previous{detail::exchange_style_writer(writer)} {}

  /// Restores the previous writer.
  ~scoped_style_writer() { detail::exchange_style_writer(*_previous); }

  scoped_style_writer(const scoped_style_writer&) = delete;
  void operator=(const scoped_style_writer&) = delete;
}; // scoped_style_writer

} // tjg::color
