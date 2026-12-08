// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#if STORMKIT_OS_IS_LINUX
    #include <wayland-client.h>
    #include <xcb/xcb.h>
#elif STORMKIT_OS_IS_WINDOWS
    #include <stormkit/core/platform/windows.hpp>
#endif

#include <stormkit/gpu/api.hpp>
#define STORMKIT_DEFINE_VK_PLATFORM
#include <stormkit/gpu/vulkan.hpp>

module stormkit.gpu.core;

import std;

import stormkit.core;
import stormkit.wsi;

namespace stormkit::gpu {
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto create_surface_handle(view::instance instance, const wsi::window& window) noexcept -> expected<VkSurfaceKHR> {
            EXPECTS(window.is_open());

            const auto instance_handle = instance.handle();

#if STORMKIT_OS_IS_WINDOWS
            const auto create_surface = [&] noexcept {
                const auto create_info = VkWin32SurfaceCreateInfoKHR {
                    .sType     = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
                    .pNext     = nullptr,
                    .flags     = 0,
                    .hinstance = GetModuleHandleW(nullptr),
                    .hwnd      = std::bit_cast<HWND>(window.native_handle()),
                };
                return vk::call_checked<VkSurfaceKHR>(vkCreateWin32SurfaceKHR, instance_handle, &create_info, nullptr);
            };
#elif STORMKIT_OS_IS_MACOS
            const auto create_surface = [&] noexcept {
                const auto create_info = VkMacOSSurfaceCreateInfoMVK {
                    .sType = VK_STRUCTURE_TYPE_MACOS_SURFACE_CREATE_INFO_MVK,
                    .pNext = nullptr,
                    .flags = 0,
                    .pView = window.native_handle(),
                };
                return vk::call_checked<VkSurfaceKHR>(vkCreateMacOSSurfaceMVK, instance_handle, &create_info, nullptr);
            };
#elif STORMKIT_OS_IS_LINUX
            const auto make_wayland_surface = [&] noexcept {
                struct wayland_handles {
                    wl_display* display;
                    wl_surface* surface;
                };

                const auto* handles = std::bit_cast<const wayland_handles*>(window.native_handle());

                const auto create_info = VkWaylandSurfaceCreateInfoKHR {
                    .sType   = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR,
                    .pNext   = nullptr,
                    .flags   = 0,
                    .display = handles->display,
                    .surface = handles->surface,
                };
                return vk::call_checked<VkSurfaceKHR>(vkCreateWaylandSurfaceKHR, instance_handle, &create_info, nullptr);
            };
            const auto make_xcb_surface = [&] noexcept {
                struct xcb_handles {
                    xcb_connection_t* connection;
                    xcb_window_t      window;
                    void*             key_symbols;
                    void*             state;
                };

                const auto* handles = std::bit_cast<const xcb_handles*>(window.native_handle());

                const auto create_info = VkXcbSurfaceCreateInfoKHR {
                    .sType      = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR,
                    .pNext      = nullptr,
                    .flags      = 0,
                    .connection = handles->connection,
                    .window     = handles->window,
                };
                return vk::call_checked<VkSurfaceKHR>(vkCreateXcbSurfaceKHR, instance_handle, &create_info, nullptr);
            };

            const auto create_surface = [&window, &make_wayland_surface, &make_xcb_surface] noexcept {
                if (window.wm() == wsi::window_manager::wayland) return make_wayland_surface();

                return make_xcb_surface();
            };
#elif STORMKIT_OS_IS_IOS
            const auto create_surface = [&] noexcept {
                const auto create_info = VkIOSSurfaceCreateInfoMVK {
                    .sType = VK_STRUCTURE_TYPE_IOS_SURFACE_CREATE_INFO_MVK,
                    .pNext = nullptr,
                    .flags = 0,
                    .pView = window.native_handle(),
                };
                return vk::call_checked<VkSurfaceKHR>(vkCreateIOSSurfaceMVK, instance_handle, &create_info, nullptr);
            };
#else
            const auto create_surface = [] noexcept {
                assert(false, "this platform WSI is not supported!");
                return expected<VkSurfaceKHR> { std::unexpect, result::error_unknown };
            };
#endif

            return create_surface();
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    surface::surface(instance_handle<VkSurfaceKHR> handle) noexcept : owned<surface_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto surface::create_from_window(view::instance instance, const wsi::window& window) noexcept -> expected<surface> {
        TryTo(handle, create_surface_handle(instance, window));

        return surface {
            instance_handle<VkSurfaceKHR> { .instance = instance.handle(), .handle = handle }
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto surface::allocate_from_window(view::instance instance, const wsi::window& window) noexcept
      -> expected<heap_ptr<surface>> {
        TryTo(handle, create_surface_handle(instance, window));

        return { allocate_unsafe<surface>(instance_handle<VkSurfaceKHR> { .instance = instance.handle(), .handle = handle }) };
    }
} // namespace stormkit::gpu
