/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/styled_text.hpp>

#include <span>
#include <vector>
#include <cstddef>

namespace tjg::color::detail {

inline constexpr std::size_t table_gap = 3;

struct table_width {
  std::size_t width{};
  bool fixed{};
};

void fit_table(std::span<table_width> columns, std::size_t budget,
               bool bordered) noexcept;

template<StyledChar Char>
auto truncate_table_lines(const basic_styled_text<Char>& cell, std::size_t width)
  -> std::vector<basic_styled_text<Char>>;

} // tjg::color::detail
