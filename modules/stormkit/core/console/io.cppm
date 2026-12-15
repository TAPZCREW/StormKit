// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <cstdio>

#include <stormkit/core/api.hpp>
#include <stormkit/core/platform_macro.hpp>

export module stormkit.core.console.io;

import std;
import stormkit.core.types;

export namespace stormkit { inline namespace core {
    enum class console_state : u8 {
        unavailable,
        attached,
        allocated,
    };

    [[nodiscard]]
    auto get_stderr() noexcept -> std::FILE*;
    [[nodiscard]]
    auto get_stdout() noexcept -> std::FILE*;
    [[nodiscard]]
    auto get_stdin() noexcept -> std::FILE*;

    [[nodiscard]]
    STORMKIT_CORE_API auto get_stderr_fd() noexcept -> int;
    [[nodiscard]]
    STORMKIT_CORE_API auto get_stdout_fd() noexcept -> int;
    [[nodiscard]]
    STORMKIT_CORE_API auto get_stdin_fd() noexcept -> int;

    STORMKIT_CORE_API
    auto has_console() noexcept -> bool;

    STORMKIT_CORE_API
    auto open_console(bool allocate = true) noexcept -> console_state;
}} // namespace stormkit::core

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit { inline namespace core {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_INTRINSIC
    inline auto get_stderr() noexcept -> std::FILE* {
        return std::bit_cast<std::FILE*>(stderr);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_INTRINSIC
    inline auto get_stdout() noexcept -> std::FILE* {
        return std::bit_cast<std::FILE*>(stdout);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_INTRINSIC
    inline auto get_stdin() noexcept -> std::FILE* {
        return std::bit_cast<std::FILE*>(stdin);
    }
}} // namespace stormkit::core