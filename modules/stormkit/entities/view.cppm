// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/entities/api.hpp>

export module stormkit.entities:view;

import std;

import stormkit.core;

import :base;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::ecs {
    template<typename T>
    inline constexpr auto component_ref = [](byte* slot) static noexcept -> T& {
        return *std::launder(reinterpret_cast<T*>(slot));
    };

    template<typename T>
    inline constexpr auto system_ref = [](system& sys) static noexcept -> T& { return sys; };

    template<typename T>
    using component_view = std::ranges::transform_view<array_view<byte* const>,
                                                       cmeta::remove_const_of<decltype(component_ref<T>)>>;

    template<typename T>
    using system_view = std::ranges::transform_view<array_view<T>, cmeta::remove_const_of<decltype(system_ref<T>)>>;
} // namespace stormkit::ecs
