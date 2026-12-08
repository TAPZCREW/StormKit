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
        auto create_fence_handle(view::device device, const fence::create_info& info) noexcept
          -> expected<device_handle<VkFence>> {
            const auto element = device.handle();

            const auto vk_create_info = VkFenceCreateInfo {
                .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
                .pNext = nullptr,
                .flags = info.signaled ? as<u32>(VK_FENCE_CREATE_SIGNALED_BIT) : 0u,
            };

            TryTo(raw_handle, vk::call_checked<VkFence>(element.table->vkCreateFence, element.device, &vk_create_info, nullptr));

            return device_handle<VkFence> { .device = element.device, .table = element.table, .handle = raw_handle };
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    fence::fence(device_handle<VkFence> handle) noexcept : owned<fence_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::create(view::device device) noexcept -> expected<fence> {
        return create(device, create_info {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::create(view::device device, const create_info& info) noexcept -> expected<fence> {
        TryTo(handle, create_fence_handle(device, info));
        return fence { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::create_signaled(view::device device) noexcept -> expected<fence> {
        return create(device, create_info { .signaled = true });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::allocate(view::device device) noexcept -> expected<heap_ptr<fence>> {
        return allocate(device, create_info {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<fence>> {
        TryTo(handle, create_fence_handle(device, info));
        return { allocate_unsafe<fence>(std::move(handle)) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto fence::allocate_signaled(view::device device) noexcept -> expected<heap_ptr<fence>> {
        return allocate(device, create_info { .signaled = true });
    }
} // namespace stormkit::gpu
