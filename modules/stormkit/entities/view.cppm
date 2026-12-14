// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/entities/api.hpp>

export module stormkit.entities:view;

import std;

import stormkit.core;

import :base;

export namespace stormkit::ecs {
    template<typename T>
    inline constexpr auto component_ref = [](byte* slot) -> T& { return *std::launder(reinterpret_cast<T*>(slot)); };

    template<typename T>
    inline constexpr auto system_ref = [](system& sys) -> T& { return sys; };

    template<typename T>
    using component_view = std::ranges::transform_view<array_view<byte* const>, decltype(component_ref<T>)>;

    template<typename T>
    using system_view = std::ranges::transform_view<array_view<T>, decltype(system_ref<T>)>;
} // namespace stormkit::ecs