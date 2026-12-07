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

export module stormkit.gpu.execution:swapchain;

import std;

import stormkit.core;
import stormkit.math;
import stormkit.gpu.core;
import stormkit.gpu.resource;

import :descriptors;

namespace stdr = std::ranges;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct next_image {
            result result = result::success;
            u32    id     = 0u;
        };

        struct swapchain_payload final {
            math::uextent2               extent {};
            pixel_format                 format      = pixel_format::undefined;
            u32                          image_count = 0u;
            const dynarray<view::image>* images      = nullptr;
        };

        using swapchain_handle = payload_device_handle<VkSwapchainKHR, swapchain_payload>;

        struct swapchain_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto extent(this const auto& self) noexcept -> math::uextent2;

            [[nodiscard]]
            constexpr auto format(this const auto& self) noexcept -> pixel_format;

            [[nodiscard]]
            constexpr auto images(this const auto& self) noexcept -> array_view<const view::image>;

            [[nodiscard]]
            auto acquire_next_image(this const auto&                 self,
                                    const std::chrono::milliseconds& wait_for,
                                    view::semaphore                  image_available) noexcept -> expected<next_image>;
        };

        inline constexpr auto destroy_swapchain = +[](const swapchain_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroySwapchainKHR(handle.device, handle.handle, nullptr);
        };

        using swapchain_trait = gpu_object_trait<swapchain_handle, destroy_swapchain, swapchain_interface>;

        namespace view {
            using swapchain = core::view<swapchain_trait>;
        } // namespace view

        class STORMKIT_GPU_API swapchain: public owned<swapchain_trait> {
          public:
            struct create_info {
                view::physical_device physical_device;
                view::surface         surface;
                math::uextent2        extent {};
                view::swapchain       old { swapchain_handle {} };
            };

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<swapchain>;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<swapchain>>;

          private:
            struct creation_result {
                swapchain_handle                handle;
                heap_ptr<dynarray<view::image>> images;
            };

            static auto do_create(view::device device, const create_info& info) noexcept -> expected<creation_result>;

            swapchain(swapchain_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<dynarray<view::image>> m_images;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const swapchain& value) noexcept -> view::swapchain;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::swapchain& value) noexcept -> view::swapchain;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto swapchain_interface::extent(this const auto& self) noexcept -> math::uextent2 {
        return self.handle().payload.extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto swapchain_interface::format(this const auto& self) noexcept -> pixel_format {
        return self.handle().payload.format;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto swapchain_interface::images(this const auto& self) noexcept -> array_view<const view::image> {
        const auto payload = self.handle().payload;

        EXPECTS(payload.images != nullptr);
        return array_view<const view::image> { payload.images->data(), payload.image_count };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto swapchain_interface::acquire_next_image(this const auto&                 self,
                                                 const std::chrono::milliseconds& wait_for,
                                                 view::semaphore image_available) noexcept -> expected<next_image> {
        const auto handle = self.handle();

        auto id = u32 { 0u };

        TryTo(out,
              (vk::call_checked<VkResult, VK_ERROR_OUT_OF_DATE_KHR, VK_SUBOPTIMAL_KHR>(
                handle.table->vkAcquireNextImageKHR,
                handle.device,
                handle.handle,
                as<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(wait_for).count()),
                image_available.native_handle(),
                nullptr,
                &id)));

        return next_image { .result = as<result>(out), .id = id };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const swapchain& value) noexcept -> view::swapchain {
        return view::swapchain { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::swapchain& value) noexcept -> view::swapchain {
        return value;
    }
} // namespace stormkit::gpu
