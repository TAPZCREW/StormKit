namespace("examples", function()
    for _, name in ipairs({ "log", "math", "entities", "gpu", "image", "wsi" }) do
        if get_config("examples_" .. name) and get_config(name) and (name ~= "gpu" or get_config("log")) then
            includes(path.join(os.projectdir(), "examples", name, "**/xmake.lua"))
        end
    end
end)
