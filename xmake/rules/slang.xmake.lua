rule("stormkit.slang", function()
    set_extensions(".slang")

    before_build_files(function(target, sourcebatch, opt)
        import("core.project.depend")
        import("utils.progress")

        local slang = assert(target:pkg("slang"), "the slang package is required to compile shaders")
        local slangc = path.join(slang:installdir(), "bin", is_host("windows") and "slangc.exe" or "slangc")
        local outdir = path.join(os.projectdir(), get_config("buildir") or "build", "shaders")
        os.mkdir(outdir)

        for _, sourcefile in ipairs(sourcebatch.sourcefiles) do
            local sourcepath = path.absolute(sourcefile, os.projectdir())
            local targetfile = path.join(outdir, path.basename(sourcefile) .. ".spv")
            local flags = target:extraconf("files", sourcefile, "slang_flags")

            depend.on_changed(function()
                progress.show(opt.progress, "${color.build.object}compiling.slang %s", sourcefile)
                local args =
                    { sourcepath, "-target", "spirv", "-profile", "glsl_450+spirv_1_5", "-fvk-use-entrypoint-name" }
                table.join2(args, table.wrap(flags))
                table.join2(args, { "-o", targetfile })
                os.vrunv(slangc, args)
            end, {
                files = sourcepath,
                dependfile = target:dependfile(sourcepath),
                changed = target:is_rebuilt(),
            })
        end
    end)
end)
