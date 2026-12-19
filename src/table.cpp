/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color/bits/table-layout.hpp>

#include <algorithm>
#include <numeric>

namespace tjg::color::detail {

void fit_table(std::span<table_width> columns, std::size_t budget,
               bool bordered) noexcept
{
  if (columns.empty()) return;
  // Each border edge occupies two columns. Saturate at zero when even
  // the fixed cells and separators exceed the soft limit.
  const auto reserve = [&](std::size_t n) { budget -= std::min(budget, n); };
  if (bordered) reserve(table_gap + 1);
  for (std::size_t i = 1; i < columns.size(); ++i) reserve(table_gap);
  auto high = min_wrap_width;
  for (const auto& col : columns) {
    if (col.fixed) reserve(col.width);
    else high = std::max(high, col.width);
  }

  // Find the largest common cap that fits. Never widen a short column.
  auto low = min_wrap_width;
  while (low < high) {
    const auto cap = std::midpoint(high, low);
    auto remaining = budget;
    bool fits = true;
    for (const auto& col : columns) {
      if (col.fixed) continue;
      const auto width = std::min(cap, col.width);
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
    if (!col.fixed) reserve(std::min(low, col.width));
  }
  for (auto& col : columns) {
    if (col.fixed || col.width <= low) continue;
    col.width = low;
    if (budget != 0) {
      ++col.width;
      --budget;
    }
  }
}

} // tjg::color::detail
