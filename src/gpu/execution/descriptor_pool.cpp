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

namespace stdr = std::ranges;

namespace stormkit::gpu {
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto create_descriptor_pool_handle(view::device                           device,
                                           array_view<const descriptor_pool_size> sizes,
                                           u32 max_sets) noexcept -> expected<descriptor_pool_handle> {
            const auto element = device.handle();

            const auto vk_sizes = transform(sizes, [](const descriptor_pool_size& size) static noexcept {
                return VkDescriptorPoolSize {
                    .type            = vk::to_vk<VkDescriptorType>(size.type),
                    .descriptorCount = size.descriptor_count,
                };
            });

            const auto vk_create_info = VkDescriptorPoolCreateInfo {
                .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
                .pNext         = nullptr,
                .flags         = 0,
                .maxSets       = max_sets,
                .poolSizeCount = as<u32>(vk_sizes.size()),
                .pPoolSizes    = stdr::data(vk_sizes),
            };

            auto out = descriptor_pool_handle {};

            TryTo(handle,
                  vk::call_checked<
                    VkDescriptorPool>(element.table->vkCreateDescriptorPool, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            out.device = element.device;
            out.table  = element.table;

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    descriptor_pool::descriptor_pool(descriptor_pool_handle handle) noexcept : owned<descriptor_pool_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_pool::create(view::device device, array_view<const descriptor_pool_size> sizes, u32 max_sets) noexcept
      -> expected<descriptor_pool> {
        TryTo(handle, create_descriptor_pool_handle(device, sizes, max_sets));
        return descriptor_pool { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_pool::allocate(view::device device, array_view<const descriptor_pool_size> sizes, u32 max_sets) noexcept
      -> expected<heap_ptr<descriptor_pool>> {
        TryTo(handle, create_descriptor_pool_handle(device, sizes, max_sets));
        return { allocate_unsafe<descriptor_pool>(std::move(handle)) };
    }
} // namespace stormkit::gpu
