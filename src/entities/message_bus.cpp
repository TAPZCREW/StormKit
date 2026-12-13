// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

module stormkit.entities;

import std;

import stormkit.core;

import :message;

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    message_bus::message_bus() = default;

    /////////////////////////////////////
    /////////////////////////////////////
    message_bus::~message_bus() = default;

    /////////////////////////////////////
    /////////////////////////////////////
    message_bus::message_bus(message_bus&&) = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto message_bus::operator=(message_bus&&) -> message_bus& = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto message_bus::push(message&& msg) -> void {
        m_messages.emplace(std::move(msg));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto message_bus::top() const -> const message& {
        EXPECTS(not empty());

        return m_messages.front();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto message_bus::pop() -> void {
        EXPECTS(not empty());

        m_messages.pop();
    }
} // namespace stormkit::ecs