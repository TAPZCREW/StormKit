// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module stormkit.log.file_sink;

import std;

import stormkit.core;
import stormkit.log;

using namespace std::literals;

namespace stdfs = std::filesystem;

namespace stormkit::log {
    ////////////////////////////////////////
    ////////////////////////////////////////
    file_sink::file_sink(stdfs::path path) noexcept
        : start_time_ { std::chrono::high_resolution_clock::now() }, file_ { create_file(path) } {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    file_sink::~file_sink() noexcept {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    file_sink::file_sink(file_sink&& other) noexcept
        : start_time_ { std::move(other.start_time_) }, file_ { std::move(other.file_) } {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto file_sink::operator=(file_sink&& other) noexcept -> file_sink& {
        if (this != &other) {
            start_time_ = other.start_time_;
            file_       = std::move(other.file_);
        }

        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto file_sink::create_file(const stdfs::path& path) noexcept -> io::file_descriptor<io::open_mode::utf8> {
        const auto parent = path.parent_path();
        if (not parent.empty() and not stdfs::exists(parent)) stdfs::create_directory(parent);

        auto file = io::file_descriptor<io::open_mode::utf8>::open(path, io::access::write | io::access::truncate);
        expects(file.has_value(), "could not open log file");

        return std::move(*file);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto file_sink::flush() noexcept -> void {
        file_.flush();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto file_sink::write(severity severity_, const module& m, std::string_view str) noexcept -> void {
        const auto now  = std::chrono::high_resolution_clock::now();
        const auto time = std::chrono::duration_cast<std::chrono::seconds>(now - start_time_).count();

        static constexpr auto format_string             = "[{}, {}] {}\n"sv;
        static constexpr auto format_string_with_module = "[{}, {}, {}] {}\n"sv;

        auto       final_string = string {};
        const auto severity_str = replace(as<string_view>(severity_), "severity::", "");
        if (std::empty(m.name)) final_string = std::format(format_string, severity_str, time, str);
        else
            final_string = std::format(format_string_with_module, severity_str, time, m.name, str);

        auto _ = file_.write(array_view<const char> { std::data(final_string), std::size(final_string) });
    }
} // namespace stormkit::log