target("framebuffer", function()
    add_rules("stormkit::example", { subsystem = "windows" })

    add_files("src/*.cpp")

    if is_plat("windows") then add_files("$(projectdir)/examples/common/Windows/icon.rc") end

    set_group("examples/stormkit-wsi")
end)
