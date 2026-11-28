add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "build"})
set_languages("c++20")

add_requires("fmt 12.2.1")

target("alice")
    set_kind("binary")
    add_files("src/*.cpp")
    add_packages("fmt")
