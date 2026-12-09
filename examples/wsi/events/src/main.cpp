// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit;

#include <stormkit/main/main_macro.hpp>

#include "icon_id.hpp"

using namespace stormkit;

constexpr auto LOG_MODULE = log::module { "events" };

template<class... Ts>
inline auto ilog(std::format_string<Ts...> format, Ts&&... args) noexcept -> void {
    LOG_MODULE.ilog(std::move(format), std::forward<Ts>(args)...);
}

template<class... Ts>
inline auto elog(std::format_string<Ts...> format, Ts&&... args) noexcept -> void {
    LOG_MODULE.elog(std::move(format), std::forward<Ts>(args)...);
}

////////////////////////////////////////
////////////////////////////////////////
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

    auto opened = wsi::window::open("StormKit WSI events Example", { 800u, 600u }, wsi::window_flag::resizeable);
    if (not opened) {
        elog("Failed to open window: {}", opened.error());
        return 1;
    }
    auto& window = *opened;
    if (auto res = window.set_icon(STORMKIT_EXAMPLE_WINDOW_ICON_ID); not res) elog("Failed to set window icon: {}", res.error());
    ilog("wm: {}", window.wm());

    window.on<wsi::event_type::closed>([] static noexcept {
        ilog("Close event");
        return true;
    });

    auto foo = 0;
    window.on(wsi::resized_event_cb_type { [](const math::uextent2& extent) static noexcept {
                  ilog("Resize event: {}", extent);
              } },
              wsi::monitor_changed_event_cb_type { [](const wsi::monitor& monitor) noexcept {
                  ilog("Monitor changed event: {}", monitor);
              } },
              wsi::mouse_moved_event_cb_type { [](u8 /*id*/, const math::ivec2& position) noexcept {
                  ilog("Mouse move event: {}", position);
              } },
              wsi::mouse_button_down_event_cb_type {
                [](u8 /*id*/, wsi::mouse_button button, const math::ivec2& position) noexcept {
                    ilog("Mouse button down event: {} {}", button, position);
                } },
              wsi::mouse_button_up_event_cb_type { [](u8 /*id*/, wsi::mouse_button button, const math::ivec2& position) noexcept {
                  ilog("Mouse button up event: {} {}", button, position);
              } },
              wsi::restored_event_cb_type { [] noexcept { ilog("Restored event"); } },
              wsi::minimized_event_cb_type { [] noexcept { ilog("Minimized event"); } },
              wsi::activate_event_cb_type { [] noexcept { ilog("Activate event"); } },
              wsi::deactivate_event_cb_type { [] noexcept { ilog("Deactivate event"); } },
              wsi::key_down_event_cb_type { [&window, &foo](u8 /*id*/, wsi::key key, char c) mutable noexcept {
                  switch (key) {
                      case wsi::key::escape:
                          window.close();
                          ilog("Closing window");
                          break;
                      case wsi::key::w: {
                          auto extent = window.extent();
                          extent->width += 10;
                          window.set_extent(extent);
                      } break;
                      case wsi::key::t: {
                          window.set_title(std::format("StormKit WSI Events Example | T pressed {} times", ++foo));
                      } break;
                      case wsi::key::h: {
                          auto extent = window.extent();
                          extent->height += 10;
                          window.set_extent(extent);
                      } break;
                      case wsi::key::f11:
                          if (auto res = window.toggle_fullscreen(); not res) {
                              elog("Failed to toggle fullscreen: {}", res.error());
                              break;
                          }
                          ilog("Toggling fullscreen to {}", window.fullscreen());
                          break;
                      case wsi::key::f1:
                          window.toggle_hidden_mouse();
                          ilog("Toggling hidden mouse to {}", window.is_mouse_hidden());
                          break;
                      case wsi::key::f2:
                          if (auto res = window.toggle_locked_mouse(); not res) {
                              elog("Failed to toggle locked mouse: {}", res.error());
                              break;
                          }
                          ilog("Toggling locked mouse to {}", window.is_mouse_locked());
                          break;
                      case wsi::key::f3:
                          if (auto res = window.toggle_confined_mouse(); not res) {
                              elog("Failed to toggle confined mouse: {}", res.error());
                              break;
                          }
                          ilog("Toggling confined mouse to {}", window.is_mouse_confined());
                          break;
                      case wsi::key::f4:
                          if (auto res = window.toggle_relative_mouse(); not res) {
                              elog("Failed to toggle relative mouse: {}", res.error());
                              break;
                          }
                          ilog("Toggling relative mouse to {}", window.is_mouse_relative());
                          break;
                      case wsi::key::f5:
                          window.toggle_key_repeat();
                          ilog("Toggling key repeat to {}", window.is_key_repeat_enabled());
                          break;
                      default: break;
                  }

                  ilog("key down --\n    code: {}\n    value: '{}'\n    raw_value: 0x{:0x})", key, c, c);
              } },
              wsi::key_up_event_cb_type { [](u8 /*id*/, wsi::key key, char /*c*/) noexcept {
                  ilog("key up --\n    code: {}", key);
              } });

    while (window.is_open()) {
        if (auto res = window.clear(); not res) {
            elog("Failed to clear window: {}", res.error());
            return 1;
        }
        if (auto res = window.handle_events(); not res) {
            elog("Failed to handle events: {}", res.error());
            return 1;
        }
    }

    return 0;
}
