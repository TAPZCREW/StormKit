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
    command_buffer::command_buffer(command_buffer_handle handle) noexcept : owned<command_buffer_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer::do_create(view::command_pool pool, command_buffer_level level) noexcept -> expected<creation_result> {
        const auto element = pool.handle();

        const auto allocate_info = VkCommandBufferAllocateInfo {
            .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .pNext              = nullptr,
            .commandPool        = element.handle,
            .level              = vk::to_vk<VkCommandBufferLevel>(level),
            .commandBufferCount = 1u,
        };

        TryTo(handles,
              vk::allocate_checked<VkCommandBuffer>(1u, element.table->vkAllocateCommandBuffers, element.device, &allocate_info));

        auto out = creation_result {};

        out.handle.handle        = handles.front();
        out.handle.device        = element.device;
        out.handle.table         = element.table;
        out.handle.payload.level = level;

        out.state                = allocate_unsafe<command_buffer_state>();
        out.handle.payload.state = out.state.get();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer::create(view::command_pool pool, command_buffer_level level) noexcept -> expected<command_buffer> {
        TryTo(result, do_create(pool, level));

        auto out    = command_buffer { std::move(result.handle) };
        out.m_state = std::move(result.state);

        return expected<command_buffer> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer::allocate(view::command_pool pool, command_buffer_level level) noexcept
      -> expected<heap_ptr<command_buffer>> {
        TryTo(result, do_create(pool, level));

        auto out     = allocate_unsafe<command_buffer>(std::move(result.handle));
        out->m_state = std::move(result.state);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
