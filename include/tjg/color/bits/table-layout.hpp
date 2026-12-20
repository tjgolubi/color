/// @file
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#pragma once

#include <tjg/color/styled_text.hpp>

#include <span>
#include <vector>
#include <cstddef>

namespace tjg::color::detail {

struct table_width {
  std::size_t width{};
  std::size_t minimum{};
};

void fit_table(std::span<table_width> columns, std::size_t budget,
               std::size_t gap, bool bordered) noexcept;

template<StyledChar Char>
auto truncate_table_lines(const basic_styled_text<Char>& cell, std::size_t width)
  -> std::vector<basic_styled_text<Char>>;

} // tjg::color::detail
