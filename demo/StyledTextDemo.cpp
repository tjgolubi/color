#include <tjg/color.hpp>
#include <tjg/print.hpp>

int main() {
  namespace clr = tjg::color;
  using namespace clr;
  using enum clr::term_color;

  // Starting with two styled children creates an unstyled parent. Appending
  // later spans then preserves their own colors and the plain separators.
  auto red_text = underlay(fg(red), "red text with "
                + bold("nested bold") + " still red");

  auto line = red_text
            + " | " + underlay(bg(blue), "blue background")
            + " | " + absolute(underline("reset+underline only"))
            + " | " + reverse(overlay(fg(red), "reverse red"));

  tjg::println("{}", line);

  auto line2 = "This is part1.  " + line + "  This is part2.";
  constexpr auto surrounding = fg(white).bg(gray).strike();

  // Defaults preserve each part's explicit colors and absolute scopes.
  tjg::println("Underlay:");
  tjg::println("{}", underlay(surrounding, line2));

  // Overrides replace colors throughout relative parts; absolute scopes stay.
  tjg::println("Overlay:");
  tjg::println("{}", overlay(surrounding, line2));
} // main
