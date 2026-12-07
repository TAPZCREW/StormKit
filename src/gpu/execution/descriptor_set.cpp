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
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto allocate_vk_descriptor_sets(view::descriptor_pool pool, usize count, view::descriptor_set_layout layout) noexcept
          -> expected<dynarray<VkDescriptorSet>> {
            const auto element   = pool.handle();
            const auto vk_layout = layout.handle().handle;

            const auto allocate_info = VkDescriptorSetAllocateInfo {
                .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
                .pNext              = nullptr,
                .descriptorPool     = element.handle,
                .descriptorSetCount = as<u32>(count),
                .pSetLayouts        = &vk_layout,
            };

            return vk::allocate_checked<
              VkDescriptorSet>(count, element.table->vkAllocateDescriptorSets, element.device, &allocate_info);
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    descriptor_set::descriptor_set(descriptor_set_handle handle) noexcept : owned<descriptor_set_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set::create(view::descriptor_pool pool, view::descriptor_set_layout layout) noexcept
      -> expected<descriptor_set> {
        const auto element = pool.handle();
        TryTo(handles, allocate_vk_descriptor_sets(pool, 1, layout));

        return descriptor_set {
            descriptor_set_handle { .device = element.device, .table = element.table, .handle = handles.front() }
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set::create_many(view::descriptor_pool pool, usize count, view::descriptor_set_layout layout) noexcept
      -> expected<dynarray<descriptor_set>> {
        const auto element = pool.handle();
        TryTo(handles, allocate_vk_descriptor_sets(pool, count, layout));

        auto out = dynarray<descriptor_set> {};
        for (const auto& handle : handles)
            out.emplace_back(descriptor_set {
              descriptor_set_handle { .device = element.device, .table = element.table, .handle = handle }
            });

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set::allocate(view::descriptor_pool pool, view::descriptor_set_layout layout) noexcept
      -> expected<heap_ptr<descriptor_set>> {
        const auto element = pool.handle();
        TryTo(handles, allocate_vk_descriptor_sets(pool, 1, layout));

        return { allocate_unsafe<descriptor_set>(descriptor_set_handle {
          .device = element.device,
          .table  = element.table,
          .handle = handles.front() }) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set::allocate_many(view::descriptor_pool pool, usize count, view::descriptor_set_layout layout) noexcept
      -> expected<dynarray<heap_ptr<descriptor_set>>> {
        const auto element = pool.handle();
        TryTo(handles, allocate_vk_descriptor_sets(pool, count, layout));

        auto out = dynarray<heap_ptr<descriptor_set>> {};
        for (const auto& handle : handles)
            out.emplace_back(allocate_unsafe<descriptor_set>(descriptor_set_handle {
              .device = element.device,
              .table  = element.table,
              .handle = handle }));

        return out;
    }
} // namespace stormkit::gpu
