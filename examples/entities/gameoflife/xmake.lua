if get_config("entities") and get_config("gpu") and get_config("wsi") and get_config("image") then
    target("gameoflife", function()
        add_rules("stormkit::example")
        add_deps("stormkit::log")

        add_files("src/*.cpp", "src/*.cppm", "../../gpu/common/app.cppm", "../../gpu/common/app_impl.cpp")
        add_files("shaders/*.slang", { rules = "stormkit.slang" })
        add_packages("slang")

        if is_plat("windows") then add_files("$(projectdir)/examples/common/Windows/icon.rc") end

        if get_config("devmode") then add_defines(format('SHADER_DIR="%s"', path.unix("$(builddir)/shaders"))) end
        add_embeddirs("$(builddir)/shaders")

        if get_config("devmode") then set_rundir("$(projectdir)") end

        set_group("examples/stormkit-entities")
    end)
end
