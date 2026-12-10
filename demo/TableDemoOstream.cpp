#include <tjg/color.hpp>

#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <cstddef>

using tjg::color::u8styled_text;
using tjg::color::text_style;
using tjg::color::fg;
using tjg::color::bg;
using tc = tjg::color::term_color;
using tjg::color::rgb;
using tjg::color::bold;
using tjg::color::faint;

namespace {

// Each column has a distinct background color.
constexpr auto service_color = fg(tc::white).bg(rgb::dark_blue);
constexpr auto status_color  = fg(tc::white).bg(rgb::dark_green);
constexpr auto latency_color = fg(tc::white).bg(rgb::dark_golden_rod);
constexpr auto notes_color   = fg(tc::white).bg(rgb::indigo);

// An absolute style replaces inherited styling.
constexpr auto critical_style =
    fg(rgb::red).bg(rgb::white).bold().blink().absolute();

// Apply column defaults without overriding existing styles.
auto cell(u8styled_text text, text_style column, text_style row)
  -> u8styled_text
{
  text.underlay(column.underlay(row));
  return text;
}

auto center(u8styled_text text, std::size_t columns) -> u8styled_text {
  const auto width = tjg::color::display_width(text);
  if (width >= columns) return text;
  auto padding = columns - width;
  auto left    = padding / 2;
  auto right   = padding - left;
  auto result = u8styled_text{};
  result += std::u8string(left, ' ');
  result += std::move(text);
  result += std::u8string(right, ' ');
  return result;
} // center

// Each field has a minimum width.
// Long content is not truncated; short content is padded.
void print_row(std::ostream& out,
               u8styled_text service,
               u8styled_text status,
               u8styled_text latency,
               u8styled_text notes,
               text_style row = {})
{
  // setw() applies to one cell. Width is a minimum, so use notes that fit.
  out        << std::left << std::setw(16)
             << cell(std::move(service), service_color, row)
      << ' ' << cell(center(std::move(status), 12), status_color, row)
      << ' ' << std::right << std::setw(12)
             << cell(std::move(latency), latency_color, row)
      << ' ' << std::left << std::setw(30)
             << cell(std::move(notes),   notes_color, row) << '\n';
}

} // local

int main() {
  auto& out = std::cout;
  out << "SYSTEM HEALTH DASHBOARD\n\n";

  // Column headings inherit bold and underline from the row.
  print_row(out, u8"Service", u8"Status", u8"Latency", u8"Notes", bold().underline());

  // Normal row.
  const auto ok = u8styled_text{u8"OK", fg(tc::bright_green)};
  const auto nas_note = u8styled_text{u8"All", fg(tc::red).bg(tc::cyan)}
                    + u8" volumes " + u8styled_text{u8"healthy", fg(tc::green)};
  print_row(out, u8"NAS", ok, u8"12 ms", nas_note);

  // UTF-8 display widths: "東京" is 6 bytes but 4 terminal columns.
  // "Café" is 5 bytes but 4 terminal columns.
  print_row(out, u8"東京 NAS", ok, u8"9 ms", u8"Café 東京: all systems normal");

  // Two fragments with different foreground colors.
  const auto vpn_note = u8"Encrypted "
                      + u8styled_text{u8"connection", fg(rgb::aquamarine)};
  print_row(out, u8"VPN", ok, u8"38 ms", vpn_note);

  // Bold row with an independently colored warning.
  const auto warn = u8styled_text{u8"WARN", fg(tc::yellow)};
  const auto backup_note = u8styled_text{u8"Slow", fg(rgb::yellow)}
                         + u8" - retry scheduled";
  print_row(out, u8"Backup", warn, u8"215 ms", backup_note, bold());

  // An absolute red-on-white fragment within the Notes column.
  const auto fail = u8styled_text{u8"FAIL", fg(tc::bright_red)};
  const auto db_note = u8"Connection refused: "
                     + u8styled_text{u8"CRITICAL!", critical_style};
  print_row(out, u8"Database", fail, u8"--", db_note, bold());

  // Faint row emphasis, retaining the column backgrounds.
  print_row(out, u8"Old server", u8"OFFLINE", u8"--", u8"Maintenance mode", faint());

  // Style only the hexadecimal ID; the suffix uses the surrounding style.
  // The underlying integer inserter handles the base, fill, and field width.
  out << "\nRequest ID: " << std::hex << std::right << std::setfill('0')
      << std::setw(4) << styled(42, fg(tc::bright_cyan))
      << std::dec << std::setfill(' ') << " — completed\n";
} // main
