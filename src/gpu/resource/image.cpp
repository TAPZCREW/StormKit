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
        auto create_image_handle(view::device device, const image::create_info& info) noexcept -> expected<image_handle> {
            const auto element = device.handle();

            auto faces = u32 { 1u };
            if (has_flag_bit(info.flags, image_create_flag::cube_compatible)) faces = 6u;

            const auto vk_create_info = VkImageCreateInfo {
                .sType     = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                .pNext     = nullptr,
                .flags     = vk::to_vk<VkImageCreateFlags>(info.flags),
                .imageType = vk::to_vk<VkImageType>(info.type),
                .format    = vk::to_vk<VkFormat>(info.format),
                .extent = VkExtent3D { .width = info.extent->width, .height = info.extent->height, .depth = info.extent->depth },
                .mipLevels             = info.mip_levels,
                .arrayLayers           = info.layers * faces,
                .samples               = vk::to_vk<VkSampleCountFlagBits>(info.samples),
                .tiling                = vk::to_vk<VkImageTiling>(info.tiling),
                .usage                 = vk::to_vk<VkImageUsageFlags>(info.usages),
                .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
                .queueFamilyIndexCount = 0,
                .pQueueFamilyIndices   = nullptr,
                .initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
            };

            auto out = image_handle {};

            TryTo(handle, vk::call_checked<VkImage>(element.table->vkCreateImage, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            auto       image_owned      = true;
            auto       allocation_owned = false;
            const auto handle_guard     = core::at_scope_exit_do([&] noexcept {
                if (image_owned) element.table->vkDestroyImage(element.device, out.handle, nullptr);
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

            Try(vk::call_checked(vmaAllocateMemoryForImage,
                                 device.allocator(),
                                 out.handle,
                                 &vma_create_info,
                                 &out.payload.allocation,
                                 nullptr));
            allocation_owned = true;

            Try(vk::call_checked(vmaBindImageMemory, device.allocator(), out.payload.allocation, out.handle));

            image_owned      = false;
            allocation_owned = false;

            out.device = element.device;
            out.table  = element.table;

            out.payload.allocator  = device.allocator();
            out.payload.extent     = info.extent;
            out.payload.format     = info.format;
            out.payload.type       = info.type;
            out.payload.flags      = info.flags;
            out.payload.samples    = info.samples;
            out.payload.usages     = info.usages;
            out.payload.layers     = info.layers;
            out.payload.faces      = faces;
            out.payload.mip_levels = info.mip_levels;

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    image::image(image_handle handle) noexcept : owned<image_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto image::create(view::device device, const create_info& info) noexcept -> expected<image> {
        TryTo(handle, create_image_handle(device, info));
        return image { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto image::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<image>> {
        TryTo(handle, create_image_handle(device, info));
        return { allocate_unsafe<image>(std::move(handle)) };
    }
} // namespace stormkit::gpu
