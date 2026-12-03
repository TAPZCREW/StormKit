# AGENTS.md

Guidance for AI coding agents working in this repository.

## Project Overview

StormKit is a modular C++ toolkit (LGPL-3.0) built with **xmake** and **C++ named modules**.
The language level is `cxxlatest` / `clatest` (C++26 in practice); the standard library is imported via `import std;`.

The modules (libraries) are: `core`, `math`, `log`, `entities`, `image`, `wsi`, `gpu`, `main`, `test`.
`core` is always built; every other module is toggled by an xmake option (on by default: `math`, `log`, `image`, `wsi`; off by default: `entities`, `gpu`).

## Build & Test

Requires xmake >= 3.0.0 and a recent Clang with a modular standard library. xmake adds one package repository automatically (`tapzcrew-repo`).

```sh
# configure (see xmake/options.xmake.lua for all options)
xmake f -m debug -k shared --tests=y --examples=y --gpu=y

xmake b          # build (add -v for verbose, as CI does)
xmake test       # run tests (CI runs `xmake test -v`)
```

Key options: `--devmode=y` (enables tests, examples, mold and sanitizers), `--tests`, `--examples`, `--tools`, `--sanitizers`, `--mold`, `--lto`, `--shared_deps`, `--compile_commands=y` (regenerates `build/compile_commands.json` for clangd), `--vsxmake`.

The flags passed to the last configure are persisted in `.xmake_configure_flags`.

### Dependencies by module

- core: glm, frozen, unordered_dense
- image: gli, libpng >= 1.6, libjpeg-turbo
- gpu: Vulkan, VulkanMemoryAllocator
- GPU examples: volk, vulkan-headers, imgui. Their shaders are Slang sources under `examples/gpu/*/shaders/*.slang`, compiled offline with `slangc` into `build/shaders/*.spv`

## Repository Layout

| Path | Contents |
| --- | --- |
| `xmake.lua` | Root build file; the module/target lists live here |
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

- Never `#include` standard library headers in module code — use `import std;` plus `import stormkit.<lib>;`. Real `#include`s belong in the global module fragment (`module;` block) and are only for platform/export macros.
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
- Use C++26 features whenever LLVM supports them.
- Reuse the type aliases declared in `modules/stormkit/core/types.cppm` instead of redefining them. Do not use `std::initializer_list` in constructors, and do not use `std::regex`.
- Apply `STORMKIT_CONST` / `STORMKIT_PURE` / `STORMKIT_TRIVIALLY_RELOCATABLE` / `STORMKIT_INTRINSIC` whenever they cannot introduce undefined behavior; apply `STORMKIT_FORCE_INLINE` only where inlining is a guaranteed win.
- Apply `STORMKIT_OWNER` / `STORMKIT_VIEW` / `STORMKIT_LIFETIMEBOUND` where applicable.
- When a cast is needed, prefer `as` and `narrow`.
- Non-aggregate types use named constructors; the generic names are `create` and `allocate`.
- Never use dynamic polymorphism (`virtual`) unless explicitly asked.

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
- `xmake test` runs one process per registered test, so a crash fails only that test and the rest of the run continues (`98% tests passed, 1 test(s) failed out of 87`). To finish a run that crashed, use `xmake run stormkit::tests --resume-after=<test>`.
- CI (`.github/actions/build/action.yml`) runs `xmake test -v`, which drives the runconfigs of `stormkit::tests`; the macOS step exports `DYLD_LIBRARY_PATH` pointing at `build/macosx/<arch>/<mode>/stormkit/`, where the shared libraries land.

## CI & Git Conventions

- CI: GitHub Actions (`linux.yml`, `windows.yml`, `macos.yml`, `ios.yml`, `android.yml`), triggered on push/PR to **`develop`**; the matrix covers llvm with libc++/libstdc++ (plus msvc variants), static/shared, debug/releasedbg. Put `ci skip` in the commit message to skip CI.
- Commit messages follow the [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/) specification: `type(scope) description`, where the type is `feat`, `fix` or `nfc` (non-functional change / refactor / style); e.g. `fix(wsi) update wsi module against new convention (#89)`. Merged PRs append the PR number.
- Work happens in feature branches (e.g. `update-gpu`) targeting `develop`.

## Gotchas

- `modules/stormkit/gpu/core/vulkan/enums.cppm` and `structs.cppm` are **generated** from the adjacent `.tpl` + `mapping.json` files. Never hand-edit the generated files — change the template/mapping instead.
- Platform-specific code lives under `src/<lib>/{win32,posix,linux,darwin,macos,ios}`. CI workflows skip changes that only touch another platform's directories, so keep platform code in the right folder.
- `foo.lua` and similar scripts contain hex-escaped generated strings — leave them alone unless explicitly asked.
- The clangd configuration (`.clangd`) expects `-std=c++26 -Iinclude` and `build/compile_commands.json`; configure with `--compile_commands=y` to keep LSP working.
- Adding a new library module requires: an option in `xmake/options.xmake.lua`, a target in `xmake/targets/`, entries in the module lists in root `xmake.lua` (configvar + umbrella module deps), and a `STORMKIT_<LIB>_API` header in `include/stormkit/<lib>/api.hpp`.
