target("triangle_shaders", function()
    set_kind("static")
    add_files("shaders/*.slang", { rules = "stormkit.slang" })
    add_packages("slang")
end)

target("triangle", function()
    add_rules("stormkit::example")
    add_deps("triangle_shaders")
    add_deps("stormkit::log")

    local shader_spv = path.join(os.projectdir(), get_config("buildir") or "build", "shaders", "triangle.spv")
    add_defines(format('TRIANGLE_SPIRV="%s"', path.unix(shader_spv)))

    add_files("src/*.cpp", "src/*.cppm", "../common/app.cppm", "../common/app_impl.cpp")

    if is_plat("windows") then add_files("$(projectdir)/examples/common/Windows/icon.rc") end

    set_group("examples/stormkit-gpu")
end)
