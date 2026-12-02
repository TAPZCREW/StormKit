# AGENTS.md

Guidance for AI coding agents working in this repository.

## Project Overview

StormKit is a modular C++ toolkit (LGPL-3.0) built with **xmake** and **C++20/23 named modules**.
Language level is `cxxlatest` / `clatest` (C++26 in practice); the standard library is imported via `import std;`.

Modules (libraries): `core`, `math`, `log`, `entities`, `image`, `wsi`, `gpu`, `main`, `test`.
`core` is always built; the others are toggled by xmake options (defaults: `math`/`log`/`image`/`wsi` = on, `entities`/`gpu` = off).

## Build & Test

Requires xmake >= 3.0.0 and a recent Clang with a modular std library. xmake pulls one package repository automatically (`tapzcrew-repo`).

```sh
# configure (see xmake/options.xmake.lua for all options)
xmake f -m debug -k shared --tests=y --examples=y --gpu=y

xmake b          # build (add -v for verbose, as CI does)
xmake test       # run tests (CI runs `xmake test -v`)
```

Key options: `--devmode=y` (enables tests, examples, mold, sanitizers), `--tests`, `--examples`, `--tools`, `--sanitizers`, `--mold`, `--lto`, `--shared_deps`, `--compile_commands=y` (regenerates `build/compile_commands.json` for clangd), `--vsxmake`.

Local configure flags are persisted in `.xmake_configure_flags`.

### Dependencies by module

- core: glm, frozen, unordered_dense
- image: gli, libpng >= 1.6, libjpeg-turbo
- gpu: Vulkan, VulkanMemoryAllocator
- GPU examples: volk, vulkan-headers, imgui (shaders are Slang sources under `examples/gpu/*/shaders/*.slang`, compiled offline with `slangc` into `build/shaders/*.spv`)

## Repository Layout

| Path | Contents |
| --- | --- |
| `xmake.lua` | Root build file; module/target lists live here |
| `xmake/options.xmake.lua` | All build options |
| `xmake/rules/*.xmake.lua` | Shared rules: `stormkit::flags`, `stormkit::library`, `stormkit::example`, resources, wayland, windows |
| `xmake/targets/*.xmake.lua` | One target file per module; add new modules here and to the lists in root `xmake.lua` |
| `modules/stormkit.cppm` | Umbrella module; re-exports enabled libraries via `STORMKIT_IMPORT_<NAME>` defines |
| `modules/stormkit/<lib>/` | Module interface units (`.cppm`), named `stormkit.<lib>.<part>` |
| `src/<lib>/` | Implementation units (`.cpp`, impl partitions); platform subdirs: `win32`, `posix`, `linux`, `darwin`, `macos`, `ios` |
| `include/stormkit/<lib>/` | Classic headers: export macros (`api.hpp`), `platform_macro.hpp`, contract/try macros, polyfills |
| `tests/<lib>/**/*.cpp` | Unit tests, one file per test suite |
| `examples/<lib>/<name>/` | Example apps using the `stormkit::example` rule |
| `tools/terra/` | Tool that generates `tools/terra/examples.h` from `examples.h.tpl` |
| `proposals/` | Design documents and patches (not compiled) |
| `luals/` | Lua language-server submodule; Lua config in `.luarc.json`, `.emmyrc.json`, `.stylua.toml` |
| `build/`, `.xmake/`, `tests_generated/` | Generated; never edit |

## C++ / Modules Conventions

- Never `#include` standard library headers in module code; use `import std;` plus `import stormkit.<lib>;`. Real `#include`s only appear in the global module fragment (`module;` block) for platform/export macros.
- Typical `.cppm` shape in core library:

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

- Typical `.cppm` shape in other libraries:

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

- Each library uses its own export macro (`STORMKIT_CORE_API`, `STORMKIT_GPU_API`, ...) from `include/stormkit/<lib>/api.hpp`; hot functions use `STORMKIT_FORCE_INLINE`, `STORMKIT_CONST`, `STORMKIT_PURE` (each one on its own line, before the declaration).
- Library code lives in `namespace stormkit::<lib> { ... }`; nested namespaces are used inside (e.g. `stormkit::gpu::core`, `stormkit::image::details`).
- Use C++26 features as supported by LLVM.
- If a type alias exists in `modules/stormkit/core/types.cppm`, import the module and use it; avoid all usage of `std::initializer_list` in constructors and do not use `std::regex`.
- Use `STORMKIT_CONST` / `STORMKIT_PURE` / `STORMKIT_TRIVIALLY_RELOCATABLE` / `STORMKIT_INTRINSIC` macros when they don't introduce undefined behavior; use `STORMKIT_FORCE_INLINE` when it is a guaranteed optimization.
- Use `STORMKIT_OWNER` / `STORMKIT_VIEW` / `STORMKIT_LIFETIMEBOUND` when applicable.
- Always prefer `as` and `narrow` casts when a cast is needed.
- For non-aggregate types, always use named constructors; the generic defaults are `create` and `allocate`.
- Never use dynamic polymorphism (`virtual`) unless explicitly asked.

## Naming & Style (enforced by `.clang-format` — run clang-format on every touched file)

- 4-space indent, no tabs, 130-column limit, `namespace a::b {` compact style, namespaces fully indented, trailing commas on wrapped lists/enums, `}` attached (K&R).
- Functions always use trailing return types: `auto foo(...) noexcept -> T;`.
- Use the "Always Auto" style.
- Pointer/qualifier alignment left: `int* ptr`. Qualifier order: `static inline volatile restrict constexpr const type`.
- **Naming (the "new convention", being applied module by module):** types, variables, functions, enum class values and constants are all `lower_snake_case` (e.g. `image_format::srgb8`, `pixel_cache_size`). Only macros are `SCREAMING_SNAKE_CASE`, always `STORMKIT_`-prefixed. Do not introduce new `SCREAMING_CASE` constants or PascalCase enum values.
- When adding implementation code in a named module, always add it at the end of the file; never place it inside the function / class / struct declaration.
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

- YAML: `.yamlfix.toml`; Lua: `.stylua.toml`; Swift: `.swift-format`.

## Tests

Custom framework (`stormkit.test` module + `include/stormkit/test/test_macro.hpp`) — not gtest. One `.cpp` per suite:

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

- `xmake/targets/tests.xmake.lua` parses the suite name and test names out of the source to register runconfigs, so keep that exact `test_suite { "name", { { "test-name", ...` shape.
- Do not use `<` or `>` in test/suite names (breaks test registration on Windows); use `_` instead.
- All test sources are linked into a **single** executable, target `stormkit::tests` (`stormkit-tests[-<mode>].exe` under `build/<plat>/<arch>/<mode>/stormkit/`): suites self-register from static initialization, so every `tests/<lib>/**.cpp` file contributes to it. Run all of them with `xmake test`; individual tests are registered as runconfigs of that one target with `--test_name=` runargs. The binary also accepts `--suite=<name>` (repeatable, run those suites), `--resume-after=<test>` (skip everything up to and including that test), `--verbose` and `--plain`.
- `xmake/targets/tests.xmake.lua` also declares one phony runner target **per library**, in the `stormkit::test` namespace (`stormkit::test::core`, `stormkit::test::math`, ...; only for libraries that actually have files under `tests/<lib>/`). They compile nothing: their `on_run` parses the suite of each source file of that library and calls the `stormkit::tests` executable with one `--suite=` per suite, so `xmake run stormkit::test::math` runs that library's tests. Extra args pass through (`xmake run stormkit::test::core --verbose`).
- Keep one **unique** suite name per test file (it is what `--suite` selects); translation units that register no suite (empty/placeholder files) get no runconfig and contribute no `--suite` to their library target.
- A test never aborts the run: `EXPECTS` failures only flag the test, and an escaping exception is caught per test and reported as `FAILURE on uncaught exception "..."`. A hard crash (contract check, `SIGSEGV`) still ends the process — the framework's own terminate/signal handler prints the crashing test, how many tests did not run, and the exact `--resume-after=<test>` flag to continue the run. Progress is flushed after each test so that output survives the crash even when stdout is a pipe.
- `xmake test` runs one process per registered test, so a crash fails only that test and CI keeps going (`98% tests passed, 1 test(s) failed out of 87`); use `xmake run stormkit::tests --resume-after=<test>` to finish a run that crashed.
- CI (`.github/actions/build/action.yml`) runs `xmake test -v`, which drives the runconfigs of `stormkit::tests`; the macos step exports `DYLD_LIBRARY_PATH` to `build/macosx/<arch>/<mode>/stormkit/` where the shared libraries land.

## CI & Git Conventions

- CI: GitHub Actions (`linux.yml`, `windows.yml`, `macos.yml`, `ios.yml`, `android.yml`) on push/PR to **`develop`**; matrix over llvm + libc++/libstdc++ (and msvc variants), static/shared, debug/releasedbg. Put `ci skip` in the commit message to skip CI runs.
- Commit messages: `type(scope) description`, where type is `feat`, `fix` or `nfc` (non-functional change / refactor / style); e.g. `fix(wsi) update wsi module against new convention (#89)`. Merged PRs append the PR number.
  Follows the [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) specification.
- Work happens in feature branches (e.g. `update-gpu`) targeting `develop`.

## Gotchas

- `modules/stormkit/gpu/core/vulkan/enums.cppm` and `structs.cppm` are **generated** from the adjacent `.tpl` + `mapping.json` files. Never hand-edit the generated files; change the template/mapping instead.
- Platform-specific code is separated under `src/<lib>/{win32,posix,linux,darwin,macos,ios}`; CI workflows skip changes that only touch another platform's directories, so keep platform code in the right folder.
- `foo.lua` and similar scripts contain hex-escaped generated strings — leave them alone unless explicitly asked.
- clangd configuration (`.clangd`) expects `-std=c++26 -Iinclude` and `build/compile_commands.json`; configure with `--compile_commands=y` to keep LSP working.
- Adding a new library module requires: option in `xmake/options.xmake.lua`, target in `xmake/targets/`, entry in the module lists in root `xmake.lua` (configvar + umbrella module deps), and a `STORMKIT_<LIB>_API` header in `include/stormkit/<lib>/api.hpp`.
