# color_print

使用 xmake（3.1.2 或以上）构建，需要支持 C++23 模块的编译器。fmt 依赖由 xmake 管理。

## 独立编译

在本项目目录下执行：

```powershell
xmake f -P . -m release -y
xmake -P . color_print
xmake run -P . color_print
```

生成可执行文件 `color_print`（Windows 下为 `color_print.exe`）。调试构建可将 `release` 改为 `debug`。

## 作为子项目编译

假设本项目位于父项目的 `src/color_print` 目录，在父项目的 `xmake.lua` 中配置：

```lua
set_project("app")
add_rules("mode.debug", "mode.release")

includes("src/color_print")

target("app")
    set_kind("binary")
    set_languages("c++23")
    set_encodings("utf-8")
    add_files("src/*.cpp")
    add_deps("color_print_module")
```

父项目源码可使用 `import color_print;` 引入模块。

在父项目目录下执行：

```powershell
xmake f -P . -m release -y
# 仅编译模块静态库
xmake -P . color_print_module
# 编译父项目可执行文件，同时构建模块依赖
xmake -P . app
xmake run -P . app
```

`app` 替换为父项目实际的目标名称。作为子项目引入时，仅定义 `color_print_module` 静态库目标，不生成独立的 `color_print` 可执行文件。
