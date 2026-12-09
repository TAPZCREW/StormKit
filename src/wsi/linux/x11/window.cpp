// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/try_expected.hpp>

extern "C" {
#include <xkbcommon/xkbcommon-x11.h>
#include <xkbcommon/xkbcommon.h>

#include <xcb/xcb.h>
#include <xcb/xcb_icccm.h>
#include <xcb/xcb_image.h>
#include <xcb/xcb_keysyms.h>
#include <xcb/xfixes.h>
#include <xcb/xinput.h>

    STORMKIT_PUSH_WARNINGS
#pragma GCC diagnostic ignored "-Wkeyword-macro"
#define explicit _explicit
#include <xcb/xkb.h>
#undef explicit
    STORMKIT_POP_WARNINGS
}

module stormkit.wsi;

import std;

import stormkit.core;

import :linux.common.xkb;

import :linux.x11.window;
import :linux.x11.context;
import :linux.x11.xcb;
import :linux.x11.utils;

namespace stdr  = std::ranges;
namespace stdv  = std::views;
namespace stdfs = std::filesystem;

namespace stormkit::wsi::linux::x11 {
    namespace {
        [[maybe_unused]]
        constexpr auto WM_CLASS                = string_view("WM_CLASS");
        constexpr auto WM_HINTS_STR            = string_view("_MOTIF_WM_HINTS");
        constexpr auto WM_PROTOCOLS            = string_view("WM_PROTOCOLS");
        constexpr auto WM_DELETE_WINDOW        = string_view("WM_DELETE_WINDOW");
        constexpr auto WM_STATE_STR            = string_view("_NET_WM_STATE");
        constexpr auto WM_STATE_FULLSCREEN_STR = string_view("_NET_WM_STATE_FULLSCREEN");
        constexpr auto WM_STATE_HIDDEN_STR     = string_view("_NET_WM_STATE_HIDDEN");

        constexpr auto MWM_HINTS_FUNCTIONS   = 1 << 0;
        constexpr auto MWM_HINTS_DECORATIONS = 1 << 1;

        constexpr auto MWM_DECOR_BORDER = 1 << 1;
        constexpr auto MWM_DECOR_RESIZE = 1 << 2;
        constexpr auto MWM_DECOR_TITLE  = 1 << 3;
        constexpr auto MWM_DECOR_MENU   = 1 << 4;
        [[maybe_unused]]
        constexpr auto MWM_DECOR_MINIMIZE = 1 << 5;
        [[maybe_unused]]
        constexpr auto MWM_DECOR_MAXIMIZE = 1 << 6;

        constexpr auto MWM_FUNC_RESIZE = 1 << 1;
        constexpr auto MWM_FUNC_MOVE   = 1 << 2;
        [[maybe_unused]]
        constexpr auto MWM_FUNC_MINIMIZE = 1 << 3;
        constexpr auto MWM_FUNC_MAXIMIZE = 1 << 4;
        constexpr auto MWM_FUNC_CLOSE    = 1 << 5;

        constexpr auto _NET_WM_STATE_REMOVE = 0; // remove/unset property
        constexpr auto _NET_WM_STATE_ADD    = 1; // add/set property
        [[maybe_unused]]
        constexpr auto _NET_WM_STATE_TOGGLE = 2; // toggle property

        constexpr auto MOUSE_RAW_EVENTS = u32 {
            XCB_INPUT_XI_EVENT_MASK_RAW_BUTTON_PRESS
            | XCB_INPUT_XI_EVENT_MASK_RAW_BUTTON_RELEASE
            | XCB_INPUT_XI_EVENT_MASK_RAW_MOTION
        };
        constexpr auto KEYBOARD_RAW_EVENTS = u32 {
            XCB_INPUT_XI_EVENT_MASK_RAW_KEY_PRESS | XCB_INPUT_XI_EVENT_MASK_RAW_KEY_RELEASE
        };
        constexpr auto KEYBOARD_EVENTS = u32 { XCB_INPUT_XI_EVENT_MASK_KEY_PRESS | XCB_INPUT_XI_EVENT_MASK_KEY_RELEASE };

        constexpr auto XINPUT_MASK_MODIFIERS = u32 { XCB_INPUT_MODIFIER_MASK_ANY };

        constexpr const auto
          EVENTS = XCB_EVENT_MASK_FOCUS_CHANGE
                   | XCB_EVENT_MASK_BUTTON_PRESS
                   | XCB_EVENT_MASK_BUTTON_RELEASE
                   | XCB_EVENT_MASK_BUTTON_MOTION
                   | XCB_EVENT_MASK_POINTER_MOTION
                   | XCB_EVENT_MASK_KEY_PRESS
                   | XCB_EVENT_MASK_KEY_RELEASE
                   | XCB_EVENT_MASK_STRUCTURE_NOTIFY
                   | XCB_EVENT_MASK_ENTER_WINDOW
                   | XCB_EVENT_MASK_LEAVE_WINDOW
                   | XCB_EVENT_MASK_VISIBILITY_CHANGE
                   | XCB_EVENT_MASK_PROPERTY_CHANGE
                   | XCB_EVENT_MASK_EXPOSURE;

        constexpr auto REQUIRED_MAP_PARTS = u16 {
            XCB_XKB_MAP_PART_KEY_TYPES
            | XCB_XKB_MAP_PART_KEY_SYMS
            | XCB_XKB_MAP_PART_MODIFIER_MAP
            | XCB_XKB_MAP_PART_EXPLICIT_COMPONENTS
            | XCB_XKB_MAP_PART_KEY_ACTIONS
            | XCB_XKB_MAP_PART_KEY_BEHAVIORS
            | XCB_XKB_MAP_PART_VIRTUAL_MODS
            | XCB_XKB_MAP_PART_VIRTUAL_MOD_MAP
        };

        constexpr auto REQUIRED_EVENTS = u16 {
            XCB_XKB_EVENT_TYPE_NEW_KEYBOARD_NOTIFY | XCB_XKB_EVENT_TYPE_MAP_NOTIFY | XCB_XKB_EVENT_TYPE_STATE_NOTIFY
        };

    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_PURE STORMKIT_FORCE_INLINE
    inline auto is_ext_event(xcb_generic_event_t* event, int opcode) noexcept -> bool {
        return std::bit_cast<xcb_ge_generic_event_t*>(event)->extension == opcode;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    window::~window() noexcept {
        if (window_) {
            close();
            xcb_flush(xcb::get_globals().connection);
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::open(string title, const math::uextent2& extent, window_flag flags) noexcept -> core::system_result<void> {
        Try(xcb::init());
        if (window_) return std::unexpected { core::error_code::from_stderrc(std::errc::device_or_resource_busy) };
        const auto  rollback   = core::at_scope_exit_do([this] noexcept {
            if (not state_.open) close();
        });
        const auto& connection = xcb::get_globals().connection;

        const auto screen = xcb_setup_roots_iterator(xcb_get_setup(connection)).data;
        if (not screen) return std::unexpected { core::error_code::from_stderrc(std::errc::no_such_device) };
        const auto window_id = xcb_generate_id(connection);

        // dpi_ = xcb::get_xft_value<f32>("Xft.dpi").value_or(96.f) / 96.f;

        const auto [width, height] = extent;
        if (width > std::numeric_limits<u16>::max() or height > std::numeric_limits<u16>::max())
            return std::unexpected { core::error_code::from_stderrc(std::errc::value_too_large) };
        {
            const auto color_map = xcb_generate_id(connection);
            Try(xcb::check_request(connection,
                                   xcb_create_colormap_checked(connection,
                                                               XCB_COLORMAP_ALLOC_NONE,
                                                               color_map,
                                                               screen->root,
                                                               screen->root_visual)));
            color_map_.reset(color_map);
            const auto value_list = array<u32, 3> { screen->white_pixel, EVENTS, color_map_ };

            const auto cookie = xcb_create_window_checked(connection,
                                                          screen->root_depth,
                                                          window_id,
                                                          screen->root,
                                                          0,
                                                          0,
                                                          unchecked_narrow<u16>(width),
                                                          unchecked_narrow<u16>(height),
                                                          1,
                                                          XCB_WINDOW_CLASS_INPUT_OUTPUT,
                                                          screen->root_visual,
                                                          XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK | XCB_CW_COLORMAP,
                                                          stdr::data(value_list));

            Try(xcb::check_request(connection, cookie));
            window_.reset(window_id);
        }
        state_.extent = extent;

        // init key_symbol map, this is needed to extract the keysymbol from event
        key_symbols_ = xcb::key_symbols::create(connection);
        if (not key_symbols_) return std::unexpected { core::error_code::from_stderrc(std::errc::not_enough_memory) };

        auto xkb_ext_reply = xcb_get_extension_data(connection, &xcb_xkb_id);
        if (not xkb_ext_reply or not xkb_ext_reply->present)
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        {
            static constexpr auto major_version = XCB_XKB_MAJOR_VERSION;
            static constexpr auto minor_version = XCB_XKB_MINOR_VERSION;

            using xcb_reply   = raii_capsule<xcb_xkb_use_extension_reply_t*,
                                             xcb_xkb_use_extension_reply,
                                             std::free,
                                             struct reply_tag>;
            const auto cookie = xcb_xkb_use_extension(connection, major_version, minor_version);
            auto       error  = xcb::generic_error::empty();
            const auto reply  = xcb_reply::create(connection, cookie, &error.handle());
            Try(xcb::check_reply(connection, reply.handle(), error));
            if (not reply.handle()->supported)
                return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        auto xfixes_ext_reply = xcb_get_extension_data(connection, &xcb_xfixes_id);
        if (not xfixes_ext_reply or not xfixes_ext_reply->present)
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        {
            using xcb_reply = raii_capsule<xcb_xfixes_query_version_reply_t*,
                                           xcb_xfixes_query_version_reply,
                                           std::free,
                                           struct reply_tag>;

            const auto cookie = xcb_xfixes_query_version(connection, 4, 0);
            auto       error  = xcb::generic_error::empty();
            const auto reply  = xcb_reply::create(connection, cookie, &error.handle());
            Try(xcb::check_reply(connection, reply.handle(), error));
        }

        auto xcb_input_ext_reply = xcb_get_extension_data(connection, &xcb_input_id);
        if (not xcb_input_ext_reply or not xcb_input_ext_reply->present)
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        {
            using xcb_reply = raii_capsule<xcb_input_xi_query_version_reply_t*,
                                           xcb_input_xi_query_version_reply,
                                           std::free,
                                           struct reply_tag>;

            const auto cookie = xcb_input_xi_query_version(connection, 2, XCB_INPUT_MINOR_VERSION);
            auto       error  = xcb::generic_error::empty();
            const auto reply  = xcb_reply::create(connection, cookie, &error.handle());
            Try(xcb::check_reply(connection, reply.handle(), error));

            m_xi_opcode = xcb_input_ext_reply->major_opcode;
        }

        Try(update_keymap());

        // XKB events are reported to all interested clients without regard
        // to the current keyboard input focus or grab state
        Try(xcb::check_request(connection,
                               xcb_xkb_select_events_checked(connection,
                                                             XCB_XKB_ID_USE_CORE_KBD,
                                                             REQUIRED_EVENTS,
                                                             0,
                                                             REQUIRED_EVENTS,
                                                             REQUIRED_MAP_PARTS,
                                                             REQUIRED_MAP_PARTS,
                                                             nullptr)));

        const auto grab_cookie = xcb_input_xi_passive_grab_device(
          connection,
          XCB_CURRENT_TIME,
          window_,
          XCB_CURSOR_NONE,
          0,
          XCB_INPUT_DEVICE_ALL,
          1,
          1,
          XCB_INPUT_GRAB_TYPE_KEYCODE,
          XCB_INPUT_GRAB_MODE_22_ASYNC,
          XCB_INPUT_GRAB_MODE_22_ASYNC,
          XCB_INPUT_GRAB_OWNER_NO_OWNER,
          &KEYBOARD_EVENTS,
          &XINPUT_MASK_MODIFIERS);
        using grab_reply      = raii_capsule<xcb_input_xi_passive_grab_device_reply_t*,
                                             xcb_input_xi_passive_grab_device_reply,
                                             std::free,
                                             struct grab_tag>;
        auto       grab_error = xcb::generic_error::empty();
        const auto grab       = grab_reply::create(connection, grab_cookie, &grab_error.handle());
        Try(xcb::check_reply(connection, grab.handle(), grab_error));
        if (grab.handle()->num_modifiers != 0)
            return std::unexpected { core::error_code::from_stderrc(std::errc::device_or_resource_busy) };

        Try(xcb::check_request(connection,
                               xcb_change_property_checked(connection,
                                                           XCB_PROP_MODE_REPLACE,
                                                           window_,
                                                           XCB_ATOM_WM_NAME,
                                                           XCB_ATOM_STRING,
                                                           8,
                                                           as<u32>(title.size()),
                                                           title.c_str())));

        struct {
            uint32_t flags       = 0;
            uint32_t functions   = 0;
            uint32_t decorations = 0;
            int32_t  input_mode  = 0;
            uint32_t state       = 0;
        } window_hints;

        window_hints.flags = MWM_HINTS_FUNCTIONS | MWM_HINTS_DECORATIONS;

        if (not has_flag_bit(flags, window_flag::borderless)) {
            window_hints.decorations |= MWM_DECOR_BORDER | MWM_DECOR_TITLE | MWM_DECOR_MENU;
            window_hints.functions |= MWM_FUNC_MOVE | MWM_FUNC_CLOSE;
        }

        if (has_flag_bit(flags, window_flag::resizeable)) {
            window_hints.decorations |= MWM_DECOR_RESIZE | MWM_DECOR_MAXIMIZE;
            window_hints.functions |= MWM_FUNC_RESIZE | MWM_FUNC_MAXIMIZE;
        } else {
            auto size_hints = xcb_size_hints_t {};

            xcb_icccm_size_hints_set_min_size(&size_hints, as<i32>(width), as<i32>(height));
            xcb_icccm_size_hints_set_max_size(&size_hints, as<i32>(width), as<i32>(height));

            Try(xcb::check_request(connection, xcb_icccm_set_wm_normal_hints_checked(connection, window_, &size_hints)));
        }

        TryTo(class_atom, xcb::get_atom(WM_CLASS, false));
        constexpr char class_name[] = "StormKit.Window\0StormKit.Window";
        Try(xcb::check_request(connection,
                               xcb_change_property_checked(connection,
                                                           XCB_PROP_MODE_REPLACE,
                                                           window_,
                                                           class_atom,
                                                           XCB_ATOM_STRING,
                                                           8,
                                                           sizeof(class_name),
                                                           class_name)));
        TryTo(hints_atom, xcb::get_atom(WM_HINTS_STR, false));
        Try(xcb::check_request(
          connection,
          xcb_change_property_checked(connection, XCB_PROP_MODE_REPLACE, window_, hints_atom, hints_atom, 32, 5, &window_hints)));
        TryTo(close_atom, xcb::get_atom(WM_DELETE_WINDOW, false));
        TryTo(protocol_atom, xcb::get_atom(WM_PROTOCOLS, false));
        Try(xcb::check_request(connection,
                               xcb_change_property_checked(connection,
                                                           XCB_PROP_MODE_REPLACE,
                                                           window_,
                                                           protocol_atom,
                                                           XCB_ATOM_ATOM,
                                                           32,
                                                           1,
                                                           &close_atom)));
        TryTo(state_atom, xcb::get_atom(WM_STATE_STR, false));
        Try(xcb::check_request(
          connection,
          xcb_change_property_checked(connection, XCB_PROP_MODE_REPLACE, window_, state_atom, XCB_ATOM_ATOM, 32, 0, nullptr)));
        Try(xcb::get_atom(WM_STATE_HIDDEN_STR, false));
        Try(xcb::check_request(connection, xcb_map_window_checked(connection, window_)));

        if (not has_flag_bit(flags, window_flag::external_context)) {
            const auto gc     = xcb_generate_id(connection);
            const auto values = array<u32, 3> { screen->white_pixel, screen->black_pixel, 0_u32 };
            Try(xcb::check_request(connection,
                                   xcb_create_gc_checked(connection,
                                                         gc,
                                                         window_,
                                                         XCB_GC_BACKGROUND | XCB_GC_FOREGROUND | XCB_GC_GRAPHICS_EXPOSURES,
                                                         stdr::data(values))));
            graphics_ctx_.reset(gc);
            Try(update_framebuffer(extent));
        }

        Try(xcb::connection_status(connection));

        state_.title = std::move(title);
        handles_     = { connection, window_, key_symbols_, xkb_state_ };
        state_.open  = true;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::close() noexcept -> void {
        if (window_) xcb_unmap_window(xcb::get_globals().connection, window_);

        image_.reset();
        framebuffer_ = {};
        graphics_ctx_.reset();

        window_.reset();
        color_map_.reset();
        handles_ = {};

        key_symbols_.reset();
        keymap_.reset();
        xkb_state_.reset();
        mods_ = {};

        m_xi_opcode      = 0;
        dpi_             = 1.f;
        keyboard_states_ = {};
        mouse_states_    = {};
        state_           = {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_events() noexcept -> core::system_result<void> {
        using Event = raii_capsule<xcb_generic_event_t*, xcb_poll_for_event, std::free, struct EventTag>;

        auto& globals = xcb::get_globals();

        for (auto xevent = Event::create(globals.connection); xevent; xevent.reset(xcb_poll_for_event(globals.connection))) {
            Try(process_events(xevent));
        }
        Try(xcb::connection_status(globals.connection));

        if (mouse_states_[global_mouse_id].locked) {
            const auto locked_at = as<f32>(mouse_states_[global_mouse_id].locked_at);
            Try(xcb::check_request(globals.connection,
                                   xcb_warp_pointer_checked(globals.connection,
                                                            XCB_NONE,
                                                            window_,
                                                            0,
                                                            0,
                                                            0,
                                                            0,
                                                            as<i16>(locked_at->x),
                                                            as<i16>(locked_at->y))));
        }
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::clear(const ucolor_rgb& color) noexcept -> core::system_result<void> {
        if (not graphics_ctx_) return std::unexpected { core::error_code::from_stderrc(std::errc::operation_not_supported) };
        const auto _color = (255_u32 << 24) | as<u32>(color.r) << 16 | as<u32>(color.g) << 8 | color.b;
        stdr::fill(framebuffer_, _color);

        const auto& connection = xcb::get_globals().connection;
        const auto* image      = image_.handle();
        return xcb::check_request(connection,
                                  xcb_put_image_checked(connection,
                                                        image->format,
                                                        window_,
                                                        graphics_ctx_,
                                                        image->width,
                                                        image->height,
                                                        0,
                                                        0,
                                                        0,
                                                        image->depth,
                                                        image->size,
                                                        image->data));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::fill_framebuffer(array_view<const ucolor_rgb> pixels) noexcept -> core::system_result<void> {
        if (not graphics_ctx_) return std::unexpected { core::error_code::from_stderrc(std::errc::operation_not_supported) };
        const auto count = std::min(stdr::size(pixels), stdr::size(framebuffer_));
        stdr::copy(pixels | stdv::take(count) | stdv::transform([](const auto& col) static noexcept {
                       return (255_u32 << 24) | as<u32>(col.r) << 16 | as<u32>(col.g) << 8 | col.b;
                   }),
                   stdr::begin(framebuffer_));

        const auto& connection = xcb::get_globals().connection;
        const auto* image      = image_.handle();
        return xcb::check_request(connection,
                                  xcb_put_image_checked(connection,
                                                        image->format,
                                                        window_,
                                                        graphics_ctx_,
                                                        image->width,
                                                        image->height,
                                                        0,
                                                        0,
                                                        0,
                                                        image->depth,
                                                        image->size,
                                                        image->data));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_title(string title) noexcept -> void {
        const auto& globals = xcb::get_globals();

        xcb_change_property(globals.connection,
                            XCB_PROP_MODE_REPLACE,
                            window_,
                            XCB_ATOM_WM_NAME,
                            XCB_ATOM_STRING,
                            8,
                            as<u32>(title.length()),
                            title.c_str());

        xcb_flush(globals.connection);

        state_.title = std::move(title);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_extent(const math::uextent2& extent) noexcept -> void {
        auto& globals = xcb::get_globals();

        const auto mask   = XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT;
        const auto width  = as<f32>(extent->width);
        const auto height = as<f32>(extent->height);
        const auto values = array<i32, 2> { as<i32>(width), as<i32>(height) };

        xcb_configure_window(globals.connection, window_, mask, stdr::data(values));

        xcb_flush(globals.connection);

        state_.extent = extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_fullscreen(bool enabled) noexcept -> core::system_result<void> {
        TryTo(fullscreen_atom, xcb::get_atom(WM_STATE_FULLSCREEN_STR, false));
        TryTo(state_atom, xcb::get_atom(WM_STATE_STR, false));
        auto& globals     = xcb::get_globals();
        auto  ev          = xcb_client_message_event_t {};
        ev.response_type  = XCB_CLIENT_MESSAGE;
        ev.type           = state_atom;
        ev.format         = 32;
        ev.window         = window_;
        ev.data.data32[0] = enabled ? _NET_WM_STATE_ADD : _NET_WM_STATE_REMOVE;
        ev.data.data32[1] = fullscreen_atom;
        ev.data.data32[2] = XCB_ATOM_NONE;
        ev.data.data32[3] = 0;
        ev.data.data32[4] = 0;

        Try(xcb::check_request(globals.connection,
                               xcb_send_event_checked(globals.connection,
                                                      1,
                                                      window_,
                                                      XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY,
                                                      std::bit_cast<const char*>(&ev))));

        xcb_flush(globals.connection);
        state_.fullscreen = enabled;

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::confine_mouse(bool confined, u8) noexcept -> core::system_result<void> {
        auto& globals = xcb::get_globals();

        if (confined) {
            auto cookie      = xcb_grab_pointer(globals.connection,
                                                1,
                                                window_,
                                                XCB_EVENT_MASK_BUTTON_PRESS
                                                  | XCB_EVENT_MASK_BUTTON_RELEASE
                                                  | XCB_EVENT_MASK_BUTTON_MOTION
                                                  | XCB_EVENT_MASK_POINTER_MOTION,
                                                XCB_GRAB_MODE_ASYNC,
                                                XCB_GRAB_MODE_ASYNC,
                                                window_,
                                                XCB_NONE,
                                                XCB_CURRENT_TIME);
            auto error       = xcb::generic_error::empty();
            using grab_reply = raii_capsule<xcb_grab_pointer_reply_t*, xcb_grab_pointer_reply, std::free, struct grab_tag>;
            const auto reply = grab_reply::create(globals.connection, cookie, &error.handle());
            Try(xcb::check_reply(globals.connection, reply.handle(), error));
            if (reply.handle()->status != XCB_GRAB_STATUS_SUCCESS)
                return std::unexpected { core::error_code::from_stderrc(std::errc::device_or_resource_busy) };
        } else {
            Try(xcb::check_request(globals.connection, xcb_ungrab_pointer_checked(globals.connection, XCB_CURRENT_TIME)));
        }

        xcb_flush(globals.connection);

        mouse_states_[global_mouse_id].confined = confined;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::lock_mouse(bool locked, u8) noexcept -> core::system_result<void> {
        auto& globals = xcb::get_globals();

        if (locked) {
            const auto locked_at = as<f32>(mouse_states_[global_mouse_id].last_position);
            Try(xcb::check_request(globals.connection,
                                   xcb_warp_pointer_checked(globals.connection,
                                                            XCB_NONE,
                                                            window_,
                                                            0,
                                                            0,
                                                            0,
                                                            0,
                                                            as<i16>(locked_at->x),
                                                            as<i16>(locked_at->y))));
            mouse_states_[global_mouse_id].locked_at = mouse_states_[global_mouse_id].last_position;
        }

        xcb_flush(globals.connection);
        mouse_states_[global_mouse_id].locked = locked;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::hide_mouse(bool hidden, u8) noexcept -> void {
        auto& globals = xcb::get_globals();

        if (hidden) xcb_xfixes_hide_cursor(globals.connection, window_);
        else
            xcb_xfixes_show_cursor(globals.connection, window_);

        xcb_flush(globals.connection);

        mouse_states_[global_mouse_id].hidden = hidden;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_relative_mouse(bool relative, u8) noexcept -> core::system_result<void> {
        mouse_states_[global_mouse_id].relative = relative;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::set_key_repeat(bool enabled, u8) noexcept -> void {
        auto& globals = xcb::get_globals();

        const auto MASK = ((enabled) ? KEYBOARD_EVENTS : KEYBOARD_RAW_EVENTS) | MOUSE_RAW_EVENTS;

        xcb_input_xi_passive_grab_device(globals.connection,
                                         XCB_CURRENT_TIME,
                                         window_,
                                         XCB_CURSOR_NONE,
                                         0,
                                         XCB_INPUT_DEVICE_ALL,
                                         1,
                                         1,
                                         XCB_INPUT_GRAB_TYPE_KEYCODE,
                                         XCB_INPUT_GRAB_MODE_22_ASYNC,
                                         XCB_INPUT_GRAB_MODE_22_ASYNC,
                                         XCB_INPUT_GRAB_OWNER_NO_OWNER,
                                         &MASK,
                                         &XINPUT_MASK_MODIFIERS);

        xcb_flush(globals.connection);

        keyboard_states_[global_keyboard_id].key_repeat = enabled;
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
    auto window::set_mouse_position(const math::ivec2& position, u8) noexcept -> core::system_result<void> {
        auto& globals = xcb::get_globals();

        const auto _position = as<f32>(position);
        xcb_warp_pointer(globals.connection, XCB_NONE, window_, 0, 0, 0, 0, as<i16>(_position->x), as<i16>(_position->y));

        xcb_flush(globals.connection);
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::process_events(xcb_generic_event_t* event) -> core::system_result<void> {
        if (not event) return {};

        auto*      xevent        = event;
        const auto response_type = xevent->response_type & ~0x80;

        switch (response_type) {
            case 0: return std::unexpected { xcb::protocol_error(*std::bit_cast<xcb_generic_error_t*>(event)) };
            case XCB_KEY_PRESS: {
                auto kevent = std::bit_cast<xcb_key_press_event_t*>(xevent);
                handle_key_event(kevent->detail, true);
            } break;
            case XCB_KEY_RELEASE: {
                auto kevent = std::bit_cast<xcb_key_release_event_t*>(xevent);
                handle_key_event(kevent->detail, false);
            } break;
            case XCB_MOTION_NOTIFY: {
                auto mouse_event = std::bit_cast<xcb_motion_notify_event_t*>(xevent);

                const auto x = unchecked_narrow<u32>(mouse_event->event_x);
                const auto y = unchecked_narrow<u32>(mouse_event->event_y);

                if (mouse_states_[global_mouse_id].locked)
                    if (x == mouse_states_[global_mouse_id].locked_at->x and y == mouse_states_[global_mouse_id].locked_at->y)
                        break;

                if (mouse_states_[global_mouse_id].relative) {
                    const auto dx = x - mouse_states_[global_mouse_id].last_position->x;
                    const auto dy = y - mouse_states_[global_mouse_id].last_position->y;

                    mouse_moved_event(global_mouse_id, math::ivec2 { as<i32>(dx), as<i32>(dy) });
                } else
                    mouse_moved_event(global_mouse_id, math::ivec2 { as<i32>(x), as<i32>(y) });

                mouse_states_[global_mouse_id].last_position->x = x;
                mouse_states_[global_mouse_id].last_position->y = y;

            } break;
            case XCB_BUTTON_PRESS: {
                auto button_event = std::bit_cast<xcb_button_press_event_t*>(xevent);

                auto button = button_event->detail;
                mouse_button_down_event(global_mouse_id,
                                        x11_button_to_stormkit(button),
                                        math::ivec2 { as<i32>(button_event->event_x), as<i32>(button_event->event_y) });
            } break;
            case XCB_BUTTON_RELEASE: {
                auto button_event = std::bit_cast<xcb_button_press_event_t*>(xevent);

                auto button = button_event->detail;
                mouse_button_up_event(global_mouse_id,
                                      x11_button_to_stormkit(button),
                                      math::ivec2 { as<i32>(button_event->event_x), as<i32>(button_event->event_y) });
            } break;
            case XCB_CONFIGURE_NOTIFY: {
                auto configure_event = std::bit_cast<xcb_configure_notify_event_t*>(xevent);

                if (configure_event->width != state_.extent->width
                    or configure_event->height != state_.extent->height
                    or (image_
                        and (image_.handle()->width != configure_event->width
                             or image_.handle()->height != configure_event->height))) {
                    const auto extent = math::uextent2 { as<u32>(configure_event->width), as<u32>(configure_event->height) };

                    if (graphics_ctx_) { Try(update_framebuffer(extent)); }
                    state_.extent = extent;

                    resized_event(state_.extent);
                }
            } break;
            case XCB_CLIENT_MESSAGE: {
                auto client_message_event = std::bit_cast<xcb_client_message_event_t*>(xevent);

                TryTo(atom, xcb::get_atom(WM_DELETE_WINDOW, false));
                if (client_message_event->data.data32[0] == atom) closed_event();
            } break;
            case XCB_MAPPING_NOTIFY: {
                auto mapping_notify_event = std::bit_cast<xcb_mapping_notify_event_t*>(xevent);

                if (mapping_notify_event->request != XCB_MAPPING_POINTER) {
                    xcb_refresh_keyboard_mapping(key_symbols_, mapping_notify_event);
                    Try(update_keymap());
                }
                break;
            } break;
            case XCB_PROPERTY_NOTIFY: {
                auto property_notify_event = std::bit_cast<xcb_property_notify_event_t*>(xevent);
                TryTo(state_atom, xcb::get_atom(WM_STATE_STR, false));
                if (state_atom != property_notify_event->atom) break;
                auto&      connection = xcb::get_globals().connection;
                const auto cookie     = xcb_get_property(connection, false, window_, state_atom, XCB_ATOM_ATOM, 0, 32);
                using property_reply  = raii_capsule<xcb_get_property_reply_t*,
                                                     xcb_get_property_reply,
                                                     std::free,
                                                     struct property_tag>;
                auto       error      = xcb::generic_error::empty();
                const auto reply      = property_reply::create(connection, cookie, &error.handle());
                Try(xcb::check_reply(connection, reply.handle(), error));
                TryTo(hidden_atom, xcb::get_atom(WM_STATE_HIDDEN_STR, false));
                if (reply.handle()->format == 32
                    and xcb_get_property_value_length(reply) >= sizeof(xcb_atom_t)
                    and *static_cast<xcb_atom_t*>(xcb_get_property_value(reply)) == hidden_atom)
                    minimized_event();
            } break;
            case XCB_GE_GENERIC: {
                if (is_ext_event(xevent, m_xi_opcode)) {
                    auto xievent = std::bit_cast<xcb_ge_generic_event_t*>(xevent);
                    switch (xievent->event_type) {
                        case XCB_INPUT_KEY_PRESS: [[fallthrough]];
                        case XCB_INPUT_RAW_KEY_PRESS: {
                            auto _xievent = std::bit_cast<xcb_input_key_press_event_t*>(xevent);
                            handle_key_event(as<xcb_keycode_t>(_xievent->detail), true);
                        } break;
                        case XCB_INPUT_KEY_RELEASE: [[fallthrough]];
                        case XCB_INPUT_RAW_KEY_RELEASE: {
                            auto _xievent = std::bit_cast<xcb_input_key_press_event_t*>(xevent);
                            handle_key_event(as<xcb_keycode_t>(_xievent->detail), false);
                        } break;
                        case XCB_INPUT_BUTTON_PRESS: [[fallthrough]];
                        case XCB_INPUT_RAW_BUTTON_PRESS: {
                            auto button_event = std::bit_cast<xcb_input_button_press_event_t*>(xevent);

                            auto button = button_event->detail;
                            window_base::mouse_button_down_event(global_mouse_id,
                                                                 x11_button_to_stormkit(as<xcb_button_t>(button)),
                                                                 math::ivec2 { button_event->event_x, button_event->event_y });
                        } break;
                        case XCB_INPUT_BUTTON_RELEASE: [[fallthrough]];
                        case XCB_INPUT_RAW_BUTTON_RELEASE: {
                            auto button_event = std::bit_cast<xcb_input_button_release_event_t*>(xevent);

                            auto button = button_event->detail;
                            window_base::mouse_button_up_event(global_mouse_id,
                                                               x11_button_to_stormkit(as<xcb_button_t>(button)),
                                                               math::ivec2 { button_event->event_x, button_event->event_y });
                        } break;
                    }
                }
            } break;
            default: break;
        }
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::update_keymap() -> core::system_result<void> {
        auto& globals = xcb::get_globals();

        const auto device_id = xkb_x11_get_core_keyboard_device_id(globals.connection);

        if (device_id < 0) return std::unexpected { core::error_code::from_stderrc(std::errc::no_such_device) };
        auto keymap = common::xkb::keymap::
          take(xkb_x11_keymap_new_from_device(globals.xkb_context, globals.connection, device_id, XKB_KEYMAP_COMPILE_NO_FLAGS));
        if (not keymap) return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
        auto state = common::xkb::state::take(xkb_x11_state_new_from_device(keymap, globals.connection, device_id));
        if (not state) return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
        xkb_state_.reset(state.release());
        keymap_.reset(keymap.release());
        handles_.state = xkb_state_;

        mods_ = common::xkb::mods {
            .shift   = xkb_keymap_mod_get_index(keymap_, XKB_MOD_NAME_SHIFT),
            .lock    = xkb_keymap_mod_get_index(keymap_, XKB_MOD_NAME_CAPS),
            .control = xkb_keymap_mod_get_index(keymap_, XKB_MOD_NAME_CTRL),
            .mod1    = xkb_keymap_mod_get_index(keymap_, "Mod1"),
            .mod2    = xkb_keymap_mod_get_index(keymap_, "Mod2"),
            .mod3    = xkb_keymap_mod_get_index(keymap_, "Mod3"),
            .mod4    = xkb_keymap_mod_get_index(keymap_, "Mod4"),
            .mod5    = xkb_keymap_mod_get_index(keymap_, "Mod5")
        };
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::handle_key_event(xcb_keycode_t keycode, bool down) noexcept -> void {
        auto character = char {};
        auto symbol    = xkb_state_key_get_one_sym(xkb_state_, keycode);
        xkb_state_key_get_utf8(xkb_state_, keycode, std::bit_cast<char*>(&character), sizeof(char));

        auto key = common::xkb_key_to_stormkit(symbol);

        if (down) key_down_event(global_keyboard_id, key, character);
        else
            key_up_event(global_keyboard_id, key, character);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto window::update_framebuffer(const math::uextent2& extent) noexcept -> core::system_result<void> {
        const auto& connection = xcb::get_globals().connection;
        const auto  screen     = xcb_setup_roots_iterator(xcb_get_setup(connection)).data;

        const auto format = XCB_IMAGE_FORMAT_Z_PIXMAP;
        const auto depth  = screen->root_depth;
        const auto ext    = as<math::extent2<u16>>(extent);
        auto       image  = xcb::image::create(connection, ext->width, ext->height, format, depth, nullptr, 0_u32, nullptr);

        if (not image or not image.handle()->data)
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_enough_memory) };
        if (image.handle()->bpp != 32) return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        image_.reset(image.release());
        framebuffer_ = { std::bit_cast<u32*>(image_.handle()->data), image_.handle()->size / sizeof(u32) };
        return {};
    }
} // namespace stormkit::wsi::linux::x11
