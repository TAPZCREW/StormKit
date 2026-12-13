// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

export module stormkit.entities:meta;

import std;

import stormkit.core;

import :base;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::ecs::meta {
    template<typename T>
    concept is_component = requires(T&& component) {
        { component.type() };
        requires cmeta::is<cmeta::to_plain_type<decltype(component.type())>, component_id>;
    };

    template<typename T>
    concept component_with_static_type = is_component<T> and requires(T) {
        { T::type() };
        requires cmeta::is<cmeta::to_plain_type<decltype(T::type())>, component_id>;
    };

    template<typename T>
    concept system_type = requires(T& value) {
        value.update(std::declval<entity_manager&>(), std::declval<fsecond>(), std::declval<array_view<const entity>>());
    };

    template<typename T>
    concept has_pre_update = requires(T& value) {
        value.pre_update(std::declval<entity_manager&>(), std::declval<array_view<const entity>>());
    };

    template<typename T>
    concept has_post_update = requires(T& value) {
        value.post_update(std::declval<entity_manager&>(), std::declval<array_view<const entity>>());
    };

    template<typename T>
    concept has_on_message_received_cb = requires(T& value) {
        value.on_message_received(std::declval<entity_manager&>(),
                                  std::declval<const message&>(),
                                  std::declval<array_view<const entity>>());
    };
} // namespace stormkit::ecs::meta
