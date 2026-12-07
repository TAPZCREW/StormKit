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

export module stormkit.gpu.core:sync;

import std;

import stormkit.core;

import :vulkan;
import :base;
import :structs;
import :device;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        enum class fence_status {
            unsignaled,
            signaled,
        };

        struct fence_interface: gpu_object_interface {
            [[nodiscard]]
            auto status(this const auto& self) noexcept -> expected<fence_status>;

            [[nodiscard]]
            auto wait(this const auto&                 self,
                      const std::chrono::milliseconds& wait_for = std::chrono::milliseconds::max()) noexcept -> expected<result>;

            auto reset(this const auto& self) noexcept -> expected<void>;
        };

        struct semaphore_interface: gpu_object_interface {};

        inline constexpr auto destroy_fence = +[](const device_handle<VkFence>& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyFence(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_semaphore = +[](const device_handle<VkSemaphore>& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroySemaphore(handle.device, handle.handle, nullptr);
        };

        using fence_trait = gpu_object_trait<device_handle<VkFence>, destroy_fence, fence_interface>;

        using semaphore_trait = gpu_object_trait<device_handle<VkSemaphore>, destroy_semaphore, semaphore_interface>;

        class STORMKIT_GPU_API fence: public owned<fence_trait> {
          public:
            struct create_info {
                bool signaled = false;
            };

            [[nodiscard]]
            static auto create(view::device device) noexcept -> expected<fence>;

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<fence>;

            [[nodiscard]]
            static auto create_signaled(view::device device) noexcept -> expected<fence>;

            [[nodiscard]]
            static auto allocate(view::device device) noexcept -> expected<heap_ptr<fence>>;

            using fence_interface::reset;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<fence>>;

            [[nodiscard]]
            static auto allocate_signaled(view::device device) noexcept -> expected<heap_ptr<fence>>;

          private:
            fence(device_handle<VkFence> handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        class STORMKIT_GPU_API semaphore: public owned<semaphore_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device) noexcept -> expected<semaphore>;

            [[nodiscard]]
            static auto allocate(view::device device) noexcept -> expected<heap_ptr<semaphore>>;

          private:
            semaphore(device_handle<VkSemaphore> handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        namespace view {
            using fence     = core::view<fence_trait>;
            using semaphore = core::view<semaphore_trait>;
        } // namespace view

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const fence& value) noexcept -> view::fence;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::fence& value) noexcept -> view::fence;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const semaphore& value) noexcept -> view::semaphore;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::semaphore& value) noexcept -> view::semaphore;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto fence_interface::status(this const auto& self) noexcept -> expected<fence_status> {
        const auto handle = self.handle();

        TryTo(out,
              (vk::call_checked<VkResult, VK_SUCCESS, VK_TIMEOUT>(handle.table->vkGetFenceStatus, handle.device, handle.handle)));

        return out == VK_SUCCESS ? fence_status::signaled : fence_status::unsignaled;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto fence_interface::wait(this const auto& self, const std::chrono::milliseconds& wait_for) noexcept
      -> expected<result> {
        const auto handle = self.handle();

        TryTo(out,
              (vk::call_checked<VkResult,
                                VK_SUCCESS,
                                VK_TIMEOUT>(handle.table->vkWaitForFences,
                                            handle.device,
                                            1u,
                                            &handle.handle,
                                            true,
                                            as<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(wait_for).count()))));

        return as<result>(out);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto fence_interface::reset(this const auto& self) noexcept -> expected<void> {
        const auto handle = self.handle();

        Try(vk::call_checked(handle.table->vkResetFences, handle.device, 1u, &handle.handle));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const fence& value) noexcept -> view::fence {
        return view::fence { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::fence& value) noexcept -> view::fence {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const semaphore& value) noexcept -> view::semaphore {
        return view::semaphore { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::semaphore& value) noexcept -> view::semaphore {
        return value;
    }
} // namespace stormkit::gpu
