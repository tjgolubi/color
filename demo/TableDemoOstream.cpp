#include <tjg/color.hpp>

#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <cstddef>

namespace clr = tjg::color;

using clr::styled_text;
using clr::text_style;
using clr::fg;
using clr::bg;
using tc = clr::term_color;
using clr::rgb;
using clr::bold;
using clr::faint;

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
auto cell(styled_text<char8_t> text, text_style column, text_style row)
  -> styled_text<char8_t>
{
  text.underlay(column.underlay(row));
  return text;
}

// Each field has a minimum width.
// Long content is not truncated; short content is padded.
void print_row(std::ostream& out,
               styled_text<char8_t> service,
               styled_text<char8_t> status,
               styled_text<char8_t> latency,
               styled_text<char8_t> notes,
               text_style row = {})
{
  // setw() applies to one cell. Width is a minimum, so use notes that fit.
  out        << std::left << std::setw(16)
             << cell(std::move(service), service_color, row)
      << ' ' << cell(clr::center(status, 12), status_color, row)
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
  print_row(out, "Service", "Status", "Latency", "Notes", bold().underline());

  // Normal row.
  const styled_text ok{"OK", fg(tc::bright_green)};
  const styled_text nas_note = styled_text{"All", fg(tc::red).bg(tc::cyan)}
                    + " volumes " + styled_text{"healthy", fg(tc::green)};
  print_row(out, "NAS", ok, "12 ms", nas_note);

  // UTF-8 display widths: "東京" is 6 bytes but 4 terminal columns.
  // "Café" is 5 bytes but 4 terminal columns.
  print_row(out, u8"東京 NAS", ok, "9 ms", u8"Café 東京: all systems normal");

  // Two fragments with different foreground colors.
  const styled_text vpn_note = "Encrypted "
                      + styled_text{"connection", fg(rgb::aquamarine)};
  print_row(out, "VPN", ok, "38 ms", vpn_note);

  // Bold row with an independently colored warning.
  const styled_text warn{"WARN", fg(tc::yellow)};
  const styled_text backup_note = styled_text{"Slow", fg(rgb::yellow)}
                         + " - retry scheduled";
  print_row(out, "Backup", warn, "215 ms", backup_note, bold());

  // An absolute red-on-white fragment within the Notes column.
  const styled_text fail{"FAIL", fg(tc::bright_red)};
  const styled_text db_note = "Connection refused: "
                     + styled_text{"CRITICAL!", critical_style};
  print_row(out, "Database", fail, "--", db_note, bold());

  // Faint row emphasis, retaining the column backgrounds.
  print_row(out, "Old server", "OFFLINE", "--", "Maintenance mode", faint());

  // Style only the hexadecimal ID; the suffix uses the surrounding style.
  // The underlying integer inserter handles the base, fill, and field width.
  out << "\nRequest ID: " << std::hex << std::right << std::setfill('0')
      << std::setw(4) << styled(42, fg(tc::bright_cyan))
      << std::dec << std::setfill(' ') << styled_text{u8" — completed\n"};
} // main
