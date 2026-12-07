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

module stormkit.gpu.resource;

import std;

import stormkit.core;

namespace stormkit::gpu {
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto create_buffer_handle(view::device device, const buffer::create_info& info) noexcept -> expected<buffer_handle> {
            const auto element = device.handle();

            const auto vk_create_info = VkBufferCreateInfo {
                .sType                 = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                .pNext                 = nullptr,
                .flags                 = 0,
                .size                  = info.size,
                .usage                 = vk::to_vk<VkBufferUsageFlags>(info.usages),
                .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices   = nullptr,
            };

            auto out = buffer_handle {};

            TryTo(handle, vk::call_checked<VkBuffer>(element.table->vkCreateBuffer, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            auto       buffer_owned     = true;
            auto       allocation_owned = false;
            const auto handle_guard     = core::at_scope_exit_do([&] noexcept {
                if (buffer_owned) element.table->vkDestroyBuffer(element.device, out.handle, nullptr);
                if (allocation_owned) vmaFreeMemory(device.allocator(), out.payload.allocation);
            });

            const auto vma_create_info = VmaAllocationCreateInfo {
                .flags          = 0,
                .usage          = VMA_MEMORY_USAGE_UNKNOWN,
                .requiredFlags  = vk::to_vk<VkMemoryPropertyFlags>(info.properties),
                .preferredFlags = 0,
                .memoryTypeBits = 0,
                .pool           = nullptr,
                .pUserData      = nullptr,
                .priority       = 0,
            };

            Try(vk::call_checked(vmaAllocateMemoryForBuffer,
                                 device.allocator(),
                                 out.handle,
                                 &vma_create_info,
                                 &out.payload.allocation,
                                 nullptr));
            allocation_owned = true;

            Try(vk::call_checked(vmaBindBufferMemory, device.allocator(), out.payload.allocation, out.handle));

            if (info.persistently_mapped) {
                Try(vk::call_checked<void*>(vmaMapMemory, device.allocator(), out.payload.allocation));
            }

            buffer_owned     = false;
            allocation_owned = false;

            out.device  = element.device;
            out.table   = element.table;
            out.payload = buffer_payload {
                .allocator           = device.allocator(),
                .allocation          = out.payload.allocation,
                .usages              = info.usages,
                .properties          = info.properties,
                .size                = info.size,
                .persistently_mapped = info.persistently_mapped,
            };

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    buffer::buffer(buffer_handle handle) noexcept : owned<buffer_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto buffer::create(view::device device, const create_info& info) noexcept -> expected<buffer> {
        TryTo(handle, create_buffer_handle(device, info));
        return buffer { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto buffer::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<buffer>> {
        TryTo(handle, create_buffer_handle(device, info));
        return { allocate_unsafe<buffer>(std::move(handle)) };
    }
} // namespace stormkit::gpu
