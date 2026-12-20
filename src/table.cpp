/// @file
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/table-layout.hpp>

#include <algorithm>
#include <numeric>

namespace tjg::color::detail {

void fit_table(std::span<table_width> columns, std::size_t budget,
               std::size_t gap, bool bordered) noexcept
{
  if (columns.empty()) return;
  // The two outer borders and their inner padding cost one gap plus one.
  const auto reserve = [&](std::size_t n) { budget -= std::min(budget, n); };
  if (bordered) {
    reserve(gap);
    reserve(1);
  }
  for (std::size_t i = 1; i < columns.size(); ++i) reserve(gap);
  auto high = std::size_t{0};
  for (auto& col : columns) {
    col.minimum = std::max(col.minimum, std::min(min_wrap_width, col.width));
    high = std::max(high, col.width);
  }

  // Find the largest common cap that fits all resolved bounds. If even
  // the minimums overflow the budget, a cap of zero assigns every minimum.
  auto low = std::size_t{0};
  while (low < high) {
    const auto cap = std::midpoint(high, low);
    auto remaining = budget;
    bool fits = true;
    for (const auto& col : columns) {
      const auto width = std::clamp(cap, col.minimum, col.width);
      if (width > remaining) {
        fits = false;
        break;
      }
      remaining -= width;
    }
    if (fits) low = cap;
    else high = cap - 1;
  }
  for (const auto& col : columns) {
    reserve(std::clamp(low, col.minimum, col.width));
  }
  for (auto& col : columns) {
    const auto ideal = col.width;
    col.width = std::clamp(low, col.minimum, ideal);
    if (budget != 0 && col.width == low && col.width < ideal) {
      ++col.width;
      --budget;
    }
  }
} // fit_table

} // tjg::color::detail
