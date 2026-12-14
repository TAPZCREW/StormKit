if get_config("entities") and get_config("gpu") and get_config("wsi") then
    target("gameoflife", function()
        add_rules("stormkit.slang")
        add_rules("stormkit::example")
        add_packages("slang")
        add_deps("stormkit::log")

        local shader_spv = path.join(os.projectdir(), get_config("buildir") or "build", "shaders", "gameoflife.spv")
        add_defines(format('GAMEOFLIFE_SPIRV="%s"', path.unix(shader_spv)))

        add_files("shaders/*.slang")
        add_files("src/*.cpp", "src/*.cppm", "../../gpu/common/app.cppm", "../../gpu/common/app_impl.cpp")

        if is_plat("windows") then add_files("$(projectdir)/examples/common/Windows/icon.rc") end

        set_group("examples/stormkit-entities")
    end)
end
