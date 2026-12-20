/// @file
/// @copyright 2026 Terry Golubiewski, all rights reserved.
#include <tjg/color.hpp>

int main() {
  using namespace tjg::color;
  const u8styled_text tasks[][3] = {
    {bold("ID"), bold("Team"), bold("Task")},
    { "7"      , u8"東京"    , "Check the packaging instructions on a "
                               "clean machine."},
    {"42"      , "Paris"     , reverse("Publish the guide.")}
  };
  tjg::println(u8"{:={}|>3|^|<0.2}", table(tasks), 42);
} // main
