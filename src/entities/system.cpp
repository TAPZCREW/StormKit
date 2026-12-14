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
        : name_ { std::move(name) }, types_ { std::move(components) }, closures_ { std::move(closures) } {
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

        if (not stdr::contains(entities_, e)) entities_.emplace_back(e);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::remove_entity(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        std::erase_if(entities_, [e](const auto candidate) noexcept { return candidate == e; });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::pre_update(entity_manager& manager) noexcept -> void {
        closures_.pre_update(manager, entities_);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::update(entity_manager& manager, fsecond delta) noexcept -> void {
        closures_.update(manager, delta, entities_);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::post_update(entity_manager& manager) noexcept -> void {
        closures_.post_update(manager, entities_);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto system::on_message_received(entity_manager& manager, const message& msg) noexcept -> void {
        closures_.on_message_received(manager, msg, entities_);
    }
} // namespace stormkit::ecs