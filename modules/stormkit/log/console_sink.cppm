// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/log/api.hpp>

export module stormkit.log.console_sink;

import std;

import stormkit.core;
import stormkit.log;

export namespace stormkit::log {
    class STORMKIT_LOG_API console_sink final {
      public:
        console_sink() noexcept;
        ~console_sink() noexcept;

        console_sink(const console_sink&) noexcept                    = delete;
        auto operator=(const console_sink&) noexcept -> console_sink& = delete;

        console_sink(console_sink&&) noexcept;
        auto operator=(console_sink&&) noexcept -> console_sink&;

        auto write(severity severity, const module& module, string_view string) noexcept -> void;
        auto flush() noexcept -> void;

      private:
        std::chrono::high_resolution_clock::time_point start_time_;
#if STORMKIT_OS_IS_WINDOWS
        bool owns_console_ = false;
#endif
    };
} // namespace stormkit::log
