rule("stormkit.slang", function()
    set_extensions(".slang")
    add_orders("stormkit.slang", "c++.build.modules.scanner")

    on_prepare_files(function(target, sourcebatch)
        local slang = assert(target:pkg("slang"), "the slang package is required to compile shaders")
        local slangc = path.join(slang:installdir(), "bin", is_host("windows") and "slangc.exe" or "slangc")
        local outdir = path.join(os.projectdir(), get_config("buildir") or "build", "shaders")
        os.mkdir(outdir)

        for _, sourcefile in ipairs(sourcebatch.sourcefiles) do
            local sourcepath = path.absolute(sourcefile, os.projectdir())
            local targetfile = path.join(outdir, path.basename(sourcefile) .. ".spv")
            if not (os.isfile(targetfile) and os.mtime(targetfile) >= os.mtime(sourcepath)) then
                local flags = target:extraconf("files", sourcefile, "slang_flags")
                local args =
                    { sourcepath, "-target", "spirv", "-profile", "glsl_450+spirv_1_5", "-fvk-use-entrypoint-name" }
                table.join2(args, table.wrap(flags))
                table.join2(args, { "-o", targetfile })
                os.vrunv(slangc, args)
            end
        end
    end)
end)
