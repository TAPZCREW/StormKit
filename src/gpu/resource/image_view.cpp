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
        auto create_image_view_handle(view::device device, const image_view::create_info& info) noexcept
          -> expected<image_view_handle> {
            const auto element = device.handle();

            const auto vk_subresource_range = VkImageSubresourceRange {
                .aspectMask     = vk::to_vk<VkImageAspectFlags>(info.subresource_range.aspect_mask),
                .baseMipLevel   = info.subresource_range.base_mip_level,
                .levelCount     = info.subresource_range.level_count,
                .baseArrayLayer = info.subresource_range.base_array_layer,
                .layerCount     = info.subresource_range.layer_count,
            };

            const auto vk_create_info = VkImageViewCreateInfo {
                .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .pNext            = nullptr,
                .flags            = 0,
                .image            = info.image.native_handle(),
                .viewType         = vk::to_vk<VkImageViewType>(info.type),
                .format           = vk::to_vk<VkFormat>(info.image.format()),
                .components       = { .r = VK_COMPONENT_SWIZZLE_R,
                                     .g = VK_COMPONENT_SWIZZLE_G,
                                     .b = VK_COMPONENT_SWIZZLE_B,
                                     .a = VK_COMPONENT_SWIZZLE_A },
                .subresourceRange = vk_subresource_range,
            };

            auto out = image_view_handle {};

            TryTo(handle,
                  vk::call_checked<VkImageView>(element.table->vkCreateImageView, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            out.device  = element.device;
            out.table   = element.table;
            out.payload = image_view_payload { .type = info.type, .subresource_range = info.subresource_range };

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    image_view::image_view(image_view_handle handle) noexcept : owned<image_view_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto image_view::create(view::device device, const create_info& info) noexcept -> expected<image_view> {
        TryTo(handle, create_image_view_handle(device, info));
        return image_view { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto image_view::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<image_view>> {
        TryTo(handle, create_image_view_handle(device, info));
        return { allocate_unsafe<image_view>(std::move(handle)) };
    }
} // namespace stormkit::gpu
