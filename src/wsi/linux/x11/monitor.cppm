// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/try_expected.hpp>
#include <xcb/randr.h>
#include <xcb/xcb.h>

module stormkit.wsi:linux.x11.monitor;

import std;
import stormkit.core;

import :core;
import :monitor;

import :linux.x11.context;
import :linux.x11.xcb;

namespace stdr = std::ranges;

namespace stormkit::wsi::linux::x11 {
    /////////////////////////////////////
    /////////////////////////////////////
    auto get_monitors(window_manager, bool update) noexcept -> core::system_result<array_view<const monitor>> {
        thread_local auto monitors = dynarray<monitor> {};

        if (stdr::empty(monitors) or update) {
            Try(xcb::init());
            auto& globals   = xcb::get_globals();
            auto  refreshed = dynarray<monitor> {};

            using xmonitors = raii_capsule<xcb_randr_get_monitors_reply_t*,
                                           xcb_randr_get_monitors_reply,
                                           std::free,
                                           struct monitor_tag>;
            using output    = raii_capsule<xcb_randr_get_output_info_reply_t*,
                                           xcb_randr_get_output_info_reply,
                                           std::free,
                                           struct output_tag>;
            using CRTC = raii_capsule<xcb_randr_get_crtc_info_reply_t*, xcb_randr_get_crtc_info_reply, std::free, struct CRTCTag>;

            const auto root = xcb_setup_roots_iterator(xcb_get_setup(globals.connection)).data;

            auto error        = xcb::generic_error::empty();
            auto xcb_monitors = xmonitors::create(globals.connection,
                                                  xcb_randr_get_monitors(globals.connection, root->root, 0),
                                                  &error.handle());
            Try(xcb::check_reply(globals.connection, xcb_monitors.handle(), error));
            Try(xcb::check_request(globals.connection, xcb_randr_select_input_checked(globals.connection, root->root, true)));

            auto xcb_monitor_iter = xcb_randr_get_monitors_monitors_iterator(xcb_monitors);
            for (; xcb_monitor_iter.rem; xcb_randr_monitor_info_next(&xcb_monitor_iter)) {
                auto monitor_info = xcb_monitor_iter.data;

                auto& monitor = refreshed.emplace_back();
                if (monitor_info->primary) monitor.flags = monitor::flag::primary;

                TryTo(name, xcb::get_atom_name(monitor_info->name));
                monitor.name = std::move(name);

                auto len     = xcb_randr_monitor_info_outputs_length(monitor_info);
                auto outputs = xcb_randr_monitor_info_outputs(monitor_info);

                for (auto j : range(len)) {
                    auto
                      output_cookie = xcb_randr_get_output_info(globals.connection, outputs[j], xcb_monitors.handle()->timestamp);
                    auto output     = output::create(globals.connection, output_cookie, &error.handle());

                    Try(xcb::check_reply(globals.connection, output.handle(), error));
                    if (output.handle()->connection != XCB_RANDR_CONNECTION_CONNECTED) continue;
                    if (output.handle()->crtc == XCB_NONE) continue;

                    auto crtc_cookie = xcb_randr_get_crtc_info(globals.connection,
                                                               output.handle()->crtc,
                                                               output.handle()->timestamp);
                    auto crtc        = CRTC::create(globals.connection, crtc_cookie, &error.handle());
                    Try(xcb::check_reply(globals.connection, crtc.handle(), error));

                    monitor.extents.emplace_back(math::extent2 { as<u32>(crtc.handle()->width), as<u32>(crtc.handle()->height) });
                }

                if (stdr::empty(monitor.extents))
                    monitor.extents.emplace_back(math::extent2 { as<u32>(xcb_monitor_iter.data->width),
                                                                 as<u32>(xcb_monitor_iter.data->height) });
            }
            monitors = std::move(refreshed);
        }
        return array_view<const monitor> { monitors };
    }
} // namespace stormkit::wsi::linux::x11
