#include <tjg/color.hpp>

namespace clr = tjg::color;

using clr::styled_text;
using clr::u8styled_text;
using clr::text_style;
using clr::fg;
using tc = clr::term_color;
using clr::rgb;
using clr::styled;
using clr::bold;
using clr::faint;

namespace {

// Each column has a distinct background color.
constexpr text_style column_style[] = {
  fg(tc::white).bg(rgb::dark_blue),
  fg(tc::white).bg(rgb::dark_green),
  fg(tc::white).bg(rgb::dark_golden_rod),
  fg(tc::white).bg(rgb::indigo)
};

// An absolute style replaces inherited styling.
constexpr auto critical_style =
                          fg(rgb::red).bg(rgb::white).bold().blink().absolute();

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

  u8styled_text cells[7][4] = {
    {"Service"   , "Status" , "Latency", "Notes"},
    {"NAS"       , ok       ,   "12 ms", nas_note},
    {u8"東京 NAS", ok       ,    "9 ms", u8"Café 東京: all systems normal"},
    {"VPN"       , ok       ,   "38 ms", vpn_note},
    {"Backup"    , warn     ,  "215 ms", backup_note},
    {"Database"  , fail     ,      "--", db_note},
    {"Old server", "OFFLINE",      "--", "Maintenance mode"}
  }; // cells

  constexpr text_style row_style[] = {
    bold().underline(), {}, {}, {}, bold(), bold(), faint()
  };

  // Supply column colors and row emphasis while preserving cell styles.
  for (auto row = 0; row < 7; ++row) {
    for (auto col = 0; col < 4; ++col)
      cells[row][col].underlay(column_style[col]).underlay(row_style[row]);
  }

  tjg::println("SYSTEM HEALTH DASHBOARD\n");

  tjg::println(u8"{:.1|<16!|^12!|>12!|<30!}", clr::table(cells));

  tjg::println(u8"\nRequest ID: {:04x} — completed",
               styled(42, fg(tc::bright_cyan)));
} // main
