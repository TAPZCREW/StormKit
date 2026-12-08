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

export module stormkit.gpu.core:device;

import std;

import stormkit.core;

import :vulkan;
import :base;
import :structs;
import :instance;

namespace stdr = std::ranges;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct device_interface: gpu_object_interface {
            auto wait_idle(this const auto& self) noexcept -> expected<void>;

            template<typename Fence_view>
            auto wait_for_fence(this const auto&                 self,
                                const Fence_view&                fence,
                                const std::chrono::milliseconds& timeout = std::chrono::milliseconds::max()) noexcept
              -> expected<result>;

            template<typename Fence_range>
            auto wait_for_fences(this const auto&                 self,
                                 const Fence_range&               fences,
                                 bool                             wait_all = true,
                                 const std::chrono::milliseconds& timeout  = std::chrono::milliseconds::max()) noexcept
              -> expected<result>;

            template<typename Fence_view>
            auto reset_fence(this const auto& self, const Fence_view& fence) noexcept -> expected<void>;

            template<typename Fence_range>
            auto reset_fences(this const auto& self, const Fence_range& fences) noexcept -> expected<void>;

            auto set_object_name(this const auto& self, u64 object, debug_object_type type, string_view name) noexcept
              -> expected<void>;

            template<typename T>
                requires(requires(const T& value) { value.handle(); })
            auto set_object_name(this const auto& self, const T& value, debug_object_type type, string_view name) noexcept
              -> expected<void>;

            [[nodiscard]]
            constexpr auto device_table(this const auto& self) noexcept -> const VolkDeviceTable&;

            [[nodiscard]]
            constexpr auto allocator(this const auto& self) noexcept -> VmaAllocator;
        };

        namespace vk {
            STORMKIT_GPU_API
            auto imgui_vk_loader(const char* func_name, void* user_data) noexcept -> PFN_vkVoidFunction;
        } // namespace vk

        struct device_payload final {
            VmaAllocator allocator = nullptr;
        };

        using device_element = payload_device_handle<VkDevice, device_payload>;

        inline constexpr auto destroy_device = +[](const device_element& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyDevice(handle.handle, nullptr);
        };

        using device_trait = gpu_object_trait<device_element, destroy_device, device_interface>;

        class STORMKIT_GPU_API device: public owned<device_trait> {
          public:
            struct create_info {
                bool enable_swapchain  = true;
                bool enable_raytracing = false;
            };

            ~device() noexcept;

            device(device&&) noexcept = default;
            device(const device&)     = delete;

            [[nodiscard]]
            static auto create(view::physical_device physical_device) noexcept -> expected<device>;

            [[nodiscard]]
            static auto create(view::physical_device physical_device, const create_info& info) noexcept -> expected<device>;

            [[nodiscard]]
            static auto allocate(view::physical_device physical_device) noexcept -> expected<heap_ptr<device>>;

            [[nodiscard]]
            static auto allocate(view::physical_device physical_device, const create_info& info) noexcept
              -> expected<heap_ptr<device>>;

            [[nodiscard]]
            auto queue_entries() const noexcept -> const dynarray<queue_entry>&;

          private:
            struct creation_result {
                device_element            handle;
                heap_ptr<VolkDeviceTable> table;
                dynarray<queue_entry>     entries;
            };

            static auto do_create(view::physical_device physical_device, const create_info& info) noexcept
              -> expected<creation_result>;

            device(device_element handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<VolkDeviceTable> m_table;
            dynarray<queue_entry>     m_queue_entries;
        };

        namespace view {
            using device = core::view<device_trait>;
        } // namespace view

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const device& value) noexcept -> view::device;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::device& value) noexcept -> view::device;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto device_interface::wait_idle(this const auto& self) noexcept -> expected<void> {
        const auto handle = self.handle();

        Try(vk::call_checked(handle.table->vkDeviceWaitIdle, handle.handle));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Fence_range>
    auto device_interface::wait_for_fences(this const auto&                 self,
                                           const Fence_range&               fences,
                                           bool                             wait_all,
                                           const std::chrono::milliseconds& timeout) noexcept -> expected<result> {
        const auto handle = self.handle();

        auto vk_fences = dynarray<VkFence> {};
        for (const auto& fence : fences) vk_fences.emplace_back(native_handle_of(fence.handle()));

        TryTo(out,
              (vk::call_checked<VkResult,
                                VK_SUCCESS,
                                VK_NOT_READY>(handle.table->vkWaitForFences,
                                              handle.device,
                                              as<u32>(vk_fences.size()),
                                              stdr::data(vk_fences),
                                              wait_all,
                                              as<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(timeout).count()))));

        return as<result>(out);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Fence_view>
    STORMKIT_FORCE_INLINE
    auto device_interface::wait_for_fence(this const auto&                 self,
                                          const Fence_view&                fence,
                                          const std::chrono::milliseconds& timeout) noexcept -> expected<result> {
        return self.wait_for_fences(make_array(fence), true, timeout);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Fence_range>
    inline auto device_interface::reset_fences(this const auto& self, const Fence_range& fences) noexcept -> expected<void> {
        const auto handle = self.handle();

        auto vk_fences = dynarray<VkFence> {};
        for (const auto& fence : fences) vk_fences.emplace_back(native_handle_of(fence.handle()));

        Try(vk::call_checked(handle.table->vkResetFences, handle.device, as<u32>(vk_fences.size()), stdr::data(vk_fences)));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Fence_view>
    STORMKIT_FORCE_INLINE
    auto device_interface::reset_fence(this const auto& self, const Fence_view& fence) noexcept -> expected<void> {
        return self.reset_fences(make_array(fence));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto device_interface::set_object_name(this const auto& self, u64 object, debug_object_type type, string_view name) noexcept
      -> expected<void> {
        if (not vkSetDebugUtilsObjectNameEXT) return {};

        const auto name_buf = string { name };

        const auto info = VkDebugUtilsObjectNameInfoEXT {
            .sType        = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
            .pNext        = nullptr,
            .objectType   = as<VkObjectType>(as<u32>(type)),
            .objectHandle = object,
            .pObjectName  = name_buf.c_str(),
        };

        Try(vk::call_checked(vkSetDebugUtilsObjectNameEXT, self.handle().device, &info));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
        requires(requires(const T& value) { value.handle(); })
    STORMKIT_FORCE_INLINE
    inline auto device_interface::set_object_name(this const auto&  self,
                                                  const T&          value,
                                                  debug_object_type type,
                                                  string_view       name) noexcept -> expected<void> {
        return self.set_object_name(as<u64>(std::bit_cast<uptr>(native_handle_of(value.handle()))), type, name);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto device_interface::device_table(this const auto& self) noexcept -> const VolkDeviceTable& {
        return *self.handle().table;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto device_interface::allocator(this const auto& self) noexcept -> VmaAllocator {
        const auto allocator = self.handle().payload.allocator;

        EXPECTS(allocator != nullptr);
        return allocator;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto device::create(view::physical_device physical_device) noexcept -> expected<device> {
        return create(std::move(physical_device), {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto device::allocate(view::physical_device physical_device) noexcept -> expected<heap_ptr<device>> {
        return allocate(std::move(physical_device), {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto device::queue_entries() const noexcept -> const dynarray<queue_entry>& {
        return m_queue_entries;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const device& value) noexcept -> view::device {
        return view::device { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::device& value) noexcept -> view::device {
        return value;
    }
} // namespace stormkit::gpu
