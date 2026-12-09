// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>
#include <xcb/xcb_errors.h>
#include <xcb/xcb_keysyms.h>
#include <xcb/xinput.h>

export module stormkit.wsi:linux.x11.context;

import std;

import stormkit.core;

import :linux.common.xkb;

import :linux.x11.xcb;

export namespace stormkit::wsi::linux::x11::xcb {
    struct x11_globals {
        connection    connection    = connection::empty();
        error_context error_context = error_context::empty();

        common::xkb::context xkb_context = common::xkb::context::empty();
    };

    auto init() noexcept -> core::system_result<void>;
    auto get_globals() noexcept -> x11_globals&;

    auto get_atom(string_view name, bool only_if_exists) noexcept -> core::system_result<xcb_atom_t>;
    auto connection_status(xcb_connection_t* connection) noexcept -> core::system_result<void>;
    auto protocol_error(const xcb_generic_error_t& error) noexcept -> core::system_code;
    auto check_request(xcb_connection_t* connection, xcb_void_cookie_t cookie) noexcept -> core::system_result<void>;
    auto get_atom_name(xcb_atom_t atom) -> core::system_result<string>;
    auto check_reply(xcb_connection_t* connection, const void* reply, const xcb_generic_error_t* error) noexcept
      -> core::system_result<void>;

    auto get_error(ref_ptr<const xcb_generic_error_t> e) -> string;

    auto get_xi_device_info(xcb_input_device_id_t device_id) -> std::expected<ref_ptr<xcb_input_xi_device_info_t>, error>;

} // namespace stormkit::wsi::linux::x11::xcb
