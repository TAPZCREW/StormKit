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
    command_pool::command_pool(command_pool_handle handle) noexcept : owned<command_pool_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::do_create(view::device device, const create_info& info) noexcept -> expected<command_pool_handle> {
        const auto element = device.handle();
        const auto queue   = info.queue.handle();

        const auto flags = [&info] noexcept {
            auto out = VkCommandPoolCreateFlags { 0u };
            if (info.reset) out |= VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
            if (info.transient) out |= VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
            return out;
        }();

        const auto vk_create_info = VkCommandPoolCreateInfo {
            .sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .pNext            = nullptr,
            .flags            = flags,
            .queueFamilyIndex = queue.payload.entry.id,
        };

        auto out = command_pool_handle {};

        TryTo(handle,
              vk::call_checked<VkCommandPool>(element.table->vkCreateCommandPool, element.device, &vk_create_info, nullptr));
        out.handle = handle;

        out.device = element.device;
        out.table  = element.table;

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::create(view::device device, const create_info& info) noexcept -> expected<command_pool> {
        TryTo(handle, do_create(device, info));
        return command_pool { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<command_pool>> {
        TryTo(handle, do_create(device, info));
        return { allocate_unsafe<command_pool>(std::move(handle)) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::create_command_buffer(command_buffer_level level) const noexcept -> expected<command_buffer> {
        TryTo(result, command_buffer::do_create(view_of(*this), level));

        auto out    = command_buffer { std::move(result.handle) };
        out.m_state = std::move(result.state);

        return expected<command_buffer> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::create_command_buffers(usize count, command_buffer_level level) const noexcept
      -> expected<dynarray<command_buffer>> {
        const auto element = handle();

        const auto allocate_info = VkCommandBufferAllocateInfo {
            .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext              = nullptr,
            .commandPool        = element.handle,
            .level              = vk::to_vk<VkCommandBufferLevel>(level),
            .commandBufferCount = as<u32>(count),
        };

        TryTo(handles,
              vk::allocate_checked<
                VkCommandBuffer>(count, element.table->vkAllocateCommandBuffers, element.device, &allocate_info));

        auto out = dynarray<command_buffer> {};
        for (const auto& vk_handle : handles) {
            auto state = allocate_unsafe<command_buffer_state>();

            auto buffer_handle          = command_buffer_handle {};
            buffer_handle.handle        = vk_handle;
            buffer_handle.device        = element.device;
            buffer_handle.table         = element.table;
            buffer_handle.payload.level = level;
            buffer_handle.payload.state = state.get();

            auto cmb    = command_buffer { std::move(buffer_handle) };
            cmb.m_state = std::move(state);

            out.emplace_back(std::move(cmb));
        }

        return expected<dynarray<command_buffer>> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::allocate_command_buffer(command_buffer_level level) const noexcept -> expected<heap_ptr<command_buffer>> {
        TryTo(result, command_buffer::do_create(view_of(*this), level));

        auto out     = allocate_unsafe<command_buffer>(std::move(result.handle));
        out->m_state = std::move(result.state);

        return { std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_pool::allocate_command_buffers(usize count, command_buffer_level level) const noexcept
      -> expected<dynarray<heap_ptr<command_buffer>>> {
        auto out = dynarray<heap_ptr<command_buffer>> {};

        for (auto i = usize { 0u }; i < count; ++i) {
            TryTo(cmb, allocate_command_buffer(level));
            out.emplace_back(std::move(cmb));
        }

        return expected<dynarray<heap_ptr<command_buffer>>> { std::in_place, std::move(out) };
    }
} // namespace stormkit::gpu
