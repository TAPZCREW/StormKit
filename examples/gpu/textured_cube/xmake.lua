target("textured_cube_shaders", function()
    set_kind("static")
    add_files("shaders/*.slang", { rules = "stormkit.slang" })
    add_packages("slang")
end)

target("textured_cube", function()
    add_rules("stormkit::example")
    add_deps("textured_cube_shaders")
    add_deps("stormkit::log")

    local shader_spv = path.join(os.projectdir(), get_config("buildir") or "build", "shaders", "textured_cube.spv")
    add_defines(format('TEXTURECUBE_SPIRV="%s"', path.unix(shader_spv)))

    local texture_png = path.join(os.projectdir(), "examples/gpu/textured_cube/textures/cube.png")
    add_defines(format('TEXTURECUBE_TEXTURE="%s"', path.unix(texture_png)))

    add_files("src/*.cpp", "src/*.cppm", "../common/app.cppm", "../common/app_impl.cpp")

    if is_plat("windows") then add_files("$(projectdir)/examples/common/Windows/icon.rc") end

    set_group("examples/stormkit-gpu")
end)
