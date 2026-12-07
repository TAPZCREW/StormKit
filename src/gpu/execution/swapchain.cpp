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
        auto choose_surface_format(array_view<const VkSurfaceFormatKHR> formats) noexcept -> VkSurfaceFormatKHR {
            for (const auto& format : formats)
                if (format.format == VK_FORMAT_B8G8R8A8_UNORM and format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                    return format;

            return formats.front();
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto choose_present_mode(array_view<const VkPresentModeKHR> present_modes) noexcept -> VkPresentModeKHR {
            for (const auto& present_mode : present_modes) {
                if (present_mode == VK_PRESENT_MODE_IMMEDIATE_KHR or present_mode == VK_PRESENT_MODE_MAILBOX_KHR)
                    return present_mode;
            }

            return VK_PRESENT_MODE_FIFO_KHR;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto choose_extent(const VkSurfaceCapabilitiesKHR& capabilities, const math::uextent2& extent) noexcept -> VkExtent2D {
            constexpr auto int_max = std::numeric_limits<u32>::max();

            if (capabilities.currentExtent.width != int_max and capabilities.currentExtent.height != int_max)
                return capabilities.currentExtent;

            auto out = VkExtent2D { .width = extent->width, .height = extent->height };

            out.width  = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, out.width));
            out.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, out.height));

            return out;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto choose_image_count(const VkSurfaceCapabilitiesKHR& capabilities) noexcept -> u32 {
            auto image_count = capabilities.minImageCount + 1u;

            if (capabilities.maxImageCount > 0 and image_count > capabilities.maxImageCount)
                image_count = capabilities.maxImageCount;

            return image_count;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto make_swapchain_image(const device_element& element,
                                  const math::uextent2& extent,
                                  pixel_format          format,
                                  VkImage               image) noexcept -> view::image {
            auto payload = image_payload {};

            payload.extent     = math::uextent3 { extent->width, extent->height, 1u };
            payload.format     = format;
            payload.type       = image_type::t2d;
            payload.samples    = sample_count_flag::c1;
            payload.usages     = image_usage_flag::color_attachment | image_usage_flag::transfer_dst;
            payload.layers     = 1u;
            payload.faces      = 1u;
            payload.mip_levels = 1u;

            return view::image {
                image_handle { .device = element.device, .table = element.table, .handle = image, .payload = payload }
            };
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    swapchain::swapchain(swapchain_handle handle) noexcept : owned<swapchain_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto swapchain::do_create(view::device device, const create_info& info) noexcept -> expected<creation_result> {
        const auto element = device.handle();

        const auto physical_device = info.physical_device.handle();

        TryTo(capabilities,
              vk::call_checked<VkSurfaceCapabilitiesKHR>(vkGetPhysicalDeviceSurfaceCapabilitiesKHR,
                                                         physical_device.handle,
                                                         info.surface.native_handle()));

        TryTo(formats,
              vk::enumerate_checked<VkSurfaceFormatKHR>(vkGetPhysicalDeviceSurfaceFormatsKHR,
                                                        physical_device.handle,
                                                        info.surface.native_handle()));

        TryTo(present_modes,
              vk::enumerate_checked<VkPresentModeKHR>(vkGetPhysicalDeviceSurfacePresentModesKHR,
                                                      physical_device.handle,
                                                      info.surface.native_handle()));

        if (formats.empty()) return expected<creation_result> { std::unexpect, result::error_format_not_supported };

        const auto surface_format = choose_surface_format(formats);
        const auto present_mode   = choose_present_mode(present_modes);
        const auto swap_extent    = choose_extent(capabilities, info.extent);
        const auto image_count    = choose_image_count(capabilities);

        const math::uextent2 image_extent { swap_extent.width, swap_extent.height };

        const auto vk_create_info = VkSwapchainCreateInfoKHR {
            .sType                 = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .pNext                 = nullptr,
            .flags                 = 0,
            .surface               = info.surface.native_handle(),
            .minImageCount         = image_count,
            .imageFormat           = surface_format.format,
            .imageColorSpace       = surface_format.colorSpace,
            .imageExtent           = swap_extent,
            .imageArrayLayers      = 1u,
            .imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
            .imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0u,
            .pQueueFamilyIndices   = nullptr,
            .preTransform          = capabilities.currentTransform,
            .compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode           = present_mode,
            .clipped               = VK_TRUE,
            .oldSwapchain          = info.old.native_handle(),
        };

        EXPECTS(element.table->vkCreateSwapchainKHR != nullptr);
        EXPECTS(element.table->vkGetSwapchainImagesKHR != nullptr);

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<VkSwapchainKHR>(element.table->vkCreateSwapchainKHR, element.device, &vk_create_info, nullptr));
        out.handle.handle = handle;

        TryTo(vk_images,
              vk::enumerate_checked<VkImage>(element.table->vkGetSwapchainImagesKHR, element.device, out.handle.handle));

        out.handle.device         = element.device;
        out.handle.table          = element.table;
        out.handle.payload.extent = image_extent;
        out.handle.payload.format = as<pixel_format>(surface_format.format);

        out.images = allocate_unsafe<dynarray<view::image>>();
        out.images->reserve(vk_images.size());

        for (const auto& image : vk_images)
            out.images->emplace_back(make_swapchain_image(element, image_extent, out.handle.payload.format, image));

        out.handle.payload.image_count = as<u32>(out.images->size());
        out.handle.payload.images      = out.images.get();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto swapchain::create(view::device device, const create_info& info) noexcept -> expected<swapchain> {
        TryTo(result, do_create(device, info));

        auto out     = swapchain { std::move(result.handle) };
        out.m_images = std::move(result.images);

        return expected<swapchain> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto swapchain::allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<swapchain>> {
        TryTo(result, do_create(device, info));

        auto out      = allocate_unsafe<swapchain>(std::move(result.handle));
        out->m_images = std::move(result.images);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
