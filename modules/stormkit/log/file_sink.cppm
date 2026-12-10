// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/log/api.hpp>

export module stormkit.log.file_sink;

import std;

import stormkit.core;
import stormkit.log;

namespace stdfs = std::filesystem;

export namespace stormkit::log {
    class STORMKIT_LOG_API file_sink final {
      public:
        explicit file_sink(stdfs::path path) noexcept;
        ~file_sink() noexcept;

        file_sink(const file_sink&) noexcept                    = delete;
        auto operator=(const file_sink&) noexcept -> file_sink& = delete;

        file_sink(file_sink&&) noexcept;
        auto operator=(file_sink&&) noexcept -> file_sink&;

        auto write(severity severity, const module& module, string_view string) noexcept -> void;
        auto flush() noexcept -> void;

      private:
        static auto create_file(const stdfs::path& path) noexcept -> io::file_descriptor<io::open_mode::utf8>;

        std::chrono::high_resolution_clock::time_point start_time_;
        io::file_descriptor<io::open_mode::utf8>       file_;
    };
} // namespace stormkit::log
