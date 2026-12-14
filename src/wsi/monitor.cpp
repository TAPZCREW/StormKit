// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <stormkit/core/try_expected.hpp>

module stormkit.wsi;

import std;

import stormkit.core;

import :monitor;
import :core;

#if STORMKIT_OS_IS_WINDOWS
import :win32.monitor;
namespace impl = stormkit::wsi::win32;
#elif STORMKIT_OS_IS_LINUX
import :linux.monitor;
namespace impl = stormkit::wsi::linux;
#elif STORMKIT_OS_IS_MACOS
import :macos.monitor;
namespace impl = stormkit::wsi::macos;
#elif STORMKIT_OS_IS_IOS
import :ios.monitor;
namespace impl = stormkit::wsi::ios;
#else
    #error "OS not supported !"
#endif

namespace stdr = std::ranges;

using namespace std::literals;

namespace stormkit::wsi {
    /////////////////////////////////////
    /////////////////////////////////////
    auto get_monitors(bool update) noexcept -> core::system_result<array_view<const monitor>> {
        return impl::get_monitors(wm(), update);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_primary_monitor() noexcept -> core::system_result<std::reference_wrapper<const monitor>> {
        TryTo(monitors, get_monitors());
        const auto primary = stdr::find_if(monitors, [](const auto& monitor) static noexcept {
            return has_flag_bit(monitor.flags, monitor::flag::primary);
        });
        if (primary == monitors.end()) return std::unexpected { core::error_code::from_stderrc(std::errc::no_such_device) };
        return std::cref(*primary);
    }
} // namespace stormkit::wsi
