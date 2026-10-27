# color-print

基于 C++17 和 fmt **12.2.0** 的彩色文本库及管道命令行程序。除 C++ 标准库外仅依赖 fmt。

## 构建

fmt 由父仓库的 Git 子模块管理，固定在 `../lib/fmt`，不要更新版本。首次克隆父仓库后，在父仓库根目录执行：

```sh
git submodule update --init --recursive
```

在本目录构建并运行测试（Windows 使用 MinGW 时可添加 `-G "MinGW Makefiles"`）：

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

若 MinGW 环境提供的是 `make.exe` 而非 `mingw32-make.exe`，首次配置可使用：

```sh
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM=make.exe -DCMAKE_CXX_COMPILER=g++.exe
```

独立构建默认生成库、`color-print` 和测试。多配置生成器的程序位于 `build/Release`；其他生成器通常位于 `build`。

## 标记语法

```text
[red]红色文字[/]
[fg=red bg=#002244 bold underline]组合样式[/]
[fg=red][bg=green][fg=blue]hello[/][/][/]
[red]红色[blue]蓝色[/]恢复红色[/]
```

- `fg=颜色`、`bg=颜色` 分别设置前景和背景；单独颜色名等价于 `fg=颜色`。
- 支持 fmt `color` 枚举的全部名称（例如 `red`、`green`、`alice_blue`），以及 `#RRGGBB`。名称区分大小写；`green` 对应 `#008000`。
- 样式支持 `bold`、`faint`、`italic`、`underline`、`blink`、`reverse`、`conceal`、`strikethrough`。
- 同一标签内用空格或逗号分隔属性，等号两侧不加空格；重复属性以后出现的值为准。
- 内层继承外层样式并覆盖同类颜色；样式叠加，`[/]` 恢复上一层状态。标签可以跨行。
- `reset` 或 `normal` 清空当前继承状态；`fg=default` / `bg=default` 仅清空对应颜色，闭合后恢复外层。
- `[[` 输出字面量 `[`；`]` 和 `{}` 是普通文本。要输出 `[red]`，输入 `[[red]`。
- 未知标签、无效颜色、多余闭合标签、未闭合标签均报错，错误位置为从零开始的 UTF-8 字节偏移。

## 命令行

```sh
printf '[fg=red bold]error[/]\n' | ./build/color-print
printf '[red]plain text[/]\n' | ./build/color-print --no-color
```

PowerShell 示例：

```powershell
'[fg=red][bg=green][fg=blue]hello[/][/][/]' | .\build\color-print.exe
```

程序读取标准输入至 EOF，验证完整输入后输出，不额外添加换行。默认输出 ANSI 真彩色转义序列（重定向时也保留）；`--no-color` 移除标记，仅输出文本。Windows 控制台自动尝试启用 ANSI 支持。具体样式效果取决于终端。

退出码：`0` 成功，`1` 输入解析或读写失败，`2` 参数错误。诊断写入标准错误；标记解析失败时标准输出为空。输入和渲染结果保存在内存中，适合有限长度的管道输入。

## 嵌入其他 CMake 项目

```cmake
add_subdirectory(path/to/color-print)
target_link_libraries(your_target PRIVATE color_print::color_print)
```

作为子项目时，默认仅构建库，不含 `main`。可显式设置 `COLOR_PRINT_BUILD_CLI` 和 `COLOR_PRINT_BUILD_TESTS`。

```cpp
#include "color_print.h"

color_print::print("[red bold]error[/]\n");
color_print::print(stderr, "[fg=#ffaa00]warning[/]\n");
std::string ansi = color_print::render("[blue]hello[/]");
std::string plain = color_print::render("[blue]hello[/]", false);
```

接口接收标记文本，花括号不会被当作 fmt 占位符；需要参数插值时可以先使用 `fmt::format`。插入的数据若含 `[`，需替换成 `[[` 才能按字面量显示。

`render` 和 `print` 在标记无效时抛出 `color_print::parse_error`，可用 `offset()` 取得错误位置。`print` 不主动刷新流，调用方负责 `fflush` / 关闭文件并处理最终写入错误；空文件指针抛出 `std::invalid_argument`，写入失败抛出 `std::system_error`。
