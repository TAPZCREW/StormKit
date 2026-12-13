// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

module stormkit.entities;

import std;

import stormkit.core;

import :base;
import :system;

namespace stdr = std::ranges;

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    system::system(string name, component_ids components, closures&& closures) noexcept
        : m_name { std::move(name) }, m_types { std::move(components) }, m_closures { std::move(closures) } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    system::system(system&&) noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::operator=(system&&) noexcept -> system& = default;

    /////////////////////////////////////
    /////////////////////////////////////
    system::~system() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::add_entity(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        if (not stdr::contains(m_entities, e)) m_entities.emplace_back(e);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::remove_entity(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        std::erase_if(m_entities, [e](const auto candidate) noexcept { return candidate == e; });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::pre_update(entity_manager& manager) noexcept -> void {
        m_closures.pre_update(manager, m_entities);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::update(entity_manager& manager, fsecond delta) noexcept -> void {
        m_closures.update(manager, delta, m_entities);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::post_update(entity_manager& manager) noexcept -> void {
        m_closures.post_update(manager, m_entities);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::on_message_received(entity_manager& manager, const message& msg) noexcept -> void {
        m_closures.on_message_received(manager, msg, m_entities);
    }
} // namespace stormkit::ecs