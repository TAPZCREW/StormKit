// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

module stormkit.wsi;

import std;

import stormkit.core;

import :core;

namespace stdr = std::ranges;

namespace stormkit::wsi {
    namespace {
        constinit auto wm_hint = std::optional<window_manager> {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto parse_args(array_view<const string_view> args) noexcept -> void {
        auto hint = stdr::find_if(args, [](auto&& v) { return v == "--x11" or v == "--wayland"; });

        if (hint != stdr::cend(args)) {
            if (*hint == "--x11") wm_hint = window_manager::x11;
            else if (*hint == "--wayland")
                wm_hint = window_manager::wayland;
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    window_manager wm() noexcept {
#if STORMKIT_OS_IS_WINDOWS
        return window_manager::win32;
#elif STORMKIT_OS_IS_MACOS
        return window_manager::macos;
#elif STORMKIT_OS_IS_IOS
        return window_manager::ios;
#elif STORMKIT_OS_IS_ANDROID
        return window_manager::android;
#elif STORMKIT_OS_IS_NX
        return window_manager::nintendo_switch;
#elif STORMKIT_OS_IS_LINUX
        auto is_wayland = std::getenv("WAYLAND_DISPLAY") != nullptr;

        if (wm_hint) return wm_hint.value();
        else if (is_wayland)
            return window_manager::wayland;
        else
            return window_manager::x11;
        std::unreachable();
#endif
    }
} // namespace stormkit::wsi
