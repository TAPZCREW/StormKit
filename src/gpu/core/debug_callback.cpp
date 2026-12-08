// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#define STORMKIT_DEFINE_VK_PLATFORM
#include <stormkit/gpu/vulkan.hpp>

module stormkit.gpu.core;

import std;

import stormkit.core;

namespace stormkit::gpu {
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto create_debug_callback_handle(view::instance instance, const debug_callback::create_info& info) noexcept
          -> expected<VkDebugUtilsMessengerEXT> {
            constexpr auto severity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT
                                      | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT
                                      | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

            constexpr auto type = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
                                  | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
                                  | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

            const auto vk_create_info = VkDebugUtilsMessengerCreateInfoEXT {
                .sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
                .pNext           = nullptr,
                .flags           = 0,
                .messageSeverity = severity,
                .messageType     = type,
                .pfnUserCallback = info.messenger_closure,
                .pUserData       = info.user_data,
            };

            return vk::call_checked<
              VkDebugUtilsMessengerEXT>(vkCreateDebugUtilsMessengerEXT, instance.handle(), &vk_create_info, nullptr);
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    debug_callback::debug_callback(instance_handle<VkDebugUtilsMessengerEXT> handle) noexcept
        : owned<debug_callback_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto debug_callback::create_from_instance(view::instance instance, const create_info& info) noexcept
      -> expected<debug_callback> {
        TryTo(raw_handle, create_debug_callback_handle(instance, info));

        return debug_callback {
            instance_handle<VkDebugUtilsMessengerEXT> { .instance = instance.handle(), .handle = raw_handle }
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto debug_callback::allocate_from_instance(view::instance instance, const create_info& info) noexcept
      -> expected<heap_ptr<debug_callback>> {
        TryTo(raw_handle, create_debug_callback_handle(instance, info));

        return { allocate_unsafe<debug_callback>(instance_handle<VkDebugUtilsMessengerEXT> {
          .instance = instance.handle(),
          .handle   = raw_handle }) };
    }
} // namespace stormkit::gpu
