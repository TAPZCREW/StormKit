// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit;

#include <stormkit/main/main_macro.hpp>

#include "icon_id.hpp"

using namespace stormkit;
using namespace stormkit::literals;
using namespace std::literals;

namespace stdr = std::ranges;

constexpr auto LOG_MODULE = log::module { "framebuffer" };

template<class... Ts>
inline auto ilog(std::format_string<Ts...> format, Ts&&... args) noexcept -> void {
    LOG_MODULE.ilog(std::move(format), std::forward<Ts>(args)...);
}

template<class... Ts>
inline auto elog(std::format_string<Ts...> format, Ts&&... args) noexcept -> void {
    LOG_MODULE.elog(std::move(format), std::forward<Ts>(args)...);
}

auto update_pixels(stormkit::thread_pool& pool, dynarray<ucolor_rgb>& pixels, const auto& extent) noexcept {
    const auto rect_width  = extent->width / 5;
    const auto rect_height = extent->height / 5;

    const auto rect = math::urect {
        (extent->width / 2) - (rect_width / 2),
        (extent->height / 2) - (rect_height / 2),
        rect_width,
        rect_height,
    };

    pixels.resize(extent->height * extent->width, colors::red<u8>);

    auto data = mdarray_view { stdr::data(pixels), as<usize>(extent->height), as<usize>(extent->width) };
    parallel_for(pool, range(extent->width * extent->height), [&rect, data, &extent](auto x_y) mutable noexcept {
        const auto x = as<u32>(x_y % extent->width);
        const auto y = as<u32>(x_y / extent->width);

        if (math::AABB(math::uvec2 { as<u32>(x), as<u32>(y) }, rect)) data[y, x] = colors::black<u8>;
        else {
            const auto color_id = as<f32>(x) / as<f32>(extent->width);
            if (color_id >= 0.8) data[y, x] = colors::blue<u8>;
            else if (color_id >= 0.6)
                data[y, x] = colors::green<u8>;
            else if (color_id >= 0.4)
                data[y, x] = colors::white<u8>;
            else if (color_id >= 0.2)
                data[y, x] = colors::yellow<u8>;
            else
                data[y, x] = colors::red<u8>;
        }
    });
}

auto main(array_view<const string_view> args) -> int {
    wsi::parse_args(args);
    log::parse_args(args);

    auto logger = log::logger::create_logger_instance<log::console_logger>();

    const auto monitors = wsi::get_monitors();
    if (not monitors) {
        elog("Failed to enumerate monitors: {}", monitors.error());
        return 1;
    }
    ilog("--- Monitors ---");
    ilog("{}", *monitors);

    auto opened = wsi::window::open("Hello world", { 800_u32, 600_u32 }, wsi::window_flag::resizeable);
    if (not opened) {
        elog("Failed to open window: {}", opened.error());
        return 1;
    }
    auto& window = *opened;
    if (auto res = window.set_icon(STORMKIT_EXAMPLE_WINDOW_ICON_ID); not res) elog("Failed to set window icon: {}", res.error());
    ilog("wm: {}", window.wm());

    auto pool   = core::thread_pool {};
    auto pixels = dynarray<ucolor_rgb> {};
    update_pixels(pool, pixels, window.extent());
    auto active        = true;
    auto resize_result = core::system_result<void> {};
    window.on(wsi::resized_event_cb_type { [&](const math::uextent2& extent) mutable noexcept {
                  update_pixels(pool, pixels, extent);
                  if (resize_result) resize_result = window.fill_framebuffer(pixels);
              } },
              wsi::restored_event_cb_type { [&active] mutable noexcept { active = true; } },
              wsi::minimized_event_cb_type { [&active] mutable noexcept { active = false; } },
              wsi::key_down_event_cb_type { [&window](u8 /*id*/, wsi::key k, char /*c*/) mutable noexcept {
                  if (k == wsi::key::escape) window.close();
              } });

    while (window.is_open()) {
        if (not active) std::this_thread::yield();
        else if (auto res = window.fill_framebuffer(pixels); not res) {
            elog("Failed to fill framebuffer: {}", res.error());
            return 1;
        }
        if (auto res = window.handle_events(); not res) {
            elog("Failed to handle events: {}", res.error());
            return 1;
        }
        if (not resize_result) {
            elog("Failed to fill resized framebuffer: {}", resize_result.error());
            return 1;
        }
    }

    return 0;
}
