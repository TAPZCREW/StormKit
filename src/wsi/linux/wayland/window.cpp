// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <linux/input-event-codes.h>
#include <unistd.h>

#include <xkbcommon/xkbcommon.h>

#include <wayland-client.h>
#include <wayland-cursor.h>
#include <xdg-shell.h>

#include <content-type-v1.h>
#include <cursor-shape-v1.h>
#include <pointer-constraints-unstable-v1.h>
#include <pointer-warp-v1.h>
#include <relative-pointer-unstable-v1.h>
#include <single-pixel-buffer-v1.h>
#include <viewporter.h>
#include <xdg-decoration-unstable-v1.h>

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>

module stormkit.wsi;

import std;

import stormkit.core;

import :linux.wayland.window;
import :linux.wayland;
import :linux.wayland.context;
import :linux.wayland.input;

namespace stdr  = std::ranges;
namespace stdv  = std::views;
namespace stdfs = std::filesystem;

namespace stormkit::wsi::linux::wayland {
    namespace wl {
        auto xdg_surface_configure_handler(void*, ::xdg_surface*, u32) noexcept -> void;

        auto xdg_top_level_configure_bounds_handler(void*, ::xdg_toplevel*, i32, i32) noexcept -> void;
        auto xdg_top_level_configure_handler(void*, ::xdg_toplevel*, i32, i32, wl_array*) noexcept -> void;
        auto xdg_top_level_close_handler(void*, ::xdg_toplevel*) noexcept -> void;

        auto xdg_top_level_decoration_configure_handler(void*, ::zxdg_toplevel_decoration_v1*, u32) noexcept -> void;

        auto surface_enter_handler(void*, wl_surface*, wl_output*) noexcept -> void;
        auto surface_leave_handler(void*, wl_surface*, wl_output*) noexcept -> void;

        namespace {
            constexpr auto g_xdg_surface_listener = xdg_surface_listener {
                .configure = xdg_surface_configure_handler,
            };

            constexpr auto g_xdg_top_level_listener = xdg_toplevel_listener {
                .configure        = xdg_top_level_configure_handler,
                .close            = xdg_top_level_close_handler,
                .configure_bounds = xdg_top_level_configure_bounds_handler,
                .wm_capabilities  = nullptr
            };

            constexpr auto g_xdg_top_level_decoration_listener = zxdg_toplevel_decoration_v1_listener {
                .configure = xdg_top_level_decoration_configure_handler,
            };

            constexpr auto g_surface_listener = wl_surface_listener {
                .enter                      = surface_enter_handler,
                .leave                      = surface_leave_handler,
                .preferred_buffer_scale     = nullptr,
                .preferred_buffer_transform = nullptr,
            };

            constexpr auto g_confined_pointer_listener = zwp_confined_pointer_v1_listener {
                .confined   = pointer_contraints_confined_handler,
                .unconfined = pointer_contraints_unconfined_handler,
            };

            constexpr auto g_locked_pointer_listener = zwp_locked_pointer_v1_listener {
                .locked   = pointer_contraints_locked_handler,
                .unlocked = pointer_contraints_unlocked_handler,
            };

            constexpr auto g_relative_pointer_listener = zwp_relative_pointer_v1_listener {
                .relative_motion = relative_pointer_relative_motion_handler
            };
        } // namespace
    } // namespace wl

    /////////////////////////////////////
    /////////////////////////////////////
    window::window() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    window::~window() noexcept {
        if (surface_) close();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    window::window(window&& other) noexcept
        : window_base(std::move(other)),
          m_scale(other.m_scale),
          configured_(other.configured_),
          scale_content_(other.scale_content_),
          flags_(other.flags_),
          current_output_(other.current_output_),
          handles_(std::exchange(other.handles_, {})),
          surface_(std::move(other.surface_)),
          xdg_surface_(std::move(other.xdg_surface_)),
          xdg_top_level_(std::move(other.xdg_top_level_)),
          xdg_top_level_decoration_(std::move(other.xdg_top_level_decoration_)),
          content_type_(std::move(other.content_type_)),
          viewport_(std::move(other.viewport_)),
          shm_buffer_(std::move(other.shm_buffer_)),
          shm_pool_(std::move(other.shm_pool_)),
          pixel_buffer_(std::move(other.pixel_buffer_)),
          pending_state_(std::move(other.pending_state_)) {
        other.state_.open = false;
        if (not surface_) return;
        wl_surface_set_user_data(surface_, this);
        xdg_surface_set_user_data(xdg_surface_, this);
        xdg_toplevel_set_user_data(xdg_top_level_, this);
        auto& globals = wl::get_globals();
        for (auto& [_, owner] : globals.windows)
            if (owner == &other) owner = this;
        for (auto& [_, state] : globals.keyboards)
            if (state.focused_window == &other) state.focused_window = this;
        for (auto& [_, state] : globals.pointers)
            if (state.focused_window == &other) state.focused_window = this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::operator=(window&& other) noexcept -> window& {
        if (this != &other) {
            std::destroy_at(this);
            std::construct_at(this, std::move(other));
        }
        return *this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::open(string&& title, const math::uextent2& extent, window_flag flags) noexcept -> core::system_result<void> {
        Try(wl::init());
        if (surface_) close();
        auto& globals = wl::get_globals();
        auto opened = false;
        const auto cleanup = at_scope_exit_do([&] noexcept { if (not opened) close(); });

        surface_ = wl::surface::create(globals.compositor);
        if (not surface_) return std::unexpected { core::error_code::from_errno() };
        wl_surface_add_listener(surface_, &wl::g_surface_listener, this);

        xdg_surface_ = wl::xdg_surface::create(globals.xdg_wm_base, surface_);
        if (not xdg_surface_) return std::unexpected { core::error_code::from_errno() };
        xdg_surface_add_listener(xdg_surface_, &wl::g_xdg_surface_listener, this);

        xdg_top_level_ = wl::xdg_top_level::create(xdg_surface_);
        if (not xdg_top_level_) return std::unexpected { core::error_code::from_errno() };
        xdg_toplevel_add_listener(xdg_top_level_, &wl::g_xdg_top_level_listener, this);

        const auto app_id = std::format("StormKit/{}", title);
        xdg_toplevel_set_app_id(xdg_top_level_, stdr::data(app_id));

        if (globals.decoration_manager) {
            xdg_top_level_decoration_ = wl::xdg_top_level_decoration::create(globals.decoration_manager, xdg_top_level_);
            if (not xdg_top_level_decoration_) return std::unexpected { core::error_code::from_errno() };
            zxdg_toplevel_decoration_v1_set_mode(xdg_top_level_decoration_, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
            zxdg_toplevel_decoration_v1_add_listener(xdg_top_level_decoration_,
                                                     &wl::g_xdg_top_level_decoration_listener,
                                                     nullptr);
        }

        if (globals.content_type_manager) {
            content_type_ = wl::content_type::create(globals.content_type_manager, surface_);
            if (not content_type_) return std::unexpected { core::error_code::from_errno() };
            // game
            wp_content_type_v1_set_content_type(content_type_, 3);
        }

        globals.windows.emplace_back(surface_, this);

        window_base::set_title(std::move(title));
        state_.extent    = extent;
        state_.visible   = true;
        flags_           = flags;
        state_.open      = true;
        handles_.display = globals.display;
        handles_.surface = surface_;

        if (globals.viewporter) {
            viewport_         = wl::viewport::create(globals.viewporter, surface_);
            if (not viewport_) return std::unexpected { core::error_code::from_errno() };
            const auto extent = as<math::iextent2>(state_.extent);
            wp_viewport_set_destination(viewport_, extent->width, extent->height);
        }

        if (not has_flag_bit(flags_, window_flag::external_context)) {
            Try(reallocate_pixel_buffer());
        }

        wl_surface_commit(surface_);
        Try(wl::dispatch_result(wl_display_roundtrip(globals.display)));
        opened = true;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::close() noexcept -> void {
        auto& globals = wl::get_globals();
        std::erase_if(globals.windows, [&](const auto& entry) noexcept { return entry.second == this; });
        for (auto& [_, state] : globals.keyboards)
            if (state.focused_window == this) state.focused_window = nullptr;
        for (auto& [_, state] : globals.pointers)
            if (state.focused_window == this) {
                state.focused_window = nullptr;
                state.serial.reset();
            }
        pixel_buffer_.reset();
        shm_pool_.reset();
        shm_buffer_.reset();
        viewport_.reset();
        content_type_.reset();
        xdg_top_level_decoration_.reset();
        xdg_top_level_.reset();
        xdg_surface_.reset();
        surface_.reset();
        if (globals.display) wl_display_flush(globals.display);
        handles_ = {};
        current_output_ = nullptr;
        pending_state_ = {};

        state_      = {};
        flags_      = {};
        configured_ = false;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_events() noexcept -> core::system_result<void> {
        if (not state_.open) return {};
        auto& globals = wl::get_globals();
        Try(wl::dispatch_result(wl_display_dispatch(globals.display)));
        handle_key_repeat();
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::clear(const ucolor_rgb& color) noexcept -> core::system_result<void> {
        if (not shm_buffer_) return std::unexpected { core::error_code::from_stderrc(std::errc::operation_not_permitted) };
        const auto value = (255 << 24) + (color.r << 16) + (color.g << 8) + (color.b);

        auto view = array_view<i32> { std::bit_cast<i32*>(shm_buffer_.value().begin()), shm_buffer_->size() / sizeof(i32) };
        stdr::fill(view, value);

        const auto ext = as<math::iextent2>(extent());

        wl_surface_damage(surface_, 0, 0, ext->width, ext->height);
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::fill_framebuffer(array_view<const ucolor_rgb> colors) noexcept -> core::system_result<void> {
        if (not shm_buffer_) return std::unexpected { core::error_code::from_stderrc(std::errc::operation_not_permitted) };
        auto view = array_view<i32> { std::bit_cast<i32*>(shm_buffer_.value().begin()), shm_buffer_->size() / sizeof(i32) };
        if (colors.size() > view.size()) return std::unexpected { core::error_code::from_stderrc(std::errc::invalid_argument) };
        stdr::copy(colors | stdv::transform([](const auto& color) static noexcept {
                       return (255 << 24) + (color.r << 16) + (color.g << 8) + (color.b);
                   }),
                   stdr::begin(view));

        const auto ext = as<math::iextent2>(extent());

        wl_surface_damage(surface_, 0, 0, ext->width, ext->height);
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_title(string&& title) noexcept -> void {
        window_base::set_title(std::move(title));

        xdg_toplevel_set_title(xdg_top_level_, stdr::data(state_.title));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_extent(const math::uextent2&) noexcept -> void {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_fullscreen(bool enabled) noexcept -> core::system_result<void> {
        if (not state_.open or not current_output_) return {};

        if (enabled) xdg_toplevel_set_fullscreen(xdg_top_level_, current_output_);
        else
            xdg_toplevel_unset_fullscreen(xdg_top_level_);
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::confine_mouse(bool confined, u8 mouse_id) noexcept -> core::system_result<void> {
        if (not state_.open) return {};

        auto& globals = wl::get_globals();
        if (not globals.pointer_constraints) return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [pointer, state] = globals.pointers[mouse_id];

        if (not state.serial or has_flag_bit(state.flags, wl::pointer_state::flag::locked)) return {};

        if (confined) {
            if (not has_flag_bit(state.flags, wl::pointer_state::flag::confined)) {
                state.confined_pointer = wl::confined_pointer::
                  create(globals.pointer_constraints, surface_, pointer, nullptr, ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_ONESHOT);
                if (not state.confined_pointer) return std::unexpected { core::error_code::from_errno() };

                zwp_confined_pointer_v1_add_listener(state.confined_pointer, &wl::g_confined_pointer_listener, &state);
                state.flags |= wl::pointer_state::flag::confined;
            }
        } else {
            state.confined_pointer.reset();

            state.flags &= ~wl::pointer_state::flag::confined;
        }
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE
    auto window::is_mouse_confined(u8 mouse_id) const noexcept -> bool {
        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        const auto& [_, state] = globals.pointers[mouse_id];

        return has_flag_bit(state.flags, wl::pointer_state::flag::confined);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::lock_mouse(bool locked, u8 mouse_id) noexcept -> core::system_result<void> {
        if (not state_.open) return {};

        auto& globals = wl::get_globals();
        if (not globals.pointer_constraints) return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [pointer, state] = globals.pointers[mouse_id];

        if (not state.serial or has_flag_bit(state.flags, wl::pointer_state::flag::confined)) return {};

        if (locked) {
            if (not has_flag_bit(state.flags, wl::pointer_state::flag::locked)) {
                state.locked_pointer = wl::locked_pointer::
                  create(globals.pointer_constraints, surface_, pointer, nullptr, ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_PERSISTENT);
                if (not state.locked_pointer) return std::unexpected { core::error_code::from_errno() };

                zwp_locked_pointer_v1_add_listener(state.locked_pointer, &wl::g_locked_pointer_listener, &state);

                state.flags |= wl::pointer_state::flag::locked;
            }
        } else {
            state.locked_pointer.reset();

            state.flags &= ~wl::pointer_state::flag::locked;
        }
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE
    auto window::is_mouse_locked(u8 mouse_id) const noexcept -> bool {
        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        const auto& [_, state] = globals.pointers[mouse_id];

        return has_flag_bit(state.flags, wl::pointer_state::flag::locked);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::hide_mouse(bool hidden, u8 mouse_id) noexcept -> void {
        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [pointer, state] = globals.pointers[mouse_id];

        hide_mouse(hidden, pointer, state);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE
    auto window::is_mouse_hidden(u8 mouse_id) const noexcept -> bool {
        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [_, state] = globals.pointers[mouse_id];

        return has_flag_bit(state.flags, wl::pointer_state::flag::hidden);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_relative_mouse(bool enabled, u8 mouse_id) noexcept -> core::system_result<void> {
        if (not state_.open) return {};

        auto& globals = wl::get_globals();
        if (not globals.relative_pointer_manager) return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [pointer, state] = globals.pointers[mouse_id];

        if (enabled) {
            if (not has_flag_bit(state.flags, wl::pointer_state::flag::relative)) {
                state.relative_pointer = wl::relative_pointer::create(globals.relative_pointer_manager, pointer);
                if (not state.relative_pointer) return std::unexpected { core::error_code::from_errno() };
                zwp_relative_pointer_v1_add_listener(state.relative_pointer, &wl::g_relative_pointer_listener, &state);

                state.flags |= wl::pointer_state::flag::relative;
            }
        } else {
            state.relative_pointer.reset();
            state.flags &= ~wl::pointer_state::flag::relative;
        }
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE
    auto window::is_mouse_relative(u8 mouse_id) const noexcept -> bool {
        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [_, state] = globals.pointers[mouse_id];

        return has_flag_bit(state.flags, wl::pointer_state::flag::relative);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_key_repeat(bool enabled, u8 keyboard_id) noexcept -> void {
        auto& globals = wl::get_globals();

        EXPECTS(keyboard_id < globals.pointers.size());
        auto& [_, state] = globals.keyboards[keyboard_id];

        state.repeat.enabled = enabled;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE
    auto window::is_key_repeat_enabled(u8 keyboard_id) const noexcept -> bool {
        auto& globals = wl::get_globals();

        EXPECTS(keyboard_id < globals.pointers.size());
        auto& [_, state] = globals.keyboards[keyboard_id];

        return state.repeat.enabled;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::show_virtual_keyboard(bool) noexcept -> core::system_result<void> {
        return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_icon(const stdfs::path&) noexcept -> core::system_result<void> {
        return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_icon(u16) noexcept -> core::system_result<void> {
        return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_mouse_position(const math::ivec2& position, u8 mouse_id) noexcept -> core::system_result<void> {
        if (not state_.open) return {};

        auto& globals = wl::get_globals();

        EXPECTS(mouse_id < globals.pointers.size());
        auto& [pointer, state] = globals.pointers[mouse_id];

        if (not state.serial) return {};

        if (has_flag_bit(state.flags, wl::pointer_state::flag::locked))
            zwp_locked_pointer_v1_set_cursor_position_hint(state.locked_pointer,
                                                           wl_fixed_to_int(position->x),
                                                           wl_fixed_to_int(position->y));
        else if (globals.pointer_warp)
            wp_pointer_warp_v1_warp_pointer(globals.pointer_warp,
                                            surface_,
                                            pointer,
                                            wl_fixed_from_int(position->x),
                                            wl_fixed_from_int(position->y),
                                            state.serial.value());
        else
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::native_handle() const noexcept -> native_handle_type {
        return std::bit_cast<native_handle_type>(&handles_);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_xdg_surface_configure(u32 serial) noexcept -> void {
        auto& globals = wl::get_globals();

        if (pending_state_.resizing) {
            state_.extent = pending_state_.resizing.value();

            if (not has_flag_bit(flags_, window_flag::external_context)) wl::record_callback_result(reallocate_pixel_buffer());

            if (viewport_) {
                const auto extent = as<math::iextent2>(state_.extent);
                wp_viewport_set_destination(viewport_, extent->width, extent->height);
            }

            resized_event(state_.extent);
        } else if (pending_state_.restored)
            restored_event();
        else if (pending_state_.activated)
            activate_event();
        else if (pending_state_.suspended)
            deactivate_event();
        else if (pending_state_.fullscreen)
            state_.fullscreen = true;

        pending_state_ = {};

        xdg_surface_ack_configure(xdg_surface_, serial);

        wl_surface_commit(surface_);
        wl_display_flush(globals.display);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_xdg_surface_close() noexcept -> void {
        window_base::closed_event();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_xdg_top_level_configure(u32 width, u32 height, array_view<const xdg_toplevel_state> states) noexcept
      -> void {
        state_.open = true;

        if (not has_flag_bit(flags_, wsi::window_flag::resizeable)) {
            xdg_toplevel_set_min_size(xdg_top_level_, as<i32>(width), as<i32>(height));
            xdg_toplevel_set_max_size(xdg_top_level_, as<i32>(width), as<i32>(height));
        }

        for (const auto& state : states) {
            switch (state) {
                case XDG_TOPLEVEL_STATE_ACTIVATED:
                    if (state_.minimized) pending_state_.restored = true;
                    else
                        pending_state_.activated = true;
                    break;
                case XDG_TOPLEVEL_STATE_SUSPENDED: pending_state_.suspended = true; break;
                case XDG_TOPLEVEL_STATE_FULLSCREEN: pending_state_.fullscreen = true; break;
                case XDG_TOPLEVEL_STATE_RESIZING: pending_state_.resizing = { width, height }; break;
                default: break;
            }
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_surface_enter(wl_surface*, wl_output* output) noexcept -> void {
        current_output_ = output;

        const auto& monitor = wl::get_monitor(wl::get_globals(), output);
        if (as<f32>(monitor.scale_factor) != state_.dpi) {
            state_.dpi = as<f32>(monitor.scale_factor);
            if (not has_flag_bit(flags_, window_flag::external_context)) wl::record_callback_result(reallocate_pixel_buffer());
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_keyboard_key(wsi::key key, char character, bool down) noexcept -> void {
        if (down) key_down_event(global_keyboard_id, key, character);
        else
            key_up_event(global_keyboard_id, key, character);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_pointer_enter(wl_pointer* pointer, wl::pointer_state& state) noexcept -> void {
        if (has_flag_bit(state.flags, wl::pointer_state::flag::hidden)) hide_mouse(true, pointer, state);

        // mouse_entered_event(global_mouse_id);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_pointer_leave() noexcept -> void {
        // mouse_exited_event(global_mouse_id);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_pointer_motion(wl_fixed_t surface_x, wl_fixed_t surface_y) noexcept -> void {
        mouse_moved_event(global_mouse_id, math::ivec2 { wl_fixed_to_int(surface_x), wl_fixed_to_int(surface_y) });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_pointer_button(u32 button, u32 bstate, wl_fixed_t x, wl_fixed_t y) noexcept -> void {
        const auto down = !!bstate;

        const auto _x = wl_fixed_to_int(x);
        const auto _y = wl_fixed_to_int(y);

        const auto _button = [](auto button) static noexcept {
            switch (button) {
                case BTN_LEFT: return mouse_button::left;
                case BTN_RIGHT: return mouse_button::right;
                case BTN_MIDDLE: return mouse_button::middle;
                case BTN_FORWARD: return mouse_button::button_1;
                case BTN_BACK: return mouse_button::button_2;
                default: break;
            }

            std::unreachable();
        }(button);

        if (down) mouse_button_down_event(global_mouse_id, _button, math::ivec2 { _x, _y });
        else
            mouse_button_up_event(global_mouse_id, _button, math::ivec2 { _x, _y });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::reallocate_pixel_buffer() noexcept -> core::system_result<void> {
        auto& globals = wl::get_globals();
        if (not globals.shm) return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };

        const auto& extent = state_.extent;
        const auto  width  = extent->width.value();
        const auto  height = extent->height.value();
        const auto  stride = as<usize>(width * sizeof(u32));
        if (not stride or not height or stride > std::numeric_limits<i32>::max() / height)
            return std::unexpected { core::error_code::from_stderrc(std::errc::invalid_argument) };
        const auto size = stride * height;

        const auto ext = as<math::iextent2>(extent);
        {
            TryTo(buffer, shm_buffer::create(size, std::format("StormKit::{}::PixelBuffer", state_.title)));
            auto pool = wl::shm_pool::create(globals.shm,
                                             unchecked_narrow<i32>(std::bit_cast<uptr>(buffer.native_handle())),
                                             unchecked_narrow<i32>(size));
            if (not pool) return std::unexpected { core::error_code::from_errno() };
            auto pixel = wl::Buffer::take(wl_shm_pool_create_buffer(pool,
                                                                       0,
                                                                       ext->width,
                                                                       ext->height,
                                                                       unchecked_narrow<i32>(stride),
                                                                       WL_SHM_FORMAT_XRGB8888));

            if (not pixel) return std::unexpected { core::error_code::from_errno() };
            pixel_buffer_.reset(pixel.release());
            shm_pool_.reset(pool.release());
            shm_buffer_.emplace(std::move(buffer));
        }

        if (viewport_) {
            wp_viewport_set_source(viewport_,
                                   wl_fixed_from_int(0),
                                   wl_fixed_from_int(0),
                                   wl_fixed_from_int(ext->width),
                                   wl_fixed_from_int(ext->height));
        }

        wl_surface_commit(surface_);
        wl_surface_attach(surface_, pixel_buffer_, 0, 0);
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::hide_mouse(bool hidden, wl_pointer* pointer, wl::pointer_state& state) noexcept -> void {
        if (not state_.open or not state.serial) return;

        if (hidden) {
            state.cursor.name = "";
            wl_pointer_set_cursor(pointer, state.serial.value(), state.cursor.surface, 0, 0);

            state.flags |= wl::pointer_state::flag::hidden;
        } else {
            state.cursor.name = "left_ptr";
            if (state.cursor.shape_device) {
                wp_cursor_shape_device_v1_set_shape(state.cursor.shape_device, state.serial.value(), 1);
            } else
                set_cursor(state.cursor.name, pointer, state);

            state.flags &= ~wl::pointer_state::flag::hidden;
        }

        auto& globals = wl::get_globals();
        wl_display_flush(globals.display);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_cursor(string_view name, wl_pointer* pointer, wl::pointer_state& state) noexcept -> void {
        auto& globals = wl::get_globals();

        auto cursor_theme = globals.cursor_theme.handle();
        if (globals.cursor_theme_high_dpi) cursor_theme = globals.cursor_theme_high_dpi.handle();

        if (not cursor_theme) return;
        auto cursor = wl_cursor_theme_get_cursor(cursor_theme, stdr::data(name));
        if (not cursor or not cursor->image_count) return;

        const auto cursor_image = cursor->images[0];

        auto cursor_buffer = wl_cursor_image_get_buffer(cursor_image);

        wl_pointer_set_cursor(pointer,
                              state.serial.value(),
                              state.cursor.surface,
                              as<i32>(cursor_image->hotspot_x / m_scale),
                              as<i32>(cursor_image->hotspot_y / m_scale));

        wl_surface_set_buffer_scale(state.cursor.surface, m_scale);
        wl_surface_attach(state.cursor.surface, cursor_buffer, 0, 0);
        wl_surface_damage(surface_, 0, 0, as<i32>(cursor_image->width), as<i32>(cursor_image->height));
        wl_surface_commit(state.cursor.surface);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_key_repeat() noexcept -> void {
        auto& globals = wl::get_globals();

        for (auto& [keyboard, state] : globals.keyboards) {
            if (state.focused_window != this or not state.repeat.enabled) continue;

            auto repeats = u64 { 0u };
            if (read(state.repeat.timer_fd, &repeats, sizeof(repeats)) == sizeof(repeats))
                for (auto _ : range(repeats)) key_down_event(global_keyboard_id, state.repeat.key, state.repeat.c);
        }
    }

    namespace wl {
        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_surface_close_handler(void* data, ::xdg_surface*, u32) noexcept -> void {
            auto& window = *reinterpret_cast<wayland::window*>(data);
            window.handle_xdg_surface_close();
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_surface_configure_handler(void* data, ::xdg_surface*, u32 serial) noexcept -> void {
            auto& window = *reinterpret_cast<wayland::window*>(data);
            window.handle_xdg_surface_configure(serial);
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_top_level_configure_bounds_handler(void*, ::xdg_toplevel*, i32, i32) noexcept -> void {
            // nothing
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_top_level_configure_handler(void* data, ::xdg_toplevel*, i32 width, i32 height, wl_array* state) noexcept
          -> void {
            auto& window = *reinterpret_cast<wayland::window*>(data);
            window.handle_xdg_top_level_configure(as<u32>(width),
                                                  as<u32>(height),
                                                  { std::bit_cast<const xdg_toplevel_state*>(state->data), state->size / sizeof(xdg_toplevel_state) });
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_top_level_close_handler(void*, ::xdg_toplevel*) noexcept -> void {
            // nothing
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto xdg_top_level_decoration_configure_handler(void*, ::zxdg_toplevel_decoration_v1*, u32) noexcept -> void {
            // nothing
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto surface_enter_handler(void* data, wl_surface* surface, wl_output* output) noexcept -> void {
            auto* window = reinterpret_cast<wayland::window*>(data);
            window->handle_surface_enter(surface, output);
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto surface_leave_handler(void*, wl_surface*, wl_output*) noexcept -> void {
            // nothing
        }
    } // namespace wl
} // namespace stormkit::wsi::linux::wayland
