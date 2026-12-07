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
    /////////////////////////////////////
    /////////////////////////////////////
    descriptor_set_layout::descriptor_set_layout(descriptor_set_layout_handle handle) noexcept
        : owned<descriptor_set_layout_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set_layout::do_create(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
      -> expected<creation_result> {
        const auto element = device.handle();

        const auto vk_bindings = transform(bindings, [](const descriptor_set_layout_binding& binding) static noexcept {
            return VkDescriptorSetLayoutBinding {
                .binding            = binding.binding,
                .descriptorType     = vk::to_vk<VkDescriptorType>(binding.type),
                .descriptorCount    = as<u32>(binding.descriptor_count),
                .stageFlags         = vk::to_vk<VkShaderStageFlags>(binding.stages),
                .pImmutableSamplers = nullptr,
            };
        });

        const auto vk_create_info = VkDescriptorSetLayoutCreateInfo {
            .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext        = nullptr,
            .flags        = 0,
            .bindingCount = as<u32>(vk_bindings.size()),
            .pBindings    = stdr::data(vk_bindings),
        };

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<
                VkDescriptorSetLayout>(element.table->vkCreateDescriptorSetLayout, element.device, &vk_create_info, nullptr));
        out.handle.handle = handle;

        out.handle.device = element.device;
        out.handle.table  = element.table;

        out.bindings                = allocate_unsafe<dynarray<descriptor_set_layout_binding>>(std::from_range, bindings);
        out.handle.payload.bindings = out.bindings.get();
        out.handle.payload.count    = out.bindings->size();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set_layout::create(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
      -> expected<descriptor_set_layout> {
        TryTo(result, do_create(device, bindings));

        auto out       = descriptor_set_layout { std::move(result.handle) };
        out.m_bindings = std::move(result.bindings);

        return expected<descriptor_set_layout> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto descriptor_set_layout::allocate(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
      -> expected<heap_ptr<descriptor_set_layout>> {
        TryTo(result, do_create(device, bindings));

        auto out        = allocate_unsafe<descriptor_set_layout>(std::move(result.handle));
        out->m_bindings = std::move(result.bindings);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
