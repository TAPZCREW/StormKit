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
        auto create_semaphore_handle(view::device device) noexcept -> expected<device_handle<VkSemaphore>> {
            const auto element = device.handle();

            const auto vk_create_info = VkSemaphoreCreateInfo {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
                .pNext = nullptr,
                .flags = 0u,
            };

            TryTo(raw_handle,
                  vk::call_checked<VkSemaphore>(element.table->vkCreateSemaphore, element.device, &vk_create_info, nullptr));

            return device_handle<VkSemaphore> { .device = element.device, .table = element.table, .handle = raw_handle };
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    semaphore::semaphore(device_handle<VkSemaphore> handle) noexcept : owned<semaphore_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto semaphore::create(view::device device) noexcept -> expected<semaphore> {
        TryTo(handle, create_semaphore_handle(device));
        return semaphore { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto semaphore::allocate(view::device device) noexcept -> expected<heap_ptr<semaphore>> {
        TryTo(handle, create_semaphore_handle(device));
        return { allocate_unsafe<semaphore>(std::move(handle)) };
    }
} // namespace stormkit::gpu
