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

module stormkit.gpu.core;

import std;

import stormkit.core;

namespace stdr = std::ranges;

namespace stormkit::gpu {
    namespace {
        constexpr auto VALIDATION_LAYERS = std::to_array<czstring>({ "VK_LAYER_KHRONOS_validation",
                                                                     // "VK_LAYER_LUNARG_api_dump",
                                                                     "VK_LAYER_LUNARG_monitor",
                                                                     "VK_LAYER_MESA_overlay" });

        constexpr auto
          STORMKIT_VK_VERSION = vk::make_version<i32>(config::major_version, config::minor_version, config::patch_version);

        constexpr auto BASE_EXTENSIONS = std::to_array<czstring>({ VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME
#if STORMKIT_OS_IS_MACOS or STORMKIT_OS_IS_IOS
                                                                   ,
                                                                   VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME
#endif
        });

        constexpr auto SURFACE_EXTENSIONS = std::to_array<czstring>({
          VK_KHR_SURFACE_EXTENSION_NAME,
          VK_KHR_GET_SURFACE_CAPABILITIES_2_EXTENSION_NAME
          // VK_EXT_SURFACE_MAINTENANCE_1_EXTENSION_NAME,
        });

        constexpr auto WSI_SURFACE_EXTENSIONS = std::to_array<czstring>({
#if STORMKIT_OS_IS_WINDOWS
          VK_KHR_WIN32_SURFACE_EXTENSION_NAME
#elif STORMKIT_OS_IS_LINUX
          VK_KHR_XCB_SURFACE_EXTENSION_NAME,
          VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME
#elif STORMKIT_OS_IS_MACOS
          VK_MVK_MACOS_SURFACE_EXTENSION_NAME
#elif STORMKIT_OS_IS_IOS
          VK_MVK_IOS_SURFACE_EXTENSION_NAME
#endif
        });

        /////////////////////////////////////
        /////////////////////////////////////
        auto create_instance(const instance::create_info& info) noexcept -> expected<VkInstance> {
            TryTo(available_extensions,
                  vk::enumerate_checked<VkExtensionProperties>(vkEnumerateInstanceExtensionProperties, nullptr));
            TryTo(available_layers, vk::enumerate_checked<VkLayerProperties>(vkEnumerateInstanceLayerProperties));

            const auto validation_layers = info.enable_validation_layers
                                             ? transform_if(
                                                 available_layers,
                                                 [](const auto& layer) static noexcept {
                                                     return stdr::contains(VALIDATION_LAYERS, string_view { layer.layerName });
                                                 },
                                                 [](const auto& layer) static noexcept { return layer.layerName; })
                                             : dynarray<czstring>();

            const auto instance_extensions = [&info] noexcept {
                auto e = concat(BASE_EXTENSIONS, SURFACE_EXTENSIONS, WSI_SURFACE_EXTENSIONS);
                if (info.enable_validation_layers) e.emplace_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
                return e;
            }();

            const auto missing_extensions = [&] noexcept {
                auto required_extensions = hash_set<string_view> { stdr::begin(instance_extensions),
                                                                   stdr::end(instance_extensions) };

                for (const auto& extension : available_extensions)
                    required_extensions.erase(string_view { extension.extensionName });

                return required_extensions;
            }();

            ensures(missing_extensions.empty(), "missing instance extensions!");

            const auto app_info = VkApplicationInfo {
                .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pNext              = nullptr,
                .pApplicationName   = stdr::data(info.application_name),
                .applicationVersion = info.application_version,
                .pEngineName        = "StormKit",
                .engineVersion      = STORMKIT_VK_VERSION,
                .apiVersion         = VK_API_VERSION_1_3,
            };

            const auto vk_create_info = VkInstanceCreateInfo {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .pNext = nullptr,
#if STORMKIT_OS_IS_MACOS or STORMKIT_OS_IS_IOS
                .flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR,
#else
                .flags = 0,
#endif
                .pApplicationInfo        = &app_info,
                .enabledLayerCount       = as<u32>(stdr::size(validation_layers)),
                .ppEnabledLayerNames     = stdr::data(validation_layers),
                .enabledExtensionCount   = as<u32>(stdr::size(instance_extensions)),
                .ppEnabledExtensionNames = stdr::data(instance_extensions),
            };

            TryTo(handle, vk::call_checked<VkInstance>(vkCreateInstance, &vk_create_info, nullptr));
            volkLoadInstanceOnly(handle);

            return handle;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    instance::instance(VkInstance handle) noexcept : owned<instance_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto instance::create() noexcept -> expected<instance> {
        return create(create_info {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto instance::create(const create_info& info) noexcept -> expected<instance> {
        TryTo(handle, create_instance(info));

        return instance { handle };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto instance::allocate() noexcept -> expected<heap_ptr<instance>> {
        return allocate(create_info {});
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto instance::allocate(const create_info& info) noexcept -> expected<heap_ptr<instance>> {
        TryTo(handle, create_instance(info));

        return { allocate_unsafe<instance>(handle) };
    }
} // namespace stormkit::gpu
