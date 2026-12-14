// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

export module stormkit.entities:base;

import std;

import stormkit.core;

export namespace stormkit::ecs {
    using component_id = u32;

    using entity = u32;

    inline constexpr auto invalid_entity = entity { 0 };

    class system;
    class entity_manager;
    struct message;
} // namespace stormkit::ecs
