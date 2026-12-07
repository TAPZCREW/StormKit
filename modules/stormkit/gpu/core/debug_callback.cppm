// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/private_tag_macro.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.core:debug_callback;

import std;

import stormkit.core;

import :vulkan;
import :base;
import :structs;
import :instance;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct debug_callback_interface: gpu_object_interface {};

        /////////////////////////////////////
        /////////////////////////////////////
        inline constexpr auto destroy_debug_callback = +[](const instance_handle<VkDebugUtilsMessengerEXT>& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) vkDestroyDebugUtilsMessengerEXT(handle.instance, handle.handle, nullptr);
        };

        using debug_callback_trait = gpu_object_trait<instance_handle<VkDebugUtilsMessengerEXT>,
                                                      destroy_debug_callback,
                                                      debug_callback_interface>;

        /////////////////////////////////////
        /////////////////////////////////////
        class STORMKIT_GPU_API debug_callback: public owned<debug_callback_trait> {
          public:
            struct create_info {
                using closure_type = PFN_vkDebugUtilsMessengerCallbackEXT;

                closure_type messenger_closure = nullptr;
                void*        user_data         = nullptr;
            };

            [[nodiscard]]
            static auto create_from_instance(view::instance instance, const create_info& info) noexcept
              -> expected<debug_callback>;

            [[nodiscard]]
            static auto allocate_from_instance(view::instance instance, const create_info& info) noexcept
              -> expected<heap_ptr<debug_callback>>;

          private:
            debug_callback(instance_handle<VkDebugUtilsMessengerEXT> handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        namespace view {
            using debug_callback = core::view<debug_callback_trait>;
        } // namespace view

        /////////////////////////////////////
        /////////////////////////////////////
        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const debug_callback& value) noexcept -> view::debug_callback;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::debug_callback& value) noexcept -> view::debug_callback;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const debug_callback& value) noexcept -> view::debug_callback {
        return view::debug_callback { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::debug_callback& value) noexcept -> view::debug_callback {
        return value;
    }
} // namespace stormkit::gpu
