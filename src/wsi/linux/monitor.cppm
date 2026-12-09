// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module stormkit.wsi:linux.monitor;

import std;
import stormkit.core;

import :core;
import :monitor;

import :linux.wayland.monitor;
import :linux.x11.monitor;

namespace stormkit::wsi::linux {
    /////////////////////////////////////
    /////////////////////////////////////
    auto get_monitors(window_manager wm, bool update = false) noexcept -> core::system_result<array_view<const monitor>> {
        switch (wm) {
            case window_manager::x11: return x11::get_monitors(wm, update);
            case window_manager::wayland: return wayland::get_monitors(wm, update);
            default: break;
        }

        std::unreachable();
    }

} // namespace stormkit::wsi::linux
