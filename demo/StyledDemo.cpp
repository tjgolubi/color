#include <tjg/color.hpp>
#include <tjg/print.hpp>

int main() {
  namespace clr = tjg::color;
  using namespace clr;
  using enum clr::term_color;

  tjg::println("{} {} {} | {} | {} | {}",
            styled("red text with", fg(red)),
            styled("nested bold", fg(red).bold()),
            styled("still red", fg(red)),
            styled("blue background", bg(blue)),
            styled("reset+underline only", text_style{}.absolute().underline()),
            styled("reverse red", fg(red).reverse()));

  constexpr auto surrounding = fg(white).bg(gray).strike();

  tjg::println(surrounding, "{} {} {} | {} | {} | {}",
            styled("red text with", fg(red)),
            styled("nested bold", fg(red).bold()),
            styled("still red", fg(red)),
            styled("blue background", bg(blue)),
            styled("reset+underline only", text_style{}.absolute().underline()),
            styled("reverse red", fg(red).reverse()));
} // main
