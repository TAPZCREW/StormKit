# AGENTS.md

Guidance for AI coding agents working in this repository.

## Project Overview

StormKit is a modular C++ toolkit (LGPL-3.0) built with **xmake** and **C++ named modules**.
The language level is `cxxlatest` / `clatest` (C++26 in practice); the standard library is imported via `import std;`.

The modules (libraries) are: `core`, `math`, `log`, `entities`, `image`, `wsi`, `gpu`, plus `main` (platform entry points) and `test` (test framework).
`core` is always built; every other module is toggled by an xmake option (on by default: `math`, `log`, `image`, `wsi`; off by default: `entities`, `gpu`). Option-level deps: `image` → math+log, `wsi` → log, `gpu` → log+image+wsi.

The `gpu` module is the Vulkan backend, split into three submodules:

- `stormkit.gpu.core` — instance, device, surface, sync (fence/semaphore), debug callback, dynamic loader, and the raw Vulkan bindings under `core/vulkan/`
- `stormkit.gpu.execution` — command buffers/pools, pipelines (+cache/layout), render passes, framebuffers, swapchain, queues, descriptor sets/pools/layouts
- `stormkit.gpu.resource` — buffers, images (+views, samplers), shaders

Vulkan objects follow a trait/interface + view pattern: each object type gets a `*_trait` / `*_interface` pair (static interfaces using `this auto& self` methods — no `virtual`), and a non-owning handle wrapper aliased in a nested `view` namespace via `core::view<trait>` (e.g. `gpu::view::physical_device`, `gpu::view::device`). Ownership types are created with `::create` static factories and assigned through `core::defer_init<T>` members.

## Build & Test

Requires xmake >= 3.0.0 and a recent Compiler with a modular standard library and C++26 support. Two package repositories are registered: `tapzcrew-repo` (remote, `main` branch; provides most third-party deps, including `nontype_functional@main`) and `stormkit-repo` (local `xmake/repo`; currently holds the binary `slang` recipe, v2026.16).

```sh
# configure (see xmake/options.xmake.lua for all options)
xmake f -m debug -k shared --tests=y --examples=y --gpu=y

xmake b          # build (add -v for verbose, as CI does)
xmake test       # run tests (CI runs `xmake test -v`)
```

Key options: `--devmode=y` (enables tests, examples, mold and sanitizers), `--tests` (default off), `--examples` (default on), `--examples_gpu` / `--examples_wsi` / `--examples_log` / `--examples_entities` (per-example-group toggles, default off; each includes the matching `examples/<group>/**/xmake.lua`), `--tools`, `--sanitizers`, `--mold`, `--lto`, `--shared_deps`, `--on_ci`, `--rad`, `--compile_commands=y` (regenerates `build/compile_commands.json` for clangd), `--vsxmake`.
The flags passed to the last configure are persisted in `.xmake_configure_flags`.

### xmake targets and namespaces

Every target in the root `xmake.lua` is declared inside `namespace("stormkit", ...)`, so all targets carry the `stormkit::` prefix even though `xmake/targets/*.xmake.lua` declares them with short names (`target("core", ...)`). Reference them by their full name (`xmake build stormkit::gpu`, `xmake run stormkit::examples::triangle`).

| Full target name | Kind | Basename | Menu group | Defined |
| --- | --- | --- | --- | --- |
| `stormkit::core` | `$(kind)` | `stormkit-core` | `libraries` | `xmake/targets/core.xmake.lua`, always built |
| `stormkit::math`, `stormkit::log`, `stormkit::image`, `stormkit::wsi`, `stormkit::gpu`, `stormkit::entities` | `$(kind)` | `stormkit-<name>` | `libraries` | one file per lib in `xmake/targets/`, gated by the matching option |
| `stormkit::main` | `$(kind)` | `stormkit-main` | `libraries` | `xmake/targets/main.xmake.lua`, platform entry points |
| `stormkit::test` | library | `stormkit-test` | `libraries` | `xmake/targets/test.xmake.lua`, the `stormkit.test` framework module (tests option) |
| `stormkit::stormkit` | static | `stormkit` (suffix cleared) | `libraries` | root `xmake.lua`; umbrella lib re-exporting `modules/stormkit.cppm` and depending on every enabled lib |
| `stormkit::tests` | binary | `stormkit-tests` | `tests` | `xmake/targets/tests.xmake.lua`; the single test executable all `tests/**` files link into |
| `stormkit::test::<lib>` (e.g. `stormkit::test::core`) | phony | — | `tests` | one per library with test sources; `add_deps("stormkit::tests")` and an `on_run` that execs the tests binary with one `--suite=` per suite of that library |
| `stormkit::examples::<name>` (e.g. `stormkit::examples::triangle`, `stormkit::examples::imgui`, `stormkit::examples::console-logger`) | example | `<name>` | `examples/stormkit-<lib>` | `examples/<group>/<name>/xmake.lua`, included via `xmake/targets/examples.xmake.lua` (`namespace("examples")`) when the matching `examples_<group>` option is on |
| `stormkit::tools::terra` | tool | `terra` | `tools` | `tools/terra/xmake.lua`, included via `xmake/targets/tools.xmake.lua` (tools option) |

Note the nested namespaces: examples live under `stormkit::examples::`, the per-library test runners under `stormkit::test::`, terra under `stormkit::tools::` — all still inside the outer `stormkit` namespace.

### Dependencies by module

- core: frozen, unordered_dense, nontype_functional, status-code, mdspan
- image: libpng, libjpeg-turbo (a `libktx` entry remains in `add_packages` but its `add_requires` is commented out — it is inert and not linked)
- wsi: Linux needs libxcb + xcb-util-{keysyms,image,wm,errors}, wayland, wayland-protocols, libxkbcommon; Windows with non-libc++ runtimes needs beman_optional
- gpu: volk and vulkan-headers (both pinned to 1.4.335), vulkan-memory-allocator 3.3.0; the target defines public `STORMKIT_GPU_VULKAN`
- GPU examples: the `slang` package (compiler binary only) and, for the imgui example, `imgui` with the vulkan backend

## Shaders

GPU example shaders are Slang sources under `examples/gpu/*/shaders/*.slang`, compiled by the `stormkit.slang` rule (`xmake/rules/slang.xmake.lua`), which runs `slangc -target spirv -profile glsl_450+spirv_1_5 -fvk-use-entrypoint-name` into `build/shaders/<basename>.spv` (extra per-file flags via the `slang_flags` file extraconf). The rule generates them in a prepare-phase hook (`on_prepare_files`, skipped when the `.spv` is newer than the source) so the binaries exist before the C++ modules dependency scan, which happens in the same prepare phase. Example targets opt in with `add_rules("stormkit.slang")`, `add_packages("slang")` and `add_files("shaders/*.slang")`; the rule orders its prepare job before `c++.build.modules.scanner` via `add_orders`, and `#embed`s the `.spv` through a path define (`GAMEOFLIFE_SPIRV` / `TRIANGLE_SPIRV` / `TEXTURECUBE_SPIRV`). The root `xmake.lua` only does `add_requires("slang")` when both `examples` and `gpu` are enabled.

## GPU Examples

`examples/gpu/common/` holds a shared base application: `app.cppm` (module `gpu_app`, partition `:logger`) + `app_impl.cpp` (its implementation unit). Every GPU example's `xmake.lua` adds those two files next to its own `src/`. `base::Application::run` wires the whole pipeline: window → `gpu::initialize_backend()` (currently just checked `volkInitialize`) → instance → optional debug callback → surface → physical device → device → swapchain → raster queue → command pool, each stored in a `core::defer_init<T>` member. Validation layers are off by default (`ENABLE_VALIDATION_LAYERS` in `app_impl.cpp`). The `gameoflife` example under `examples/entities/` is fully commented out and does not build.

## Repository Layout

| Path | Contents |
| --- | --- |
| `xmake.lua` | Root build file; the module/target lists live here |
| `xmake/options.xmake.lua` | All build options |
| `xmake/rules/*.xmake.lua` | Shared rules: `stormkit::flags`, `stormkit::library`, `stormkit::example`, `stormkit::application`, `stormkit.slang`, resources, wayland, windows |
| `xmake/targets/*.xmake.lua` | One target file per module; add new modules here and to the lists in root `xmake.lua` |
| `modules/stormkit.cppm` | Umbrella module; re-exports enabled libraries via `STORMKIT_IMPORT_<NAME>` defines |
| `modules/stormkit/<lib>/` | Module interface units (`.cppm`), named `stormkit.<lib>.<part>`; umbrella `<lib>.cppm` re-exports the partitions |
| `src/<lib>/` | Implementation units (`.cpp`, impl partitions); platform subdirs: `win32`, `posix`, `linux`, `darwin`, `macos`, `ios` |
| `include/stormkit/<lib>/` | Classic headers: export macros (`api.hpp`), `platform_macro.hpp`, contract/try macros, polyfills |
| `tests/<lib>/**/*.cpp` | Unit tests, one file per test suite |
| `examples/<group>/<name>/` | Example apps using the `stormkit::example` rule; shared resources in `examples/common/` (Windows manifest, macOS info.plist) |
| `tools/terra/` | Tool that generates `tools/terra/examples.h` from `examples.h.tpl` |
| `xmake/repo/packages/` | Local xmake repo (`stormkit-repo`); currently only the `slang` binary recipe |
| `luals/` | Lua language-server addon submodule; Lua config in `.luarc.json`, `.emmyrc.json`, `.stylua.toml` |
| `build/`, `.xmake/`, `tests_generated/` | Generated; never edit |

`stormkit::application` and `stormkit::library` (in `xmake/rules/`) are not used inside this repo: they are shipped for downstream consumers who `add_packages("stormkit", {components = ...})` from `tapzcrew-repo` and declare `set_values("stormkit.components", ...)`.

## C++ / Modules Conventions

- Never `#include` standard library headers in module code — use `import std;` plus `import stormkit.<lib>;`. Real `#include`s belong in the global module fragment (`module;` block) and are only for platform/export macros. Vulkan code includes `<stormkit/gpu/vulkan.hpp>` in the GFM (it sets `VK_NO_PROTOTYPES` and the platform `VK_USE_PLATFORM_*` defines).
- Typical `.cppm` layout in the `core` library:

  ```cpp
  // Copyright header (see below)

  module;

  #include <stormkit/core/api.hpp>
  #include <stormkit/core/platform_macro.hpp>

  export module stormkit.core.foo;

  import std;
  import stormkit.core.types;

  export namespace stormkit { inline namespace core {
      // declarations
  }} // namespace stormkit::core

  ////////////////////////////////////////////////////////////////////
  ///                      IMPLEMENTATION                          ///
  ////////////////////////////////////////////////////////////////////

  namespace stormkit { inline namespace core {
      // definitions
  }} // namespace stormkit::core
  ```

- Typical `.cppm` layout in the other libraries:

  ```cpp
  // Copyright header (see below)

  module;

  #include <stormkit/bar/api.hpp>
  #include <stormkit/core/platform_macro.hpp>

  export module stormkit.bar.foo;

  import std;

  export namespace stormkit::bar {
      // declarations
  } // namespace stormkit::bar

  ////////////////////////////////////////////////////////////////////
  ///                      IMPLEMENTATION                          ///
  ////////////////////////////////////////////////////////////////////

  namespace stormkit::bar {
      // definitions
  } // namespace stormkit::bar
  ```

- Export public types with the library's own macro (`STORMKIT_CORE_API`, `STORMKIT_GPU_API`, ...) declared in `include/stormkit/<lib>/api.hpp`; mark hot functions with `STORMKIT_FORCE_INLINE`, `STORMKIT_CONST`, `STORMKIT_PURE` — one macro per line, before the declaration.
- Library code lives in `namespace stormkit::<lib> { ... }`; nest inner namespaces as needed (e.g. `stormkit::gpu::core`, `stormkit::image::details`).
- Place all metaprogramming code (concepts, type traits, type transformations, and their helpers) in a `meta` subnamespace of the owning namespace. For example, `core::meta::std_expected` is shared across libraries, while `log::meta::sinkable` describes log sinks. Put private metaprogramming helpers in `meta::details`.
- Use C++26 features whenever LLVM supports them.
- Reuse the type aliases declared in `modules/stormkit/core/types.cppm` instead of redefining them. Do not use `std::initializer_list` in constructors, and do not use `std::regex`.
- Apply `STORMKIT_CONST` / `STORMKIT_PURE` / `STORMKIT_TRIVIALLY_RELOCATABLE` / `STORMKIT_INTRINSIC` whenever they cannot introduce undefined behavior; apply `STORMKIT_FORCE_INLINE` only where inlining is a guaranteed win.
- Apply `STORMKIT_OWNER` / `STORMKIT_VIEW` / `STORMKIT_LIFETIMEBOUND` where applicable.
- When a cast is needed, prefer `as` and `narrow`.
- Non-aggregate types use named constructors; the generic names are `create` and `allocate`.
- Never use dynamic polymorphism (`virtual`) unless explicitly asked; interfaces are static (`this auto& self`) with `tag_invoke`-based customization via `core::meta`.
- Library-side contracts use `EXPECTS` / `ENSURES` / `ASSERT` from `include/stormkit/core/contract_macro.hpp`; tests use `EXPECTS` from `include/stormkit/test/test_macro.hpp` (a different macro — pick the right header).

### Returning and propagating errors with `std::expected`

- Fallible operations return `std::expected<T, E>` (also spelled `core::expected<T, E>`). Use the existing alias for the error domain: for example, `core::system_result<T>` carries a `core::system_code`, and `gpu::expected<T>` carries a `gpu::result`.
- Return the value on success and `std::unexpected { error }` on failure. When success has no payload, use `void` for `T` and `return {};` on success.
- At call sites, use the macros from `include/stormkit/core/try_expected.hpp`. All three forms return early on error: `Try(expr)` discards the success value, `TryTo(name, expr)` moves it into a new local, and `TryIn(target, expr)` moves it into an existing variable or member.
- When the caller handles failure differently, `TryTransform(expr, map_error)` propagates the mapped error, `TryOr(expr, handler)` returns the handler's result from the enclosing function, and `TryAssert(expr, msg)` checks that success is a contract requirement. The same suffixes apply to `TryTo` and `TryIn`.

## Naming & Style (enforced by `.clang-format` — run clang-format on every touched file)

- 4-space indent, no tabs, 130-column limit, `namespace a::b {` compact style, namespaces fully indented, trailing commas on wrapped lists/enums, attached `}` (K&R).
- Functions always use a trailing return type: `auto foo(...) noexcept -> T;`.
- Use the "Always Auto" style.
- Pointer symbols bind to the type: `int* ptr`. Write qualifiers in this order: `static inline volatile restrict constexpr const type`.
- **Naming (the "new convention", applied module by module):** types, variables, functions, enum class values and constants are all `lower_snake_case` (e.g. `image_format::srgb8`, `pixel_cache_size`). Only macros are `SCREAMING_SNAKE_CASE`, and always `STORMKIT_`-prefixed. Never introduce new `SCREAMING_CASE` constants or PascalCase enum values.
- In a named module, add implementation code at the end of the file — never inside a function, class or struct declaration.
- Use `and` / `or` instead of `&&` / `||` in boolean expressions.
- Definitions in a `.cppm` are always preceded by this banner:

  ```cpp
  ////////////////////////////////////////////////////////////////////
  ///                      IMPLEMENTATION                          ///
  ////////////////////////////////////////////////////////////////////
  ```

- Every file starts with the exact license header:

  ```cpp
  // Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
  // This file is subject to the license terms in the LICENSE file
  // found in the top-level of this distribution
  ```

- Other formatters: YAML → `.yamlfix.toml`; Lua → `.stylua.toml`; Swift → `.swift-format`.

## Tests

Custom framework (`stormkit.test` module + `include/stormkit/test/test_macro.hpp`) — not gtest. One `.cpp` per suite, in this exact shape:

```cpp
namespace {
    auto _ = test::test_suite {
        "core.parallelism",
        {
          { "locked.write",
            [] static noexcept {
                EXPECTS(some_condition);
            } },
        }
    };
} // namespace
```

- `xmake/targets/tests.xmake.lua` parses suite and test names out of the source to register runconfigs, so keep the `test_suite { "name", { { "test-name", ...` shape intact.
- Do not use `<` or `>` in test/suite names (it breaks test registration on Windows); use `_` instead.
- All test sources link into a **single** executable, target `stormkit::tests` (`stormkit-tests[-<mode>].exe` under `build/<plat>/<arch>/<mode>/stormkit/`). Suites self-register from static initialization, so every `tests/<lib>/**.cpp` file contributes to it. Run everything with `xmake test`; each individual test is also registered as a runconfig of that one target, passing `--test_name=` runargs. The binary itself accepts `--suite=<name>` (repeatable, runs just those suites), `--resume-after=<test>` (skips everything up to and including that test), `--verbose` and `--plain`.
- `xmake/targets/tests.xmake.lua` also declares one phony runner target **per library** in the `stormkit::test` namespace (`stormkit::test::core`, `stormkit::test::math`, ...; only for libraries that have files under `tests/<lib>/`). They compile nothing: their `on_run` parses the suites of that library's source files and calls the `stormkit::tests` executable with one `--suite=` per suite, so `xmake run stormkit::test::math` runs that library's tests. Extra arguments pass through (`xmake run stormkit::test::core --verbose`).
- Keep suite names **unique per test file** (`--suite` selects by name). Translation units that register no suite (empty/placeholder files) get no runconfig and contribute no `--suite` to their library target.
- A failing test never aborts the run: `EXPECTS` failures only flag the test, and an escaping exception is caught per test and reported as `FAILURE on uncaught exception "..."`. A hard crash (contract check, `SIGSEGV`) does end the process — the framework's terminate/signal handler prints the crashing test, how many tests did not run, and the exact `--resume-after=<test>` flag needed to continue. Progress is flushed after each test, so output survives a crash even when stdout is a pipe.
- `xmake test` runs one process per registered test, so a crash fails only that test and the rest of the run continues. To finish a run that crashed, use `xmake run stormkit::tests --resume-after=<test>`.
- CI (the `build` action of [TapzCrew/ci](https://github.com/TapzCrew/ci)) runs `xmake test -v` on every platform, which drives the runconfigs of `stormkit::tests`; the macOS step exports `DYLD_LIBRARY_PATH` pointing at `build/macosx/<arch>/<mode>/stormkit/` (the action's `target_dir` input), where the shared libraries land.

## CI & Git Conventions

- CI: a single matrix-driven workflow (`.github/workflows/ci.yml`), triggered on push/PR to **`develop`**. The reusable actions, their scripts and the workflow template are published in the shared [TapzCrew/ci](https://github.com/TapzCrew/ci) repo (GPL-3.0): the workflow consumes them as `TapzCrew/ci/.github/actions/<name>@main`, and this repo keeps only the workflow, `.github/ci-matrix.json` (the combinations to test: llvm with libc++/libstdc++ on linux, libc++/msstl on windows and libc++ on macos, static/shared, debug/releasedbg) and the project-specific settings (the ignore filters, the xmake options passed through `additional_flags`, the `target_dir`). The workflow file mirrors the shared repo's `templates/ci.yml` — keep the two in sync. A single `changes` job lists the files changed by the event (PR diff or push compare), drops the matrix entries whose platform only has ignored-path changes (the `changes-filter` action), and hands the survivors to the `build` job as a dynamic matrix — skipped platforms spawn no job at all; `ci skip` in a pushed commit message empties the matrix. On pushes to `develop`, the `status` job then aggregates the build conclusions per platform/compiler/stdlib group and publishes them as JSON to the `ci-status` branch — the data source of the grouped CI badges in README.md. Each push overlays the groups that ran onto the previous snapshots, so a group without build jobs (path-filtered push, `ci skip`) keeps its previous state; pushes to that branch never trigger the CI, and the job is skipped when the run is cancelled. Keep platform code in the right folder. The workflow passes `--examples=y --tests=y --mold=y --on_ci=y --lto=n` and the per-platform flags through `additional_flags`; the build action only adds the generic flags (arch/mode/kind/toolchain), builds with `xmake b -v`, then runs `xmake test -v`. The `sanitizers` flag of each matrix entry enables ASan+UBSan on the binaries where `xmake/rules/stormkit_flags.xmake.lua` applies them: linux/macos in debug and releasedbg, windows libc++ in releasedbg only (windows debug and msstl are excluded by the build system itself). The macOS artifacts bundle the libc++ runtime dylibs and fix their rpaths (the `upload` action's `bundle_libcxx` runs the bundler script shipped inside the action). The linux entries get the gcc-snapshot libstdc++ wired by the `setup` action's `gcc_snapshot` (script shipped inside the action).
- Commit messages follow the [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) specification: `type(scope) description`, where the type is `feat`, `fix` or `nfc` (non-functional change / refactor / style); e.g. `fix(wsi) update wsi module against new convention (#89)`. Merged PRs append the PR number.
- Always sign commits: GPG signing is preconfigured (`commit.gpgsign=true`, `user.signingkey` set globally), so every `git commit` is signed by default. Never bypass it with `--no-gpg-sign`, `-c commit.gpgsign=false`, or any other means; if signing fails, stop and report it instead of committing unsigned.
- Work happens in feature branches (e.g. `update-gpu`) targeting `develop`.

## Gotchas

- `modules/stormkit/gpu/core/vulkan/enums.cppm` is **generated** from `enums.cppm.tpl` + `mapping.json` (both adjacent). Never hand-edit the generated file — change the template/mapping instead. (`vulkan/structs.cppm` is hand-written now, despite the older note claiming otherwise.) The root `foo.lua` is a one-off generator script full of hex-escaped strings with a hardcoded absolute Linux path — leave it alone.
- The imgui example must build imgui with `-D_CRT_STDIO_ISO_WIDE_SPECIFIERS=1` in its cxxflags to match the `stormkit::flags` define, otherwise lld-link fails (see the comment in `examples/gpu/imgui/xmake.lua`).
- Platform-specific code lives under `src/<lib>/{win32,posix,linux,darwin,macos,ios}`.
- The clangd configuration (`.clangd`) expects `-std=c++26 -Iinclude` and `build/compile_commands.json`; configure with `--compile_commands=y` to keep LSP working.
- `proposals/` and `reports/` are gitignored scratch areas; don't commit anything there.
- Adding a new library module requires: an option in `xmake/options.xmake.lua`, a target in `xmake/targets/`, entries in the module lists in root `xmake.lua` (configvar + umbrella module deps), and a `STORMKIT_<LIB>_API` header in `include/stormkit/<lib>/api.hpp`.
