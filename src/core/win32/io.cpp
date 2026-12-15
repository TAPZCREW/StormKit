// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <cstdio>
#include <io.h>

module stormkit.core.console.io;

import std;

import stormkit.platform.win32;

namespace stormkit { inline namespace core {
    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stderr_fd() noexcept -> int {
        return ::_fileno(get_stderr());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stdout_fd() noexcept -> int {
        return ::_fileno(get_stdout());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_stdin_fd() noexcept -> int {
        return ::_fileno(get_stdin());
    }

    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        constexpr auto max_console_lines = ::win32::WORD { 500 };

        /////////////////////////////////////
        /////////////////////////////////////
        auto redirect_stream(const char* device, const char* mode, std::FILE* stream) -> void {
            std::FILE* fp = nullptr;
            ::freopen_s(&fp, device, mode, stream);
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto open_console_device(const wchar_t* name, ::win32::DWORD access) -> ::win32::HANDLE {
            return ::win32::CreateFileW(name,
                                        access,
                                        ::win32::FILE_SHARE_READ | ::win32::FILE_SHARE_WRITE,
                                        nullptr,
                                        ::win32::OPEN_EXISTING,
                                        0,
                                        nullptr);
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto connect_stream(::win32::DWORD std_handle_id, const char* device, std::FILE* stream, const char* mode) -> void {
            const auto handle_type = ::win32::GetFileType(::win32::GetStdHandle(std_handle_id));

            if (handle_type == ::win32::FILE_TYPE_PIPE or handle_type == ::win32::FILE_TYPE_DISK) return;

            redirect_stream(device, mode, stream);
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto console_output_handle() noexcept -> ::win32::HANDLE {
            const auto handle = ::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE);

            if (::win32::GetFileType(handle) == ::win32::FILE_TYPE_CHAR) return handle;

            const auto fd = get_stdout_fd();

            return fd >= 0 ? reinterpret_cast<::win32::HANDLE>(::_get_osfhandle(fd)) : handle;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto enable_virtual_terminal_processing(::win32::HANDLE handle) noexcept -> void {
            auto mode = ::win32::DWORD {};

            if (::win32::GetConsoleMode(handle, &mode) == ::win32::FALSE) return;

            ::win32::SetConsoleMode(handle, mode | ::win32::ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    auto has_console() noexcept -> bool {
        const auto handle_type = ::win32::GetFileType(::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE));

        if (handle_type == ::win32::FILE_TYPE_CHAR) return true;
        if (handle_type == ::win32::FILE_TYPE_PIPE or handle_type == ::win32::FILE_TYPE_DISK) return false;

        const auto fd = get_stdout_fd();

        return fd >= 0
               and ::win32::GetFileType(reinterpret_cast<::win32::HANDLE>(::_get_osfhandle(fd))) == ::win32::FILE_TYPE_CHAR;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto open_console(bool allocate) noexcept -> console_state {
        if (has_console()) {
            enable_virtual_terminal_processing(console_output_handle());
            return console_state::attached;
        }

        auto state = console_state::unavailable;

        if (::win32::AttachConsole(::win32::ATTACH_PARENT_PROCESS) == ::win32::TRUE) {
            state = console_state::attached;
        } else if (allocate and ::win32::AllocConsole() == ::win32::TRUE) {
            state = console_state::allocated;
        }

        if (state != console_state::unavailable) {
            connect_stream(::win32::STD_INPUT_HANDLE, "CONIN$", stdin, "r");
            connect_stream(::win32::STD_OUTPUT_HANDLE, "CONOUT$", stdout, "w");
            connect_stream(::win32::STD_ERROR_HANDLE, "CONOUT$", stderr, "w");

            const auto handle = open_console_device(L"CONOUT$", ::win32::GENERIC_READ | ::win32::GENERIC_WRITE);

            enable_virtual_terminal_processing(handle);

            if (state == console_state::allocated) {
                // grow the screen buffer so the output can scroll
                auto info = ::win32::CONSOLE_SCREEN_BUFFER_INFO {};

                ::win32::GetConsoleScreenBufferInfo(handle, &info);
                info.dwSize.Y = max_console_lines;
                ::win32::SetConsoleScreenBufferSize(handle, info.dwSize);
            }

            ::win32::CloseHandle(handle);

            std::locale::global(std::locale { "" });
            ::win32::SetConsoleOutputCP(::win32::CP_UTF8);
            ::win32::SetConsoleCP(::win32::CP_UTF8);
            std::ios::sync_with_stdio(true);
        }

        return state;
    }
}} // namespace stormkit::core