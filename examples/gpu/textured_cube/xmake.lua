target("textured_cube", function()
    add_rules("stormkit::example")

    add_files("src/*.cpp", "src/*.cppm", "../common/app.cppm", "../common/app_impl.cpp")
    add_files("shaders/*.slang", {rules = "stormkit.slang"})
    add_packages("slang")

    if is_plat("windows") then
        add_files("$(projectdir)/examples/common/Windows/icon.rc")
        add_headerfiles("$(projectdir)/icons/win32/icon.ico")
    end

    if get_config("devmode") then
        add_defines(format('RESOURCE_DIR="%s"', path.unix(path.join(os.projectdir(), "examples/gpu/textured_cube"))))
        add_defines(format('SHADER_DIR="%s"', path.unix("$(builddir)/shaders")))
    end
    add_embeddirs("$(builddir)/shaders")

    if get_config("devmode") then set_rundir("$(projectdir)") end

    set_group("examples/stormkit-gpu")
end)
