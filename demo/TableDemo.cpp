#include <tjg/color.hpp>
#include <tjg/print.hpp>
#include <utility>

namespace clr = tjg::color;

using clr::styled_text;
using clr::u8styled_text;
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
  tjg::println(row, u8"{:<16.16} {:^12.12} {:>12.12} {:<30.30}",
               cell(std::move(service), service_color),
               cell(std::move(status),  status_color),
               cell(std::move(latency), latency_color),
               cell(std::move(notes),   notes_color));
}

} // local

int main() {
  const styled_text ok  {"OK"  , fg(tc::bright_green)};
  const styled_text warn{"WARN", fg(tc::yellow)};
  const styled_text fail{"FAIL", fg(tc::bright_red)};

  const styled_text nas_note = styled_text{"All", fg(tc::red).bg(tc::cyan)}
                     + " volumes " + styled_text{"healthy", fg(tc::green)};
  const styled_text vpn_note = "Encrypted "
                     + styled_text{"connection", fg(rgb::aquamarine)};
  const styled_text backup_note = styled_text{"Slow", fg(rgb::yellow)}
                     + " - retry scheduled";
  const styled_text db_note = "Connection refused: "
                     + styled_text{"CRITICAL!", critical_style}
                     + " Database service is unavailable";

  auto bold_underline = clr::bold().underline();

  tjg::println("SYSTEM HEALTH DASHBOARD\n");

  print_row("Service"   , "Status" , "Latency", "Notes"       , bold_underline);
  print_row("NAS"       , ok       ,   "12 ms", nas_note);
  print_row(u8"東京 NAS", ok       ,    "9 ms", u8"Café 東京: all systems normal");
  print_row("VPN"       , ok       ,   "38 ms", vpn_note);
  print_row("Backup"    , warn     ,  "215 ms", backup_note       , bold());
  print_row("Database"  , fail     ,      "--", db_note           , bold());
  print_row("Old server", "OFFLINE",      "--", "Maintenance mode", faint());

  tjg::println(u8"\nRequest ID: {:04x} — completed",
               styled(42, fg(tc::bright_cyan)));
} // main
