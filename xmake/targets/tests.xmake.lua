local libraries = { "core", "math", "log", "entities", "gpu", "image", "wsi" }

local test_sources = {}
for _, module in ipairs(libraries) do
    if module == "core" or get_config(module) then
        for _, file in ipairs(os.files(path.join(os.projectdir(), "tests", module, "**.cpp"))) do
            table.insert(test_sources, { module = module, file = file })
        end
    end
end

local test_files = {}
for _, source in ipairs(test_sources) do
    table.insert(test_files, source.file)
end

target("tests", function()
    add_rules("stormkit::example")

    add_files(test_files)

    add_deps("stormkit::test")
    for _, module in ipairs(libraries) do
        if module == "core" or get_config(module) then add_deps("stormkit::" .. module) end
    end

    add_options("sanitizers")

    set_basename("stormkit-tests")
    set_prefixdir("/", { bindir = "tests" })

    set_group("tests")

    on_config(function(target)
        local registered = {}

        for _, source in ipairs(test_sources) do
            local code = io.readfile(source.file)

            local suite_name = code:match([[test_suite%s-{.-"(.-)",]])

            if suite_name then
                for test_name in code:gmatch([[{%s-"(.-)"%s-,]]) do
                    if test_name ~= suite_name then
                        test_name = test_name:replace("<", "_")
                        test_name = test_name:replace(">", "_")

                        local testname = suite_name .. "/" .. test_name
                        if not registered[testname] then
                            registered[testname] = true
                            target:add("tests", testname, { group = suite_name, runargs = "--test_name=" .. test_name })
                        end
                    end
                end
            end
        end
    end)
end)

namespace("test", function()
    for _, module in ipairs(libraries) do
        if module == "core" or get_config(module) then
            local module_files = {}
            for _, source in ipairs(test_sources) do
                if source.module == module then table.insert(module_files, source.file) end
            end

            if #module_files > 0 then
                target(module, function()
                    set_kind("phony")
                    set_group("tests")

                    add_deps("stormkit::tests")

                    on_run(function()
                        import("core.base.option")
                        import("core.project.project")
                        import("private.action.run.runenvs")

                        local runargs = {}
                        for _, file in ipairs(module_files) do
                            local suite_name = io.readfile(file):match([[test_suite%s-{.-"(.-)",]])
                            if suite_name then table.insert(runargs, "--suite=" .. suite_name) end
                        end

                        if #runargs == 0 then raise("no test suite is registered under tests/%s", module) end

                        local test_target = project.target("stormkit::tests")
                        local addenvs, setenvs = runenvs.make(test_target)

                        runargs = table.join(runargs, table.wrap(option.get("arguments") or {}))

                        os.execv(
                            path.absolute(test_target:targetfile()),
                            runargs,
                            { curdir = test_target:rundir(), addenvs = addenvs, setenvs = setenvs }
                        )
                    end)
                end)
            end
        end
    end
end)
