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

module stormkit.gpu.execution;

import std;

import stormkit.core;

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    queue::queue(queue_handle handle) noexcept : owned<queue_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto queue::create(view::device device, const queue_entry& entry) noexcept -> expected<queue> {
        const auto element = device.handle();

        auto handle = queue_handle {};

        handle.handle        = vk::call<VkQueue>(element.table->vkGetDeviceQueue, element.device, entry.id, 0u);
        handle.device        = element.device;
        handle.table         = element.table;
        handle.payload.entry = entry;

        ensures(handle.handle != VK_NULL_HANDLE, "failed to acquire the queue!");

        return queue { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto queue::allocate(view::device device, const queue_entry& entry) noexcept -> expected<heap_ptr<queue>> {
        TryTo(q, create(device, entry));

        return { allocate_unsafe<queue>(q.handle()) };
    }
} // namespace stormkit::gpu
