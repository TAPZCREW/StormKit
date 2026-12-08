target("framebuffer", function()
    add_rules("stormkit::example")

    add_files("src/*.cpp")

    if is_plat("windows") then
        add_files("$(projectdir)/examples/common/Windows/icon.rc")
        add_headerfiles("$(projectdir)/icons/win32/icon.ico")
    end

    set_group("examples/stormkit-wsi")
end)
