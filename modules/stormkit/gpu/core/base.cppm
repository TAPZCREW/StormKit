// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.core:base;

import std;

import stormkit.core;

import :meta;
import :structs;
import :vulkan;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::gpu {
    template<typename T>
    struct instance_handle final {
        VkInstance instance = VK_NULL_HANDLE;
        T          handle   = VK_NULL_HANDLE;

        constexpr auto operator==(const instance_handle& other) const noexcept -> bool;
        constexpr auto operator<=>(const instance_handle& other) const noexcept -> std::strong_ordering;

        constexpr operator T() const noexcept;
    };

    template<typename T>
    struct device_handle final {
        VkDevice               device = VK_NULL_HANDLE;
        const VolkDeviceTable* table  = nullptr;
        T                      handle = VK_NULL_HANDLE;

        constexpr auto operator==(const device_handle& other) const noexcept -> bool;
        constexpr auto operator<=>(const device_handle& other) const noexcept -> std::strong_ordering;

        constexpr operator T() const noexcept;
    };

    template<typename T, typename Payload>
    struct payload_device_handle final {
        VkDevice               device = VK_NULL_HANDLE;
        const VolkDeviceTable* table  = nullptr;
        T                      handle = VK_NULL_HANDLE;
        Payload                payload {};

        constexpr auto operator==(const payload_device_handle& other) const noexcept -> bool;
        constexpr auto operator<=>(const payload_device_handle& other) const noexcept -> std::strong_ordering;

        constexpr operator T() const noexcept;
    };

    template<typename T, typename Payload>
    constexpr auto native_handle_of(const payload_device_handle<T, Payload>& handle) noexcept -> T;

    template<typename T>
    constexpr auto native_handle_of(const instance_handle<T>& handle) noexcept -> T;

    template<typename T>
    constexpr auto native_handle_of(const device_handle<T>& handle) noexcept -> T;

    template<typename T>
    constexpr auto native_handle_of(const T& handle) noexcept -> T;

    template<typename T>
    inline constexpr auto noop_deleter = +[](const T&) noexcept {};

    template<typename T, auto Deleter, typename Interface = void>
    struct gpu_object_trait {
        using element_type   = T;
        using interface_type = Interface;

        static constexpr auto null_handle = T {};
        static constexpr auto deleter     = Deleter;
    };

    struct gpu_object_interface {
        [[nodiscard]]
        constexpr auto native_handle(this const auto& self) noexcept -> decltype(auto);
    };
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto instance_handle<T>::operator==(const instance_handle& other) const noexcept -> bool {
        return instance == other.instance and handle == other.handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto instance_handle<T>::operator<=>(const instance_handle& other) const noexcept -> std::strong_ordering {
        return std::tie(instance, handle) <=> std::tie(other.instance, other.handle);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr instance_handle<T>::operator T() const noexcept {
        return handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto device_handle<T>::operator==(const device_handle& other) const noexcept -> bool {
        return handle == other.handle and device == other.device;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto device_handle<T>::operator<=>(const device_handle& other) const noexcept -> std::strong_ordering {
        return std::tie(handle, device) <=> std::tie(other.handle, other.device);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr device_handle<T>::operator T() const noexcept {
        return handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T, typename Payload>
    STORMKIT_FORCE_INLINE
    constexpr auto payload_device_handle<T, Payload>::operator==(const payload_device_handle& other) const noexcept -> bool {
        return handle == other.handle and device == other.device;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T, typename Payload>
    STORMKIT_FORCE_INLINE
    constexpr auto payload_device_handle<T, Payload>::operator<=>(const payload_device_handle& other) const noexcept
      -> std::strong_ordering {
        return std::tie(handle, device) <=> std::tie(other.handle, other.device);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T, typename Payload>
    STORMKIT_FORCE_INLINE
    constexpr payload_device_handle<T, Payload>::operator T() const noexcept {
        return handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T, typename Payload>
    STORMKIT_FORCE_INLINE
    constexpr auto native_handle_of(const payload_device_handle<T, Payload>& handle) noexcept -> T {
        return handle.handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto native_handle_of(const instance_handle<T>& handle) noexcept -> T {
        return handle.handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto native_handle_of(const device_handle<T>& handle) noexcept -> T {
        return handle.handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE
    constexpr auto native_handle_of(const T& handle) noexcept -> T {
        return handle;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto gpu_object_interface::native_handle(this const auto& self) noexcept -> decltype(auto) {
        return native_handle_of(self.handle());
    }
} // namespace stormkit::gpu
