#include "color_print.h"

#include <fmt/color.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void check(bool condition, const char* name) {
  if (!condition) { std::cerr << "FAILED: " << name << '\n'; std::exit(1); }
}
void invalid(std::string_view input, std::size_t offset) {
  try { color_print::render(input); }
  catch (const color_print::parse_error& error) {
    check(error.offset() == offset, "error offset");
    return;
  }
  check(false, "expected parse_error");
}
}  // namespace

int main() {
  using color_print::render;
  check(render("").empty(), "empty input");
  check(render("plain {} UTF-8: \xe4\xbd\xa0\xe5\xa5\xbd\r\n") ==
        "plain {} UTF-8: \xe4\xbd\xa0\xe5\xa5\xbd\r\n", "literal text");
  check(render("[[red] [[] [[/]") == "[red] [] [/]", "escaped brackets");
  check(render("[red][/]after") == "after", "empty span");
  check(render("[fg=red][bg=green][fg=blue]hello[/][/][/]", false) == "hello",
        "plain text mode");
  check(render("[fg=red][bg=green][fg=blue]hello[/][/][/]") ==
        fmt::format(fmt::fg(fmt::color::blue) | fmt::bg(fmt::color::green), "hello"),
        "required nesting");
  check(render("[red]a[blue]b[/]c[/]d") ==
        fmt::format(fmt::fg(fmt::color::red), "a") +
        fmt::format(fmt::fg(fmt::color::blue), "b") +
        fmt::format(fmt::fg(fmt::color::red), "c") + "d", "restore outer color");
  check(render("[bold]a[italic bg=#123aBC]b[/]c[/]") ==
        fmt::format(fmt::emphasis::bold, "a") +
        fmt::format(fmt::emphasis::bold | fmt::emphasis::italic | fmt::bg(fmt::rgb(0x123abc)), "b") +
        fmt::format(fmt::emphasis::bold, "c"), "emphasis and RGB");
  check(render("[red bold]a[normal]b[/][fg=default]c[/]d[/]") ==
        fmt::format(fmt::fg(fmt::color::red) | fmt::emphasis::bold, "a") + "b" +
        fmt::format(fmt::emphasis::bold, "c") +
        fmt::format(fmt::fg(fmt::color::red) | fmt::emphasis::bold, "d"), "reset inheritance");
  check(render("[ fg=red, bg=blue, underline ]x[/]", false) == "x", "combined tag");
  check(render("[alice_blue]x[/]") == fmt::format(fmt::fg(fmt::color::alice_blue), "x"),
        "fmt named colors");
  invalid("[/]", 0);
  invalid("a[red", 1);
  invalid("[red]a", 0);
  invalid("[red][bold]a[/]", 0);
  invalid("[]", 0);
  invalid("[ , ]", 0);
  invalid("[unknown]x[/]", 1);
  invalid("[fg=#12345g]x[/]", 1);
  invalid("[fg=]x[/]", 1);
  try { render("[invalid]", false); check(false, "plain mode validates"); }
  catch (const color_print::parse_error&) {}

  std::string deep;
  for (int i = 0; i < 10000; ++i) deep += "[bold]";
  deep += 'x';
  for (int i = 0; i < 10000; ++i) deep += "[/]";
  check(render(deep, false) == "x", "deep nesting without recursion");

  auto* file = std::tmpfile();
  check(file != nullptr, "temporary output file");
  try { color_print::print(file, "prefix[red]"); check(false, "invalid print"); }
  catch (const color_print::parse_error&) {}
  check(std::ftell(file) == 0, "invalid markup writes nothing");
  const std::string binary("a\0b\r\n", 6);
  color_print::print(file, binary);
  std::rewind(file);
  std::string actual(binary.size(), '\0');
  check(std::fread(actual.data(), 1, actual.size(), file) == binary.size() && actual == binary,
        "binary output preserved");
  std::fclose(file);
  try { color_print::print(static_cast<std::FILE*>(nullptr), "x"); check(false, "null stream"); }
  catch (const std::invalid_argument&) {}
  std::cout << "All parser and output tests passed\n";
}
