#include <tjg/color.hpp>

#include <print>
#include <utility>

using tjg::color::u8styled_text;
using tjg::color::text_style;
using tjg::color::fg;
using tjg::color::bg;
using tc = tjg::color::term_color;
using tjg::color::rgb;
using tjg::color::styled;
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
auto cell(u8styled_text text, text_style column) -> u8styled_text {
  return underlay(column, text);
}

// Each field has equal width and precision.
// Long content is truncated; short content is padded.
void print_row(u8styled_text service,
               u8styled_text status,
               u8styled_text latency,
               u8styled_text notes,
               text_style row = {})
{
  tjg::color::println(row, "{:<16.16} {:^12.12} {:>12.12} {:<30.30}",
               cell(std::move(service), service_color),
               cell(std::move(status),  status_color),
               cell(std::move(latency), latency_color),
               cell(std::move(notes),   notes_color));
}

} // local

int main() {
  tjg::color::println("SYSTEM HEALTH DASHBOARD\n");

  // Column headings inherit bold and underline from the row.
  print_row(u8"Service", u8"Status", u8"Latency", u8"Notes", tjg::color::bold().underline());

  // Normal row.
  const auto ok = u8styled_text{u8"OK", fg(tc::bright_green)};
  const auto nas_note = u8styled_text{u8"All", fg(tc::red).bg(tc::cyan)}
                      + u8" volumes " + u8styled_text{u8"healthy", fg(tc::green)};
  print_row(u8"NAS", ok, u8"12 ms", nas_note);

  // UTF-8 display widths: "東京" is 6 bytes but 4 terminal columns.
  // "Café" is 5 bytes but 4 terminal columns.
  print_row(u8"東京 NAS", ok, u8"9 ms", u8"Café 東京: all systems normal");

  // Two fragments with different foreground colors.
  const auto vpn_note = u8"Encrypted "
                      + u8styled_text{u8"connection", fg(rgb::aquamarine)};
  print_row(u8"VPN", ok, u8"38 ms", vpn_note);

  // Bold row with an independently colored warning.
  const auto warn = u8styled_text{u8"WARN", fg(tc::yellow)};
  const auto backup_note = u8styled_text{u8"Slow", fg(rgb::yellow)}
                         + u8" - retry scheduled";
  print_row(u8"Backup", warn, u8"215 ms", backup_note, bold());

  // An absolute red-on-white fragment within the Notes column.
  const auto fail = u8styled_text{u8"FAIL", fg(tc::bright_red)};
  const auto db_note = u8"Connection refused: "
                     + u8styled_text{u8"CRITICAL!", critical_style}
                     + u8" Database service is unavailable";
  print_row(u8"Database", fail, u8"--", db_note, bold());

  // Faint row emphasis, retaining the column backgrounds.
  print_row(u8"Old server", u8"OFFLINE", u8"--", u8"Maintenance mode", faint());

  // Style only the hexadecimal ID; the suffix uses the surrounding style.
  tjg::color::println("\nRequest ID: {:04x} — completed",
               styled(42, fg(tc::bright_cyan)));
} // main
