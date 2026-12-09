// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <xkbcommon/xkbcommon.h>

#include <xcb/xcb.h>
#include <xcb/xcb_image.h>
#include <xcb/xcb_keysyms.h>
STORMKIT_PUSH_WARNINGS
#pragma GCC diagnostic ignored "-Wkeyword-macro"
#define explicit _explicit
#include <xcb/xkb.h>
#undef explicit
STORMKIT_POP_WARNINGS

export module stormkit.wsi:linux.x11.window;

import std;

import stormkit.core;
import stormkit.wsi;

import :common.window_base;

import :linux.common.xkb;

import :linux.x11.context;
import :linux.x11.xcb;
import :linux.x11.utils;

namespace stdr  = std::ranges;
namespace stdfs = std::filesystem;

export namespace stormkit::wsi::linux::x11 {
    namespace xcb {
        template<auto Destructor>
        inline constexpr auto xcb_deleter = [](auto val) {
            auto& globals = get_globals();

            Destructor(globals.connection, val);
        };
        using window
          = raii_capsule<xcb_window_t, xcb_generate_id, xcb_deleter<xcb_destroy_window>, struct window_tag, XCB_WINDOW_NONE>;
        using color_map
          = raii_capsule<xcb_colormap_t, xcb_generate_id, xcb_deleter<xcb_free_colormap>, struct color_map_tag, XCB_NONE>;
        using graphics_context
          = raii_capsule<xcb_gcontext_t, xcb_generate_id, xcb_deleter<xcb_free_gc>, struct graphics_context_tag, XCB_NONE>;
        using image  = raii_capsule<xcb_image_t*, xcb_image_create_native, xcb_image_destroy, struct image_tag, nullptr>;
        using pixmap = raii_capsule<xcb_pixmap_t, xcb_generate_id, xcb_deleter<xcb_free_pixmap>, struct pixmap_tag, XCB_NONE>;
    } // namespace xcb

    class window: public stormkit::wsi::common::window_base {
      public:
        struct handles {
            xcb_connection_t*  connection;
            xcb_window_t       window;
            xcb_key_symbols_t* key_symbols;
            xkb_state*         state;
        };

        window() noexcept;
        ~window() noexcept;

        window(const window&) noexcept                    = delete;
        auto operator=(const window&) noexcept -> window& = delete;

        window(window&&) noexcept;
        auto operator=(window&&) noexcept -> window&;

        auto open(string title, const math::uextent2& size, window_flag flags) noexcept -> core::system_result<void>;
        auto close() noexcept -> void;

        auto handle_events() noexcept -> core::system_result<void>;

        auto clear(const ucolor_rgb& color) noexcept -> core::system_result<void>;
        auto fill_framebuffer(array_view<const ucolor_rgb> colors) noexcept -> core::system_result<void>;

        auto set_title(string title) noexcept -> void;
        [[nodiscard]]
        auto set_icon(const stdfs::path& path) noexcept -> core::system_result<void>;
        [[nodiscard]]
        auto set_icon(u16 resource_id) noexcept -> core::system_result<void>;
        auto set_extent(const math::uextent2& extent) noexcept -> void;
        auto set_fullscreen(bool fullscreen) noexcept -> core::system_result<void>;

        auto confine_mouse(bool confined, u8 mouse_id) noexcept -> core::system_result<void>;
        [[nodiscard]]
        auto is_mouse_confined(u8 mouse_id) const noexcept -> bool;

        auto lock_mouse(bool locked, u8 mouse_id) noexcept -> core::system_result<void>;
        [[nodiscard]]
        auto is_mouse_locked(u8 mouse_id) const noexcept -> bool;

        auto hide_mouse(bool hidden, u8 mouse_id) noexcept -> void;
        [[nodiscard]]
        auto is_mouse_hidden(u8 mouse_id) const noexcept -> bool;

        auto set_relative_mouse(bool enabled, u8 mouse_id) noexcept -> core::system_result<void>;
        [[nodiscard]]
        auto is_mouse_relative(u8 mouse_id) const noexcept -> bool;

        auto set_key_repeat(bool enabled, u8 keyboard_id) noexcept -> void;
        [[nodiscard]]
        auto is_key_repeat_enabled(u8 keyboard_id) const noexcept -> bool;

        auto show_virtual_keyboard(bool visible) noexcept -> core::system_result<void>;
        [[nodiscard]]
        auto is_virtual_keyboard_visible() const noexcept -> bool;

        auto set_mouse_position(const math::ivec2& position, u8 mouse_id) noexcept -> core::system_result<void>;

        [[nodiscard]]
        auto native_handle() const noexcept -> native_handle_type;

      private:
        auto process_events(xcb_generic_event_t* xevent) -> core::system_result<void>;
        auto update_keymap() -> core::system_result<void>;

        auto handle_key_event(xcb_keycode_t keycode, bool up) noexcept -> void;

        auto update_framebuffer(const math::uextent2& extent) noexcept -> core::system_result<void>;

        int m_xi_opcode = 0;

        handles handles_ {};

        xcb::window           window_       = xcb::window::empty();
        xcb::color_map        color_map_    = xcb::color_map::empty();
        xcb::graphics_context graphics_ctx_ = xcb::graphics_context::empty();
        xcb::image            image_        = xcb::image::empty();
        array_view<u32>       framebuffer_;
        xcb::pixmap           pixmap_      = xcb::pixmap::empty();
        xcb::key_symbols      key_symbols_ = xcb::key_symbols::empty();
        common::xkb::keymap   keymap_      = common::xkb::keymap::empty();
        common::xkb::state    xkb_state_   = common::xkb::state::empty();
        common::xkb::mods     mods_;
        f32                   dpi_ = 1.f;
    };
} // namespace stormkit::wsi::linux::x11

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::wsi::linux::x11 {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline window::window() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline window::window(window&&) noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto window::operator=(window&&) noexcept -> window& = default;

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto window::is_mouse_confined(u8) const noexcept -> bool {
        return mouse_states_[global_mouse_id].confined;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto window::is_mouse_locked(u8) const noexcept -> bool {
        return mouse_states_[global_mouse_id].locked;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    inline auto window::is_mouse_hidden(u8) const noexcept -> bool {
        return mouse_states_[global_mouse_id].hidden;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    inline auto window::is_mouse_relative(u8) const noexcept -> bool {
        return mouse_states_[global_mouse_id].relative;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    inline auto window::is_key_repeat_enabled(u8) const noexcept -> bool {
        return keyboard_states_[global_keyboard_id].key_repeat;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    inline auto window::is_virtual_keyboard_visible() const noexcept -> bool {
        return false;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    inline auto window::native_handle() const noexcept -> native_handle_type {
        return std::bit_cast<native_handle_type>(&handles_);
    }
} // namespace stormkit::wsi::linux::x11
