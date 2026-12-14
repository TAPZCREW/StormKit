// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

module stormkit.log;

import std;

import stormkit.core;

namespace stdr = std::ranges;
namespace stdv = std::views;

namespace stormkit::log {
    namespace {
        constexpr auto default_log_mask = severity::info | severity::error | severity::fatal | severity::warning;

        constinit logger* logger_instance = nullptr;

        constinit auto debug_enabled = false;
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    auto parse_args(array_view<const string_view> args) noexcept -> void {
        debug_enabled = stdr::find_if(args, [](auto&& v) { return v == "--debug" or v == "-d"; }) != stdr::cend(args);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    logger::logger(clock_type::time_point start) noexcept : logger { std::move(start), default_log_mask } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    logger::logger(clock_type::time_point start, severity mask) noexcept : logger { std::move(start), dynarray<sink> {}, mask } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    logger::logger(clock_type::time_point start, dynarray<sink>&& sinks) noexcept
        : logger { std::move(start), std::move(sinks), default_log_mask } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    logger::logger(clock_type::time_point start, dynarray<sink>&& sinks, severity mask) noexcept
        : start_time_ { std::move(start) },
          severity_mask_ { mask },
          sink_mask_ { ~sink_mask { 0 } },
          sinks_ { std::move(sinks) } {
        EXPECTS(not logger_instance);

        if (debug_enabled) severity_mask_ |= severity::debug;

        logger_instance = this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    logger::~logger() noexcept {
        logger_instance = nullptr;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto logger::write(severity severity, const module& module, string_view string) noexcept -> void {
        const auto lock = std::unique_lock(mutex_);

        for (auto [index, s] : sinks_ | stdv::enumerate) {
            if (index < 64 and not has_flag_bit(sink_mask_, sink_mask { 1 } << index)) continue;
            s.write(severity, module, string);
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto logger::flush() noexcept -> void {
        const auto lock = std::unique_lock(mutex_);

        for (auto& s : sinks_) s.flush();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto logger::has_logger() noexcept -> bool {
        if (logger_instance) [[likely]]
            return true;
        return false;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto logger::instance() noexcept -> logger& {
        EXPECTS(logger_instance != nullptr);

        return *logger_instance;
    }
} // namespace stormkit::log