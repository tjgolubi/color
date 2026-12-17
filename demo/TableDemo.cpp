#include <tjg/color.hpp>
#include <tjg/print.hpp>
#include <utility>

namespace clr = tjg::color;

using clr::styled_text;
using clr::text_style;
using clr::fg;
using clr::bg;
using tc = clr::term_color;
using clr::rgb;
using clr::styled;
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
auto cell(styled_text<char8_t> text, text_style column) -> styled_text<char8_t> {
  return underlay(column, text);
}

// Each field has equal width and precision.
// Long content is truncated; short content is padded.
void print_row(styled_text<char8_t> service,
               styled_text<char8_t> status,
               styled_text<char8_t> latency,
               styled_text<char8_t> notes,
               text_style row = {})
{
  tjg::println(row, u8"{:<16.16} {:^12.12} {:>12.12} {:<30.30}",
               cell(std::move(service), service_color),
               cell(std::move(status),  status_color),
               cell(std::move(latency), latency_color),
               cell(std::move(notes),   notes_color));
}

} // local

int main() {
  tjg::println("SYSTEM HEALTH DASHBOARD\n");

  // Column headings inherit bold and underline from the row.
  print_row("Service", "Status", "Latency", "Notes", clr::bold().underline());

  // Normal row.
  const styled_text ok{"OK", fg(tc::bright_green)};
  const styled_text nas_note = styled_text{"All", fg(tc::red).bg(tc::cyan)}
                      + " volumes " + styled_text{"healthy", fg(tc::green)};
  print_row("NAS", ok, "12 ms", nas_note);

  // UTF-8 display widths: "東京" is 6 bytes but 4 terminal columns.
  // "Café" is 5 bytes but 4 terminal columns.
  print_row(u8"東京 NAS", ok, "9 ms", u8"Café 東京: all systems normal");

  // Two fragments with different foreground colors.
  const styled_text vpn_note = "Encrypted "
                      + styled_text{"connection", fg(rgb::aquamarine)};
  print_row("VPN", ok, "38 ms", vpn_note);

  // Bold row with an independently colored warning.
  const styled_text warn{"WARN", fg(tc::yellow)};
  const styled_text backup_note = styled_text{"Slow", fg(rgb::yellow)}
                         + " - retry scheduled";
  print_row("Backup", warn, "215 ms", backup_note, bold());

  // An absolute red-on-white fragment within the Notes column.
  const styled_text fail{"FAIL", fg(tc::bright_red)};
  const styled_text db_note = "Connection refused: "
                     + styled_text{"CRITICAL!", critical_style}
                     + " Database service is unavailable";
  print_row("Database", fail, "--", db_note, bold());

  // Faint row emphasis, retaining the column backgrounds.
  print_row("Old server", "OFFLINE", "--", "Maintenance mode", faint());

  // Style only the hexadecimal ID; the suffix uses the surrounding style.
  tjg::println(u8"\nRequest ID: {:04x} — completed",
               styled(42, fg(tc::bright_cyan)));
} // main
