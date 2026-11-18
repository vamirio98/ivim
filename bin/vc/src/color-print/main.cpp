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
        // 禁用 CRT 的换行转换和文本 EOF 处理，保留管道中的原始字节。
        if (_setmode(_fileno(stdin), _O_BINARY) == -1 ||
            _setmode(_fileno(stdout), _O_BINARY) == -1)
            throw std::runtime_error("could not enable binary I/O");
        // 仅控制台句柄尝试启用 ANSI；输出到文件或管道时直接保留转义序列。
        const auto handle = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode;
        if (color && GetConsoleMode(handle, &mode))
            SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
        // 读取至 EOF 而非逐行解析，让标签可以跨行，并在完整验证后统一输出。
        const std::string input{std::istreambuf_iterator<char>(std::cin), {}};
        if (std::cin.bad())
            throw std::runtime_error("could not read stdin");
        color_print::print(input, color);
        // fwrite 成功不代表缓冲数据已写入目标，退出前还需检查刷新结果。
        if (std::fflush(stdout) != 0)
            throw std::runtime_error("could not flush stdout");
        return 0;
    } catch (const std::exception &error) {
        fmt::print(stderr, "color-print: {}\n", error.what());
        return 1;
    }
}
