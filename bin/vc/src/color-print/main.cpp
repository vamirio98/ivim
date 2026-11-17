#include "color_print.h"

#include <fmt/format.h>

#include <iostream>
#include <iterator>
#include <string>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

int main(int argc, char **argv) {
    bool color = true;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            fmt::print("Usage: color-print [--no-color]\nRead [fg=red "
                       "bold]text[/] markup from stdin.\n"
                       "Use [[ for a literal [. Colors are emitted as ANSI "
                       "sequences.\n");
            return 0;
        }
        if (arg == "--no-color")
            color = false;
        else {
            fmt::print(stderr, "Unknown option: {}\n", arg);
            return 2;
        }
    }
    try {
#ifdef _WIN32
        if (_setmode(_fileno(stdin), _O_BINARY) == -1 ||
            _setmode(_fileno(stdout), _O_BINARY) == -1)
            throw std::runtime_error("could not enable binary I/O");
        const auto handle = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode;
        if (color && GetConsoleMode(handle, &mode))
            SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
        const std::string input{std::istreambuf_iterator<char>(std::cin), {}};
        if (std::cin.bad())
            throw std::runtime_error("could not read stdin");
        color_print::print(input, color);
        if (std::fflush(stdout) != 0)
            throw std::runtime_error("could not flush stdout");
        return 0;
    } catch (const std::exception &error) {
        fmt::print(stderr, "color-print: {}\n", error.what());
        return 1;
    }
}
