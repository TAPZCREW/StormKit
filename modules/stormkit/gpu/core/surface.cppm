// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/private_tag_macro.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.core:surface;

import std;

import stormkit.core;
import stormkit.wsi;

import :vulkan;
import :base;
import :structs;
import :instance;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct surface_interface: gpu_object_interface {};

        inline constexpr auto destroy_surface = +[](const instance_handle<VkSurfaceKHR>& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) vkDestroySurfaceKHR(handle.instance, handle.handle, nullptr);
        };

        using surface_trait = gpu_object_trait<instance_handle<VkSurfaceKHR>, destroy_surface, surface_interface>;

        class STORMKIT_GPU_API surface: public owned<surface_trait> {
          public:
            [[nodiscard]]
            static auto create_from_window(view::instance instance, const wsi::window& window) noexcept -> expected<surface>;

            [[nodiscard]]
            static auto allocate_from_window(view::instance instance, const wsi::window& window) noexcept
              -> expected<heap_ptr<surface>>;

          private:
            surface(instance_handle<VkSurfaceKHR> handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        namespace view {
            using surface = core::view<surface_trait>;
        } // namespace view

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const surface& value) noexcept -> view::surface;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::surface& value) noexcept -> view::surface;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const surface& value) noexcept -> view::surface {
        return view::surface { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::surface& value) noexcept -> view::surface {
        return value;
    }
} // namespace stormkit::gpu
