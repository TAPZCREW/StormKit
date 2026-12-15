// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <unistd.h>

module stormkit.core.console.io;

import std;

namespace stormkit { inline namespace core {
    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stderr_fd() noexcept -> int {
        return STDERR_FILENO;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stdout_fd() noexcept -> int {
        return STDOUT_FILENO;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stdin_fd() noexcept -> int {
        return STDIN_FILENO;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto has_console() noexcept -> bool {
        return ::isatty(STDOUT_FILENO) == 1;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto open_console(bool) noexcept -> console_state {
        return (has_console()) ? console_state::attached : console_state::unavailable;
    }
}} // namespace stormkit::core