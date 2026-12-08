add_requires("imgui", {
    configs = {
        vulkan = true,
        debug = true,
        cxxflags = {
            "-DIMGUI_IMPL_VULKAN_NO_PROTOTYPES",
            -- must match the stormkit::flags define, otherwise lld-link fails on _CRT_STDIO_ISO_WIDE_SPECIFIERS
            "-D_CRT_STDIO_ISO_WIDE_SPECIFIERS=1",
        },
    },
    system = false,
    debug = true,
})

target("imgui", function()
    add_rules("stormkit::example")

    add_files("src/*.cpp", "src/*.cppm", "../common/app.cppm", "../common/app_impl.cpp")

    if is_plat("windows") then
        add_files("$(projectdir)/examples/common/Windows/icon.rc")
        add_headerfiles("$(projectdir)/icons/win32/icon.ico")
    end

    if get_config("devmode") then set_rundir("$(projectdir)") end

    add_packages("imgui", "volk", "vulkan-headers")

    set_group("examples/stormkit-gpu")
end)
