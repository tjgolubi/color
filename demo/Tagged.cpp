/// Prints a styled release note at different widths and alignments.
#include <tjg/color.hpp>
#include <tjg/print.hpp>

#include <string_view>

int main() {
  namespace clr = tjg::color;
  using em = clr::emphasis;
  using namespace clr;

  constexpr std::basic_string_view prose =
    "<bold white on dark_blue>Release highlights</>\n\n"
    "<cyan>Task reports now wrap <yellow>**long descriptions and notes**</> "
    "to fit the report. The full note _stays visible_ in a narrow column.</>\n"
    "\n"
    u8"**👉 Tip 👈** Open a task to read its full history. 🙂";

  const basic_styled_text note = tagged(prose);

  auto heading_emphasis = em::reverse | em::bold;

  tjg::println(u8"{:^80}\n\n{:<40}\n",
               styled(">>> 40 columns, left aligned <<<", heading_emphasis),
               wrapped(note));

  tjg::println(u8"{:^80}\n\n{:>40}\n",
               styled(">>> 40 columns, right aligned <<<", heading_emphasis),
               wrapped(note));

  tjg::println(u8"{:^80}\n\n{:<64}\n",
               styled(">>> 64 columns, left aligned <<<", heading_emphasis),
               wrapped(note));
} // main
