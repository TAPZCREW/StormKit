namespace("examples", function()
    for _, name in ipairs({ "log", "math", "entities", "gpu", "image", "wsi", "gpu" }) do
        if get_config("examples_" .. name) then
            includes(path.join(os.projectdir(), "examples", name, "**/xmake.lua"))
        end
    end
end)
