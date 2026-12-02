target("triangle", function()
    add_rules("stormkit::example")

    add_files("src/*.cpp", "src/*.cppm", "../common/app.cppm")

    if get_config("devmode") then
        add_defines(format('RESOURCE_DIR="%s"', path.unix(path.join(os.projectdir(), "gpu/triangle"))))
        add_defines(format('SHADER_DIR="%s"', path.unix("$(builddir)/shaders")))
    end
    add_embeddirs("$(builddir)/shaders")

    if get_config("devmode") then set_rundir("$(projectdir)") end

    set_group("examples/stormkit-gpu")
end)
