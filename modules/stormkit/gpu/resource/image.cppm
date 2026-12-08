// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/private_tag_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.resource:image;

import std;

import stormkit.core;
import stormkit.math;
import stormkit.gpu.core;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct sampler_settings {
            filter mag_filter = filter::linear;
            filter min_filter = filter::linear;

            sampler_address_mode address_mode_u = sampler_address_mode::repeat;
            sampler_address_mode address_mode_v = sampler_address_mode::repeat;
            sampler_address_mode address_mode_w = sampler_address_mode::repeat;

            bool enable_anisotropy = false;
            f32  max_anisotropy    = 0.f;

            border_color border_color = border_color::int_opaque_black;

            bool unnormalized_coordinates = false;

            bool              compare_enable    = false;
            compare_operation compare_operation = compare_operation::always;

            sampler_mipmap_mode mipmap_mode  = sampler_mipmap_mode::linear;
            f32                 mip_lod_bias = 0.f;

            f32 min_lod = 0.f;
            f32 max_lod = 0.f;
        };

        struct image_payload final {
            VmaAllocator      allocator  = nullptr;
            VmaAllocation     allocation = nullptr;
            math::uextent3    extent {};
            pixel_format      format = pixel_format::undefined;
            image_type        type   = image_type::t2d;
            image_create_flag flags {};
            sample_count_flag samples = sample_count_flag::c1;
            image_usage_flag  usages {};
            u32               layers     = 1u;
            u32               faces      = 1u;
            u32               mip_levels = 1u;
        };

        struct image_view_payload final {
            image_view_type         type = image_view_type::t2d;
            image_subresource_range subresource_range {};
        };

        using image_handle      = payload_device_handle<VkImage, image_payload>;
        using image_view_handle = payload_device_handle<VkImageView, image_view_payload>;
        using sampler_handle    = payload_device_handle<VkSampler, sampler_settings>;

        struct image_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto extent(this const auto& self) noexcept -> math::uextent3;

            [[nodiscard]]
            constexpr auto format(this const auto& self) noexcept -> pixel_format;

            [[nodiscard]]
            constexpr auto type(this const auto& self) noexcept -> image_type;

            [[nodiscard]]
            constexpr auto samples(this const auto& self) noexcept -> sample_count_flag;

            [[nodiscard]]
            constexpr auto layers(this const auto& self) noexcept -> u32;

            [[nodiscard]]
            constexpr auto faces(this const auto& self) noexcept -> u32;

            [[nodiscard]]
            constexpr auto mip_levels(this const auto& self) noexcept -> u32;

            [[nodiscard]]
            constexpr auto usages(this const auto& self) noexcept -> image_usage_flag;

            [[nodiscard]]
            constexpr auto allocation(this const auto& self) noexcept -> VmaAllocation;
        };

        struct image_view_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto type(this const auto& self) noexcept -> image_view_type;

            [[nodiscard]]
            constexpr auto subresource_range(this const auto& self) noexcept -> image_subresource_range;
        };

        struct sampler_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto settings(this const auto& self) noexcept -> sampler_settings;
        };

        inline constexpr auto destroy_image = +[](const image_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyImage(handle.device, handle.handle, nullptr);
            if (handle.payload.allocation != nullptr) vmaFreeMemory(handle.payload.allocator, handle.payload.allocation);
        };

        inline constexpr auto destroy_image_view = +[](const image_view_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyImageView(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_sampler = +[](const sampler_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroySampler(handle.device, handle.handle, nullptr);
        };

        using image_trait      = gpu_object_trait<image_handle, destroy_image, image_interface>;
        using image_view_trait = gpu_object_trait<image_view_handle, destroy_image_view, image_view_interface>;
        using sampler_trait    = gpu_object_trait<sampler_handle, destroy_sampler, sampler_interface>;

        namespace view {
            using image      = core::view<image_trait>;
            using image_view = core::view<image_view_trait>;
            using sampler    = core::view<sampler_trait>;
        } // namespace view

        class STORMKIT_GPU_API image: public owned<image_trait> {
          public:
            struct create_info {
                math::uextent3       extent {};
                pixel_format         format     = pixel_format::rgba8_unorm;
                image_type           type       = image_type::t2d;
                image_create_flag    flags      = image_create_flag::none;
                sample_count_flag    samples    = sample_count_flag::c1;
                image_usage_flag     usages     = image_usage_flag::sampled
                                                  | image_usage_flag::transfer_dst
                                                  | image_usage_flag::transfer_src;
                image_tiling         tiling     = image_tiling::optimal;
                memory_property_flag properties = memory_property_flag::device_local;

                u32 layers     = 1u;
                u32 mip_levels = 1u;
            };

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<image>;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<image>>;

          private:
            image(image_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        class STORMKIT_GPU_API image_view: public owned<image_view_trait> {
          public:
            struct create_info {
                view::image             image;
                image_view_type         type = image_view_type::t2d;
                image_subresource_range subresource_range {};
            };

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<image_view>;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<image_view>>;

          private:
            image_view(image_view_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        class STORMKIT_GPU_API sampler: public owned<sampler_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, const sampler_settings& settings) noexcept -> expected<sampler>;

            [[nodiscard]]
            static auto allocate(view::device device, const sampler_settings& settings) noexcept -> expected<heap_ptr<sampler>>;

          private:
            sampler(sampler_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        struct imagememory_barrier {
            access_flag src;
            access_flag dst;

            image_layout old_layout;
            image_layout new_layout;

            u32 src_queue_family_index = queue_family_ignored;
            u32 dst_queue_family_index = queue_family_ignored;

            view::image             image;
            image_subresource_range range;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const image& value) noexcept -> view::image;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::image& value) noexcept -> view::image;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const image_view& value) noexcept -> view::image_view;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::image_view& value) noexcept -> view::image_view;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const sampler& value) noexcept -> view::sampler;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::sampler& value) noexcept -> view::sampler;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::extent(this const auto& self) noexcept -> math::uextent3 {
        return self.handle().payload.extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::format(this const auto& self) noexcept -> pixel_format {
        return self.handle().payload.format;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::type(this const auto& self) noexcept -> image_type {
        return self.handle().payload.type;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::samples(this const auto& self) noexcept -> sample_count_flag {
        return self.handle().payload.samples;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::layers(this const auto& self) noexcept -> u32 {
        return self.handle().payload.layers;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::faces(this const auto& self) noexcept -> u32 {
        return self.handle().payload.faces;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::mip_levels(this const auto& self) noexcept -> u32 {
        return self.handle().payload.mip_levels;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::usages(this const auto& self) noexcept -> image_usage_flag {
        return self.handle().payload.usages;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_interface::allocation(this const auto& self) noexcept -> VmaAllocation {
        const auto handle = self.handle();

        EXPECTS(handle.payload.allocation != nullptr and handle.handle != VK_NULL_HANDLE);
        return handle.payload.allocation;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_view_interface::type(this const auto& self) noexcept -> image_view_type {
        return self.handle().payload.type;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto image_view_interface::subresource_range(this const auto& self) noexcept -> image_subresource_range {
        return self.handle().payload.subresource_range;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto sampler_interface::settings(this const auto& self) noexcept -> sampler_settings {
        return self.handle().payload;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const image& value) noexcept -> view::image {
        return view::image { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::image& value) noexcept -> view::image {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const image_view& value) noexcept -> view::image_view {
        return view::image_view { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::image_view& value) noexcept -> view::image_view {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const sampler& value) noexcept -> view::sampler {
        return view::sampler { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::sampler& value) noexcept -> view::sampler {
        return value;
    }
} // namespace stormkit::gpu
