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
        auto create_sampler_handle(view::device device, const sampler_settings& settings) noexcept -> expected<sampler_handle> {
            const auto element = device.handle();

            const auto vk_create_info = VkSamplerCreateInfo {
                .sType                   = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                .pNext                   = nullptr,
                .flags                   = 0,
                .magFilter               = vk::to_vk<VkFilter>(settings.mag_filter),
                .minFilter               = vk::to_vk<VkFilter>(settings.min_filter),
                .mipmapMode              = vk::to_vk<VkSamplerMipmapMode>(settings.mipmap_mode),
                .addressModeU            = vk::to_vk<VkSamplerAddressMode>(settings.address_mode_u),
                .addressModeV            = vk::to_vk<VkSamplerAddressMode>(settings.address_mode_v),
                .addressModeW            = vk::to_vk<VkSamplerAddressMode>(settings.address_mode_w),
                .mipLodBias              = settings.mip_lod_bias,
                .anisotropyEnable        = settings.enable_anisotropy,
                .maxAnisotropy           = settings.max_anisotropy,
                .compareEnable           = settings.compare_enable,
                .compareOp               = vk::to_vk<VkCompareOp>(settings.compare_operation),
                .minLod                  = settings.min_lod,
                .maxLod                  = settings.max_lod,
                .borderColor             = vk::to_vk<VkBorderColor>(settings.border_color),
                .unnormalizedCoordinates = settings.unnormalized_coordinates,
            };

            auto out = sampler_handle {};

            TryTo(handle, vk::call_checked<VkSampler>(element.table->vkCreateSampler, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            out.device  = element.device;
            out.table   = element.table;
            out.payload = settings;

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    sampler::sampler(sampler_handle handle) noexcept : owned<sampler_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto sampler::create(view::device device, const sampler_settings& settings) noexcept -> expected<sampler> {
        TryTo(handle, create_sampler_handle(device, settings));
        return sampler { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto sampler::allocate(view::device device, const sampler_settings& settings) noexcept -> expected<heap_ptr<sampler>> {
        TryTo(handle, create_sampler_handle(device, settings));
        return { allocate_unsafe<sampler>(std::move(handle)) };
    }
} // namespace stormkit::gpu
