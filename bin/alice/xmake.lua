set_project("alice")
set_version("0.0.1", "%Y%m%d%H%M")
set_xmakever("3.1.2")

add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "build"})
set_languages("c++23")
set_encodings("utf-8")

add_requires("fmt 12.2.1")

includes("src/color_print")

target("alice")
    set_kind("binary")
    add_files("src/*.cpp")
    add_packages("fmt")
