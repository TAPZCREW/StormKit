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
    pipeline_layout::pipeline_layout(pipeline_layout_handle handle) noexcept : owned<pipeline_layout_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_layout::do_create(view::device device, const raster_pipeline_layout& layout) noexcept
      -> expected<creation_result> {
        const auto element = device.handle();

        const auto vk_set_layouts = transform(layout.descriptor_set_layouts, [](const auto& set_layout) noexcept {
            return set_layout.native_handle();
        });

        const auto vk_push_constant_ranges = transform(layout.push_constant_ranges, [](const auto& range) noexcept {
            return VkPushConstantRange {
                .stageFlags = vk::to_vk<VkShaderStageFlags>(range.stages),
                .offset     = range.offset,
                .size       = as<u32>(range.size),
            };
        });

        const auto vk_create_info = VkPipelineLayoutCreateInfo {
            .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .pNext                  = nullptr,
            .flags                  = 0,
            .setLayoutCount         = as<u32>(vk_set_layouts.size()),
            .pSetLayouts            = stdr::data(vk_set_layouts),
            .pushConstantRangeCount = as<u32>(vk_push_constant_ranges.size()),
            .pPushConstantRanges    = stdr::data(vk_push_constant_ranges),
        };

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<
                VkPipelineLayout>(element.table->vkCreatePipelineLayout, element.device, &vk_create_info, nullptr));
        out.handle.handle = handle;

        out.handle.device = element.device;
        out.handle.table  = element.table;

        out.layout                = allocate_unsafe<raster_pipeline_layout>(layout);
        out.handle.payload.layout = out.layout.get();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_layout::create(view::device device, const raster_pipeline_layout& layout) noexcept
      -> expected<pipeline_layout> {
        TryTo(result, do_create(device, layout));

        auto out     = pipeline_layout { std::move(result.handle) };
        out.m_layout = std::move(result.layout);

        return expected<pipeline_layout> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_layout::allocate(view::device device, const raster_pipeline_layout& layout) noexcept
      -> expected<heap_ptr<pipeline_layout>> {
        TryTo(result, do_create(device, layout));

        auto out      = allocate_unsafe<pipeline_layout>(std::move(result.handle));
        out->m_layout = std::move(result.layout);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
