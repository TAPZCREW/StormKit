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

export module stormkit.gpu.resource:buffer;

import std;

import stormkit.core;
import stormkit.gpu.core;

namespace stdr = std::ranges;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct buffer_payload final {
            VmaAllocator         allocator  = nullptr;
            VmaAllocation        allocation = nullptr;
            buffer_usage_flag    usages {};
            memory_property_flag properties {};
            usize                size                = 0;
            bool                 persistently_mapped = false;
        };

        using buffer_handle = payload_device_handle<VkBuffer, buffer_payload>;

        struct buffer_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto usages(this const auto& self) noexcept -> buffer_usage_flag;

            [[nodiscard]]
            constexpr auto size(this const auto& self) noexcept -> usize;

            [[nodiscard]]
            constexpr auto memory_properties(this const auto& self) noexcept -> memory_property_flag;

            [[nodiscard]]
            constexpr auto is_persistently_mapped(this const auto& self) noexcept -> bool;

            [[nodiscard]]
            constexpr auto allocation(this const auto& self) noexcept -> VmaAllocation;

            [[nodiscard]]
            auto mapped(this const auto& self) noexcept -> bool;

            [[nodiscard]]
            auto data(this const auto& self) noexcept -> std::byte*;

            [[nodiscard]]
            auto data(this const auto& self, usize size) noexcept -> array_view<std::byte>;

            template<typename T>
            [[nodiscard]]
            auto data_as(this const auto& self) noexcept -> T*;

            [[nodiscard]]
            auto map(this const auto& self, ioffset offset) noexcept -> expected<std::byte*>;

            [[nodiscard]]
            auto map(this const auto& self, ioffset offset, usize size) noexcept -> expected<array_view<std::byte>>;

            template<typename T>
            [[nodiscard]]
            auto map_as(this const auto& self, ioffset offset) noexcept -> expected<T*>;

            auto flush(this const auto& self, ioffset offset, usize size) noexcept -> expected<void>;

            auto unmap(this const auto& self) noexcept -> void;

            auto upload(this const auto& self, array_view<const std::byte> data, ioffset offset = 0) noexcept -> expected<void>;

            template<typename T>
                requires(not stdr::range<T>)
            auto upload(this const auto& self, const T& data, ioffset offset = 0) noexcept -> expected<void>;
        };

        inline constexpr auto destroy_buffer = +[](const buffer_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyBuffer(handle.device, handle.handle, nullptr);
            if (handle.payload.allocation != nullptr) {
                if (handle.payload.persistently_mapped) vmaUnmapMemory(handle.payload.allocator, handle.payload.allocation);
                vmaFreeMemory(handle.payload.allocator, handle.payload.allocation);
            }
        };

        using buffer_trait = gpu_object_trait<buffer_handle, destroy_buffer, buffer_interface>;

        class STORMKIT_GPU_API buffer: public owned<buffer_trait> {
          public:
            struct create_info {
                buffer_usage_flag    usages {};
                usize                size       = 0;
                memory_property_flag properties = memory_property_flag::host_visible | memory_property_flag::host_coherent;

                bool persistently_mapped = false;
            };

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<buffer>;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<buffer>>;

          private:
            buffer(buffer_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        namespace view {
            using buffer = core::view<buffer_trait>;
        } // namespace view

        struct buffermemory_barrier {
            access_flag src;
            access_flag dst;

            u32 src_queue_family_index = queue_family_ignored;
            u32 dst_queue_family_index = queue_family_ignored;

            view::buffer buffer;
            usize        size;
            u64          offset = 0;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const buffer& value) noexcept -> view::buffer;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::buffer& value) noexcept -> view::buffer;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto buffer_interface::usages(this const auto& self) noexcept -> buffer_usage_flag {
        return self.handle().payload.usages;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto buffer_interface::size(this const auto& self) noexcept -> usize {
        return self.handle().payload.size;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto buffer_interface::memory_properties(this const auto& self) noexcept -> memory_property_flag {
        return self.handle().payload.properties;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto buffer_interface::is_persistently_mapped(this const auto& self) noexcept -> bool {
        return self.handle().payload.persistently_mapped;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto buffer_interface::allocation(this const auto& self) noexcept -> VmaAllocation {
        const auto handle = self.handle();

        EXPECTS(handle.payload.allocation != nullptr and handle.handle != VK_NULL_HANDLE);
        return handle.payload.allocation;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::mapped(this const auto& self) noexcept -> bool {
        const auto handle = self.handle();

        if (handle.payload.allocation == nullptr) return false;

        auto info = VmaAllocationInfo {};
        vmaGetAllocationInfo(handle.payload.allocator, handle.payload.allocation, &info);

        return info.pMappedData != nullptr;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::data(this const auto& self) noexcept -> std::byte* {
        const auto handle = self.handle();

        EXPECTS(handle.payload.allocation != nullptr);

        auto info = VmaAllocationInfo {};
        vmaGetAllocationInfo(handle.payload.allocator, handle.payload.allocation, &info);

        EXPECTS(info.pMappedData != nullptr);
        return std::bit_cast<std::byte*>(info.pMappedData);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::data(this const auto& self, usize size) noexcept -> array_view<std::byte> {
        return array_view<std::byte> { self.data(), size };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::data_as(this const auto& self) noexcept -> T* {
        return std::bit_cast<T*>(self.data());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::map(this const auto& self, ioffset offset) noexcept -> expected<std::byte*> {
        const auto handle = self.handle();

        EXPECTS(handle.payload.allocation != nullptr and handle.handle != VK_NULL_HANDLE);
        EXPECTS(offset < as<ioffset>(handle.payload.size));

        TryTo(ptr, vk::call_checked<void*>(vmaMapMemory, handle.payload.allocator, handle.payload.allocation));

        return std::bit_cast<std::byte*>(ptr) + offset;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::map(this const auto& self, ioffset offset, usize size) noexcept
      -> expected<array_view<std::byte>> {
        const auto handle = self.handle();

        EXPECTS(offset >= 0 and size <= handle.payload.size and as<usize>(offset) <= handle.payload.size - size);

        TryTo(ptr, self.map(offset));

        return {
            array_view<std::byte> { ptr, size }
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::map_as(this const auto& self, ioffset offset) noexcept -> expected<T*> {
        TryTo(ptr, self.map(offset));

        return { std::bit_cast<T*>(ptr) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::flush(this const auto& self, ioffset offset, usize size) noexcept -> expected<void> {
        const auto handle = self.handle();

        EXPECTS(handle.payload.allocation != nullptr and handle.handle != VK_NULL_HANDLE);
        EXPECTS(offset >= 0 and size <= handle.payload.size - as<usize>(offset));

        Try(vk::call_checked(vmaFlushAllocation, handle.payload.allocator, handle.payload.allocation, offset, size));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto buffer_interface::unmap(this const auto& self) noexcept -> void {
        const auto handle = self.handle();

        if (not self.mapped() or handle.payload.persistently_mapped) return;

        vmaUnmapMemory(handle.payload.allocator, handle.payload.allocation);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto buffer_interface::upload(this const auto& self, array_view<const std::byte> data, ioffset offset) noexcept
      -> expected<void> {
        const auto buffer_size = self.size();

        EXPECTS(offset >= 0 and stdr::size(data) <= buffer_size and as<usize>(offset) <= buffer_size - stdr::size(data));

        if (self.is_persistently_mapped()) {
            stdr::copy(data, self.data() + offset);
            return {};
        }

        TryTo(gpu_data, self.map(offset, stdr::size(data)));

        stdr::copy(data, stdr::begin(gpu_data));
        self.unmap();

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
        requires(not stdr::range<T>)
    STORMKIT_FORCE_INLINE
    auto buffer_interface::upload(this const auto& self, const T& data, ioffset offset) noexcept -> expected<void> {
        const auto bytes = array_view<const std::byte> { std::bit_cast<const std::byte*>(&data), sizeof(T) };

        return self.upload(bytes, offset);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const buffer& value) noexcept -> view::buffer {
        return view::buffer { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::buffer& value) noexcept -> view::buffer {
        return value;
    }
} // namespace stormkit::gpu
