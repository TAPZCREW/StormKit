// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.math;
import stormkit.test;
import stormkit.wsi;

#include <stormkit/core/platform_macro.hpp>
#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace stdr = std::ranges;

namespace {
    auto _ = test::test_suite {
        "wsi.wsi",
        {
          { "wsi.window_manager.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(wsi::window_manager::win32) == "window_manager::win32");
                EXPECTS(as<string_view>(wsi::window_manager::wayland) == "window_manager::wayland");
                EXPECTS(as<string_view>(wsi::window_manager::x11) == "window_manager::x11");
                EXPECTS(as<string_view>(wsi::window_manager::android) == "window_manager::android");
                EXPECTS(as<string_view>(wsi::window_manager::macos) == "window_manager::macos");
                EXPECTS(as<string_view>(wsi::window_manager::ios) == "window_manager::ios");
                EXPECTS(as<string_view>(wsi::window_manager::tvos) == "window_manager::tvos");
                EXPECTS(as<string_view>(wsi::window_manager::nintendo_switch) == "window_manager::nintendo_switch");
            } },
          { "wsi.key.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(wsi::key::a) == "key::a");
                EXPECTS(as<string_view>(wsi::key::z) == "key::z");
                EXPECTS(as<string_view>(wsi::key::num_0) == "key::num_0");
                EXPECTS(as<string_view>(wsi::key::left) == "key::left");
                EXPECTS(as<string_view>(wsi::key::l_control) == "key::l_control");
                EXPECTS(as<string_view>(wsi::key::escape) == "key::escape");
                EXPECTS(as<string_view>(wsi::key::iso) == "key::iso");
                EXPECTS(as<string_view>(wsi::key::f1) == "key::f1");
                EXPECTS(as<string_view>(wsi::key::f20) == "key::f20");
                EXPECTS(as<string_view>(wsi::key::unknown) == "key::unknown");
            } },
          { "wsi.mouse_button.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(wsi::mouse_button::left) == "mouse_button::left");
                EXPECTS(as<string_view>(wsi::mouse_button::right) == "mouse_button::right");
                EXPECTS(as<string_view>(wsi::mouse_button::middle) == "mouse_button::middle");
                EXPECTS(as<string_view>(wsi::mouse_button::button_1) == "mouse_button::button_1");
                EXPECTS(as<string_view>(wsi::mouse_button::button_12) == "mouse_button::button_12");
            } },
          { "wsi.event_type.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(wsi::event_type::none) == "event_type::none");
                EXPECTS(as<string_view>(wsi::event_type::closed) == "event_type::closed");
                EXPECTS(as<string_view>(wsi::event_type::monitor_changed) == "event_type::monitor_changed");
                EXPECTS(as<string_view>(wsi::event_type::resized) == "event_type::resized");
                EXPECTS(as<string_view>(wsi::event_type::restored) == "event_type::restored");
                EXPECTS(as<string_view>(wsi::event_type::minimized) == "event_type::minimized");
                EXPECTS(as<string_view>(wsi::event_type::key_down) == "event_type::key_down");
                EXPECTS(as<string_view>(wsi::event_type::key_up) == "event_type::key_up");
                EXPECTS(as<string_view>(wsi::event_type::mouse_button_down) == "event_type::mouse_button_down");
                EXPECTS(as<string_view>(wsi::event_type::mouse_button_up) == "event_type::mouse_button_up");
                EXPECTS(as<string_view>(wsi::event_type::mouse_moved) == "event_type::mouse_moved");
                EXPECTS(as<string_view>(wsi::event_type::activate) == "event_type::activate");
                EXPECTS(as<string_view>(wsi::event_type::deactivate) == "event_type::deactivate");
            } },
          { "wsi.window_flag.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(wsi::window_flag::standard) == "window_flag::standard");
                EXPECTS(as<string_view>(wsi::window_flag::borderless) == "window_flag::borderless");
                EXPECTS(as<string_view>(wsi::window_flag::resizeable) == "window_flag::resizeable");
                EXPECTS(as<string_view>(wsi::window_flag::external_context) == "window_flag::external_context");
            } },
          { "wsi.window_flag.bits",
            [] static noexcept {
                constexpr auto combined = wsi::window_flag::standard | wsi::window_flag::resizeable;
                EXPECTS(core::has_flag_bit(combined, wsi::window_flag::standard));
                EXPECTS(core::has_flag_bit(combined, wsi::window_flag::resizeable));
                EXPECTS(not core::has_flag_bit(combined, wsi::window_flag::borderless));
                EXPECTS(not core::has_flag_bit(combined, wsi::window_flag::external_context));
            } },
          { "wsi.monitor.compare",
            [] static noexcept {
                wsi::monitor a {};
                a.name = "monitor";
                a.extents.emplace_back(math::uextent2 { 1920u, 1080u });

                wsi::monitor copy = a;
                EXPECTS(a == copy);
                EXPECTS((a <=> copy) == std::strong_ordering::equal);

                copy.name = "other";
                EXPECTS(not(a == copy));
                EXPECTS(a < copy);
                EXPECTS(copy > a);

                copy.name       = "monitor";
                copy.extents[0] = math::uextent2 { 1920u, 1081u };
                EXPECTS(a < copy);

                wsi::monitor primary {};
                primary.flags = wsi::monitor::flag::primary;
                primary.name  = "monitor";
                primary.extents.emplace_back(math::uextent2 { 1920u, 1080u });
                EXPECTS(a < primary);
                EXPECTS(primary > a);

                wsi::monitor more_extents {};
                more_extents.name = "monitor";
                more_extents.extents.emplace_back(math::uextent2 { 1920u, 1080u });
                more_extents.extents.emplace_back(math::uextent2 { 800u, 600u });
                EXPECTS(a < more_extents);
            } },
          { "wsi.monitor.format",
            [] static noexcept {
                wsi::monitor m {};
                m.name         = "test_monitor";
                m.scale_factor = 2u;
                m.extents.emplace_back(math::uextent2 { 1920u, 1080u });

                const std::string_view prefix = "[monitor name: test_monitor, flags: monitor::flag::none";
                const auto             str    = std::format("{}", m);
                EXPECTS(stdr::starts_with(str, prefix));
                EXPECTS(str.contains("scale_factor: 2"));
            } },
          { "wsi.wm.platform",
            [] static noexcept {
#if STORMKIT_OS_IS_WINDOWS
                EXPECTS(wsi::wm() == wsi::window_manager::win32);

                const std::string_view                arg = "--x11";
                const std::array<std::string_view, 1> args { arg };
                wsi::parse_args(args);
                EXPECTS(wsi::wm() == wsi::window_manager::win32);
#elif STORMKIT_OS_IS_LINUX
                EXPECTS((wsi::wm() == wsi::window_manager::x11 or wsi::wm() == wsi::window_manager::wayland));

                const std::string_view                arg = "--x11";
                const std::array<std::string_view, 1> args { arg };
                wsi::parse_args(args);
                EXPECTS(wsi::wm() == wsi::window_manager::x11);
#elif STORMKIT_OS_IS_MACOS
                EXPECTS(wsi::wm() == wsi::window_manager::macos);
#endif
            } },
          }
    };
} // namespace