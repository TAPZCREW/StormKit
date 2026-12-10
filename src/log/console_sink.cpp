// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#if STORMKIT_OS_IS_WINDOWS
    #include <cstdio>

    #include <fcntl.h>
    #include <io.h>
#endif

module stormkit.log.console_sink;

import std;

import stormkit.core;
import stormkit.log;

#if STORMKIT_OS_IS_WINDOWS
import stormkit.platform.win32;
#endif

using namespace std::literals;

namespace stdr = std::ranges;

namespace stormkit::log {
    namespace {
        constexpr auto style_map = make_static_hash_map<severity, console_style>({
          { severity::info,    console_style { .fg = console_color::green, .modifiers = style_modifier::inverse }   },
          { severity::warning, console_style { .fg = console_color::magenta, .modifiers = style_modifier::inverse } },
          { severity::error,   console_style { .fg = console_color::yellow, .modifiers = style_modifier::inverse }  },
          { severity::fatal,   console_style { .fg = console_color::red, .modifiers = style_modifier::inverse }     },
          { severity::debug,   console_style { .fg = console_color::cyan, .modifiers = style_modifier::inverse }    },
        });

        constexpr auto format_string             = "{}[ {:^7} | {}{:02} ]{} {}"sv;
        constexpr auto format_string_with_module = "{}[ {:^7} | {} | {}{:02} ]{} {}"sv;
    } // namespace

    ////////////////////////////////////////
    ////////////////////////////////////////
    console_sink::console_sink() noexcept : start_time_ { std::chrono::high_resolution_clock::now() } {
#if STORMKIT_OS_IS_WINDOWS
        static auto console_opened = false;

        if (not console_opened) {
            const auto file_type = ::win32::GetFileType(::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE));

            if (file_type == ::win32::FILE_TYPE_CHAR) {
                console_opened = true;
            } else if (file_type != ::win32::FILE_TYPE_PIPE) {
                auto has_console = ::win32::AttachConsole(::win32::ATTACH_PARENT_PROCESS) == ::win32::TRUE;

                if (not has_console) {
                    has_console   = ::win32::AllocConsole() == ::win32::TRUE;
                    owns_console_ = has_console;
                }

                if (has_console) {
                    auto std_handle = ::win32::GetStdHandle(::win32::STD_INPUT_HANDLE);
                    auto fd         = _open_osfhandle(std::bit_cast<iptr>(std_handle), _O_TEXT);
                    auto fp         = _fdopen(fd, "r");
                    _dup2(_fileno(fp), _fileno(stdin));

                    std_handle = ::win32::GetStdHandle(::win32::STD_OUTPUT_HANDLE);
                    fd         = _open_osfhandle(std::bit_cast<iptr>(std_handle), _O_TEXT);
                    fp         = _fdopen(fd, "w");
                    _dup2(_fileno(fp), _fileno(stdout));

                    std_handle = ::win32::GetStdHandle(::win32::STD_ERROR_HANDLE);
                    fd         = _open_osfhandle(std::bit_cast<iptr>(std_handle), _O_TEXT);
                    fp         = _fdopen(fd, "w");
                    _dup2(_fileno(fp), _fileno(stderr));

                    ::win32::SetConsoleOutputCP(::win32::CP_UTF8);
                    ::win32::SetConsoleCP(::win32::CP_UTF8);

                    console_opened = true;
                }
            }
        }
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    console_sink::~console_sink() noexcept {
#if STORMKIT_OS_IS_WINDOWS
        if (owns_console_) ::win32::FreeConsole();
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    console_sink::console_sink(console_sink&& other) noexcept : start_time_ { std::move(other.start_time_) } {
#if STORMKIT_OS_IS_WINDOWS
        owns_console_ = std::exchange(other.owns_console_, false);
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto console_sink::operator=(console_sink&& other) noexcept -> console_sink& {
        if (this != &other) {
            start_time_ = other.start_time_;
#if STORMKIT_OS_IS_WINDOWS
            owns_console_ = std::exchange(other.owns_console_, false);
#endif
        }

        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto console_sink::write(severity severity_, const module& module, std::string_view str) noexcept -> void {
        const auto now      = std::chrono::high_resolution_clock::now();
        const auto time     = std::chrono::hh_mm_ss { std::chrono::duration_cast<std::chrono::seconds>(now - start_time_) };
        const auto sign     = time.is_negative() ? "-"sv : ""sv;
        const auto seconds  = time.seconds().count();
        const auto is_error = severity_ == severity::error or severity_ == severity::fatal;
        const auto out      = (is_error) ? get_stderr() : get_stdout();
        const auto style    = style_map.at(severity_);

        if (stdr::empty(module.name)) std::println(out, format_string, style, severity_, sign, seconds, ecma48::reset, str);
        else
            std::println(out, format_string_with_module, style, severity_, module.name, sign, seconds, ecma48::reset, str);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto console_sink::flush() noexcept -> void {
        std::fflush(get_stdout());
        std::fflush(get_stderr());
    }
} // namespace stormkit::log