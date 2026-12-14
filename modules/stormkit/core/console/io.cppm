// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <cstdio>

#include <stormkit/core/api.hpp>
#include <stormkit/core/platform_macro.hpp>

#if STORMKIT_OS_IS_WINDOWS
    #include <fcntl.h>
    #include <io.h>
#else
    #include <unistd.h>
#endif

export module stormkit.core.console.io;

import std;

#if STORMKIT_OS_IS_WINDOWS
import stormkit.platform.win32;
#endif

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
    auto get_stderr_fd() noexcept -> int;
    [[nodiscard]]
    auto get_stdout_fd() noexcept -> int;
    [[nodiscard]]
    auto get_stdin_fd() noexcept -> int;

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

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto get_stderr_fd() noexcept -> int {
#if STORMKIT_OS_IS_WINDOWS
        return ::_fileno(get_stderr());
#else
        return STDERR_FILENO;
#endif
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto get_stdout_fd() noexcept -> int {
#if STORMKIT_OS_IS_WINDOWS
        return ::_fileno(get_stdout());
#else
        return STDOUT_FILENO;
#endif
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto get_stdin_fd() noexcept -> int {
#if STORMKIT_OS_IS_WINDOWS
        return ::_fileno(get_stdin());
#else
        return STDIN_FILENO;
#endif
    }

#if STORMKIT_OS_IS_WINDOWS
    namespace {
        constexpr auto max_console_lines = ::win32::WORD { 500 };

        auto redirect_stream(::win32::HANDLE handle, std::FILE* stream, const char* mode) -> void {
            const auto fd = ::_open_osfhandle(std::bit_cast<iptr>(handle), _O_TEXT);
            auto*      fp = ::_fdopen(fd, mode);

            if (fp != nullptr) {
                ::_dup2(::_fileno(fp), ::_fileno(stream));
                std::fclose(fp);
            }
        }
    } // namespace
#endif

    /////////////////////////////////////
    /////////////////////////////////////
    auto has_console() noexcept -> bool {
#if STORMKIT_OS_IS_WINDOWS
        return ::win32::GetFileType(::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE)) == ::win32::FILE_TYPE_CHAR;
#else
        return ::isatty(STDOUT_FILENO) == 1;
#endif
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto open_console(bool allocate) noexcept -> console_state {
#if STORMKIT_OS_IS_WINDOWS
        if (has_console()) return console_state::attached;

        auto state = console_state::unavailable;

        if (::win32::AttachConsole(::win32::ATTACH_PARENT_PROCESS) == ::win32::TRUE) {
            state = console_state::attached;
        } else if (allocate and ::win32::AllocConsole() == ::win32::TRUE) {
            state = console_state::allocated;
        }

        if (state != console_state::unavailable) {
            redirect_stream(::win32::GetStdHandle(::win32::STD_INPUT_HANDLE), stdin, "r");
            redirect_stream(::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE), stdout, "w");
            redirect_stream(::win32::GetStdHandle(::win32::STD_ERROR_HANDLE), stderr, "w");

            if (state == console_state::allocated) {
                // grow the screen buffer so the output can scroll
                const auto handle = ::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE);
                auto       info   = ::win32::CONSOLE_SCREEN_BUFFER_INFO {};

                ::win32::GetConsoleScreenBufferInfo(handle, &info);
                info.dwSize.Y = max_console_lines;
                ::win32::SetConsoleScreenBufferSize(handle, info.dwSize);
            }

            std::locale::global(std::locale { "" });
            ::win32::SetConsoleOutputCP(::win32::CP_UTF8);
            ::win32::SetConsoleCP(::win32::CP_UTF8);
            std::ios::sync_with_stdio(true);
        }

        return state;
#else
        return (has_console()) ? console_state::attached : console_state::unavailable;
#endif
    }
}} // namespace stormkit::core
