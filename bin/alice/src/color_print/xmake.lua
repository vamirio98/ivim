local is_root_project = os.projectdir() == os.scriptdir()

if is_root_project then
    set_project("color_print")
    set_xmakever("3.1.2")
    add_rules("mode.debug", "mode.release")
    add_rules("plugin.compile_commands.autoupdate", {outputdir = "build"})
end

add_requires("fmt 12.2.1")

target("color_print_module")
    set_kind("static")
    set_languages("c++23")
    set_encodings("utf-8")
    add_files("src/*.mpp", {public = true})
    add_packages("fmt", {public = true})
target_end()

if is_root_project then
    target("color_print")
        set_kind("binary")
        set_languages("c++23")
        set_encodings("utf-8")
        add_files("src/*.cpp")
        add_deps("color_print_module")
    target_end()
end
