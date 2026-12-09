// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <xkbcommon/xkbcommon.h>

#include <xcb/xcb.h>
#include <xcb/xcb_atom.h>
#include <xcb/xcb_errors.h>
#include <xcb/xcb_keysyms.h>
#include <xcb/xinput.h>

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>

module stormkit.wsi;

import std;

import stormkit.core;

import :linux.x11.xcb;
import :linux.x11.context;

namespace stdr = std::ranges;

namespace stormkit::wsi::linux::x11::xcb {
    namespace {
        thread_local constinit auto initialized = false;
        thread_local constinit auto globals     = x11_globals {};
        thread_local auto           atoms       = stormkit::string_hash_map<xcb_atom_t> {};
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    auto connection_status(xcb_connection_t* connection) noexcept -> core::system_result<void> {
        if (not connection) return std::unexpected { core::error_code::from_stderrc(std::errc::not_connected) };
        auto code = std::errc::io_error;
        switch (xcb_connection_has_error(connection)) {
            case 0: return {};
            case XCB_CONN_CLOSED_MEM_INSUFFICIENT: code = std::errc::not_enough_memory; break;
            case XCB_CONN_CLOSED_EXT_NOTSUPPORTED: code = std::errc::not_supported; break;
            case XCB_CONN_CLOSED_REQ_LEN_EXCEED: code = std::errc::message_size; break;
            case XCB_CONN_CLOSED_PARSE_ERR: code = std::errc::invalid_argument; break;
            case XCB_CONN_CLOSED_INVALID_SCREEN: code = std::errc::no_such_device; break;
            case XCB_CONN_CLOSED_FDPASSING_FAILED: code = std::errc::bad_file_descriptor; break;
        }
        return std::unexpected { core::error_code::from_stderrc(code) };
    }

    auto protocol_error(const xcb_generic_error_t& error) noexcept -> core::system_code {
        auto code = std::errc::protocol_error;
        switch (error.error_code) {
            case XCB_ALLOC: code = std::errc::not_enough_memory; break;
            case XCB_ACCESS: code = std::errc::permission_denied; break;
            case XCB_VALUE:
            case XCB_MATCH: code = std::errc::invalid_argument; break;
            case XCB_ATOM:
            case XCB_WINDOW:
            case XCB_DRAWABLE: code = std::errc::no_such_file_or_directory; break;
            case XCB_LENGTH: code = std::errc::message_size; break;
        }
        return core::error_code::from_stderrc(code);
    }

    auto check_request(xcb_connection_t* connection, xcb_void_cookie_t cookie) noexcept -> core::system_result<void> {
        const auto error = generic_error::take(xcb_request_check(connection, cookie));
        if (error) return std::unexpected { protocol_error(*error.handle()) };
        return connection_status(connection);
    }

    auto init() noexcept -> core::system_result<void> {
        if (initialized) return connection_status(globals.connection);
        auto connection = xcb::connection::create(nullptr, nullptr);
        Try(connection_status(connection));
        auto error_context = xcb::error_context::create(connection);
        if (not error_context) return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
        auto xkb_context = common::xkb::context::create(XKB_CONTEXT_NO_FLAGS);
        if (not xkb_context) return std::unexpected { core::error_code::from_stderrc(std::errc::not_enough_memory) };
        globals     = { std::move(connection), std::move(error_context), std::move(xkb_context) };
        initialized = true;
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_globals() noexcept -> x11_globals& {
        EXPECTS(initialized);

        return globals;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_atom(string_view name, bool only_if_exists) noexcept -> core::system_result<xcb_atom_t> {
        if (auto it = atoms.find(name); it != atoms.end()) return it->second;
        const auto
             cookie = xcb_intern_atom(globals.connection, (only_if_exists) ? 1 : 0, as<u16>(stdr::size(name)), stdr::data(name));
        auto error  = xcb::generic_error::empty();
        const auto reply = xcb::intern_atom_reply::create(globals.connection, cookie, &error.handle());

        Try(check_reply(globals.connection, reply.handle(), error));
        if (reply.handle()->atom == XCB_ATOM_NONE)
            return std::unexpected { core::error_code::from_stderrc(std::errc::no_such_file_or_directory) };
        atoms.emplace(name, reply.handle()->atom);
        return reply.handle()->atom;
    }

    auto check_reply(xcb_connection_t* connection, const void* reply, const xcb_generic_error_t* error) noexcept
      -> core::system_result<void> {
        if (error) return std::unexpected { protocol_error(*error) };
        if (not reply) {
            Try(connection_status(connection));
            return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
        }
        return {};
    }

    auto get_atom_name(xcb_atom_t atom) -> core::system_result<string> {
        const auto cookie = xcb_get_atom_name(globals.connection, atom);

        auto       error = xcb::generic_error::empty();
        const auto reply = xcb::atom_name_reply::create(globals.connection, cookie, &error.handle());
        Try(check_reply(globals.connection, reply.handle(), error));
        return string { xcb_get_atom_name_name(reply), as<usize>(xcb_get_atom_name_name_length(reply)) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_error(ref_ptr<const xcb_generic_error_t> error) -> string {
        const auto major = xcb_errors_get_name_for_major_code(globals.error_context, error->major_code);
        const auto minor = xcb_errors_get_name_for_minor_code(globals.error_context, error->major_code, error->minor_code);

        const auto* extension = czstring { nullptr };
        const auto  str_error = xcb_errors_get_name_for_error(globals.error_context, error->major_code, &extension);

        return std::format("{} extension: {} major: {} minor: {}\n",
                           str_error,
                           (extension) ? extension : "N/A",
                           major,
                           (minor) ? minor : "N/A");
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto get_xi_device_info(xcb_input_device_id_t device_id) -> std::expected<ref_ptr<xcb_input_xi_device_info_t>, error> {
        auto out = std::expected<ref_ptr<xcb_input_xi_device_info_t>, error> { std::unexpect };

        const auto cookie = xcb_input_xi_query_device(globals.connection, device_id);
        auto       error  = xcb::generic_error::empty();
        const auto reply  = xcb::input_xi_query_device_reply::create(globals.connection, cookie, &error.handle());

        if (error) out = std::unexpected<x11::error> { std::in_place, get_error(mutable_view_of(*error)) };
        else {
            auto device_info_it = xcb_input_xi_query_device_infos_iterator(reply);
            for (; device_info_it.rem != 0; xcb_input_xi_device_info_next(&device_info_it)) {
                auto info = device_info_it.data;

                if (info->deviceid == device_id) out = mutable_view_of(info);
            }

            ensures(out.has_value());
        }

        return out;
    }
} // namespace stormkit::wsi::linux::x11::xcb
