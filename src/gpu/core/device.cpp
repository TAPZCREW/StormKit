// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

module stormkit.gpu.core;

import std;

import stormkit.core;

namespace stdr     = std::ranges;
namespace cmonadic = stormkit::core::monadic;

namespace stormkit::gpu {
    namespace {
        constexpr auto RAYTRACING_EXTENSIONS = std::to_array<
          czstring>({ VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
                      VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
                      VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME,
                      VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
                      VK_KHR_SPIRV_1_4_EXTENSION_NAME,
                      VK_KHR_SHADER_FLOAT_CONTROLS_EXTENSION_NAME,
                      VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME });

        constexpr auto BASE_EXTENSIONS = std::to_array<czstring>({ VK_KHR_MAINTENANCE_3_EXTENSION_NAME,
                                                                   VK_KHR_MAINTENANCE_4_EXTENSION_NAME,
                                                                   VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME });

        constexpr auto SWAPCHAIN_EXTENSIONS = std::to_array<czstring>({ VK_KHR_SWAPCHAIN_EXTENSION_NAME });

        /////////////////////////////////////
        /////////////////////////////////////
        auto vma_import_functions_from_volk(const VmaAllocatorCreateInfo* allocator_create_info,
                                            const VolkDeviceTable*        device_table,
                                            VmaVulkanFunctions*           vk_functions) noexcept -> VkResult {
            EXPECTS(allocator_create_info != nullptr);
            EXPECTS(allocator_create_info->instance != nullptr);
            EXPECTS(allocator_create_info->device != nullptr);

            std::memset(vk_functions, 0, sizeof(*vk_functions));

            const auto& src = *device_table;

#define COPY_GLOBAL_TO_VMA_FUNC(volk_name, vma_name) \
    if (!vk_functions->vma_name) vk_functions->vma_name = volk_name;

#define COPY_DEVICE_TO_VMA_FUNC(volk_name, vma_name) \
    if (!vk_functions->vma_name) vk_functions->vma_name = src.volk_name;

            COPY_GLOBAL_TO_VMA_FUNC(vkGetInstanceProcAddr, vkGetInstanceProcAddr)
            COPY_GLOBAL_TO_VMA_FUNC(vkGetDeviceProcAddr, vkGetDeviceProcAddr)
            COPY_GLOBAL_TO_VMA_FUNC(vkGetPhysicalDeviceProperties, vkGetPhysicalDeviceProperties)
            COPY_GLOBAL_TO_VMA_FUNC(vkGetPhysicalDeviceMemoryProperties, vkGetPhysicalDeviceMemoryProperties)

            COPY_DEVICE_TO_VMA_FUNC(vkAllocateMemory, vkAllocateMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkFreeMemory, vkFreeMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkMapMemory, vkMapMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkUnmapMemory, vkUnmapMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkFlushMappedMemoryRanges, vkFlushMappedMemoryRanges)
            COPY_DEVICE_TO_VMA_FUNC(vkInvalidateMappedMemoryRanges, vkInvalidateMappedMemoryRanges)
            COPY_DEVICE_TO_VMA_FUNC(vkBindBufferMemory, vkBindBufferMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkBindImageMemory, vkBindImageMemory)
            COPY_DEVICE_TO_VMA_FUNC(vkGetBufferMemoryRequirements, vkGetBufferMemoryRequirements)
            COPY_DEVICE_TO_VMA_FUNC(vkGetImageMemoryRequirements, vkGetImageMemoryRequirements)
            COPY_DEVICE_TO_VMA_FUNC(vkCreateBuffer, vkCreateBuffer)
            COPY_DEVICE_TO_VMA_FUNC(vkDestroyBuffer, vkDestroyBuffer)
            COPY_DEVICE_TO_VMA_FUNC(vkCreateImage, vkCreateImage)
            COPY_DEVICE_TO_VMA_FUNC(vkDestroyImage, vkDestroyImage)
            COPY_DEVICE_TO_VMA_FUNC(vkCmdCopyBuffer, vkCmdCopyBuffer)

#if defined(VK_VERSION_1_1)
            if (allocator_create_info->vulkanApiVersion >= VK_MAKE_VERSION(1, 1, 0)) {
                COPY_GLOBAL_TO_VMA_FUNC(vkGetPhysicalDeviceMemoryProperties2, vkGetPhysicalDeviceMemoryProperties2KHR)
                COPY_DEVICE_TO_VMA_FUNC(vkGetBufferMemoryRequirements2, vkGetBufferMemoryRequirements2KHR)
                COPY_DEVICE_TO_VMA_FUNC(vkGetImageMemoryRequirements2, vkGetImageMemoryRequirements2KHR)
                COPY_DEVICE_TO_VMA_FUNC(vkBindBufferMemory2, vkBindBufferMemory2KHR)
                COPY_DEVICE_TO_VMA_FUNC(vkBindImageMemory2, vkBindImageMemory2KHR)
            }
#endif

#if defined(VK_VERSION_1_3)
            if (allocator_create_info->vulkanApiVersion >= VK_MAKE_VERSION(1, 3, 0)) {
                COPY_DEVICE_TO_VMA_FUNC(vkGetDeviceBufferMemoryRequirements, vkGetDeviceBufferMemoryRequirements)
                COPY_DEVICE_TO_VMA_FUNC(vkGetDeviceImageMemoryRequirements, vkGetDeviceImageMemoryRequirements)
            }
#endif

#undef COPY_DEVICE_TO_VMA_FUNC
#undef COPY_GLOBAL_TO_VMA_FUNC

            return VK_SUCCESS;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    device::device(device_element handle) noexcept : owned<device_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    device::~device() noexcept {
        const auto handle = this->handle();

        if (handle.payload.allocator) vmaDestroyAllocator(handle.payload.allocator);

        destroy_device(handle);
        this->reset();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto device::do_create(view::physical_device physical_device, const create_info& info) noexcept -> expected<creation_result> {
        auto entries = dynarray<queue_entry> {};

        auto       i              = 0_u32;
        auto       priorities     = dynarray<dynarray<f32>> {};
        const auto queue_families = physical_device.queue_families();
        priorities.reserve(queue_families.size());
        const auto queue_create_infos = transform(queue_families, [&i, &priorities, &entries](const auto& family) noexcept {
            auto& priority = priorities.emplace_back();
            priority.resize(family.count, 1.f);

            entries.emplace_back(queue_entry { .id = i, .count = family.count, .flags = family.flags });

            return VkDeviceQueueCreateInfo {
                .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                .pNext            = nullptr,
                .flags            = 0,
                .queueFamilyIndex = i++,
                .queueCount       = family.count,
                .pQueuePriorities = stdr::data(priority),
            };
        });

        const auto device_api = physical_device.info();

        const auto enabled_1_0_features = init_by<VkPhysicalDeviceFeatures>([](auto& out) static noexcept {
            out.multiDrawIndirect = true;
            out.samplerAnisotropy = true;
        });

        const auto supports_1_2 = (device_api.api_major_version > 1u)
                                  or (device_api.api_major_version == 1u and device_api.api_minor_version >= 2u);
        const auto supports_1_3 = (device_api.api_major_version > 1u)
                                  or (device_api.api_major_version == 1u and device_api.api_minor_version >= 3u);

        auto enabled_1_2_features = std::optional<VkPhysicalDeviceVulkan12Features> {};
        auto enabled_1_3_features = std::optional<VkPhysicalDeviceVulkan13Features> {};

        if (supports_1_2)
            enabled_1_2_features = init_by<VkPhysicalDeviceVulkan12Features>([](auto& out) static noexcept {
                out.sType                                    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
                out.pNext                                    = nullptr;
                out.descriptorIndexing                       = true;
                out.descriptorBindingVariableDescriptorCount = true;
                out.runtimeDescriptorArray                   = true;
                out.bufferDeviceAddress                      = true;
            });

        if (supports_1_3)
            enabled_1_3_features = init_by<VkPhysicalDeviceVulkan13Features>([&enabled_1_2_features](auto& out) noexcept {
                out.sType            = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
                out.pNext            = enabled_1_2_features ? std::bit_cast<void*>(&*enabled_1_2_features) : nullptr;
                out.synchronization2 = true;
                out.dynamicRendering = true;
            });

        void* features_pnext = nullptr;
        if (enabled_1_3_features) features_pnext = std::bit_cast<void*>(&*enabled_1_3_features);
        else if (enabled_1_2_features)
            features_pnext = std::bit_cast<void*>(&*enabled_1_2_features);

        TryTo(device_extensions, physical_device.extensions());

        const auto available = [&device_extensions](const auto& extensions) noexcept {
            for (const auto& extension : extensions)
                if (stdr::none_of(device_extensions, [&extension](const auto& e) noexcept { return e == extension; }))
                    return false;

            return true;
        };

        const auto swapchain_available  = available(SWAPCHAIN_EXTENSIONS);
        const auto raytracing_available = available(RAYTRACING_EXTENSIONS);

        const auto extensions = [&] noexcept {
            auto e = dynarray<czstring> {};
            e.insert(e.end(), BASE_EXTENSIONS.begin(), BASE_EXTENSIONS.end());
            if (swapchain_available and info.enable_swapchain)
                e.insert(e.end(), SWAPCHAIN_EXTENSIONS.begin(), SWAPCHAIN_EXTENSIONS.end());
            if (raytracing_available and info.enable_raytracing)
                e.insert(e.end(), RAYTRACING_EXTENSIONS.begin(), RAYTRACING_EXTENSIONS.end());

            return e;
        }();

        const auto vk_create_info = VkDeviceCreateInfo {
            .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext                   = features_pnext,
            .flags                   = 0,
            .queueCreateInfoCount    = as<u32>(stdr::size(queue_create_infos)),
            .pQueueCreateInfos       = stdr::data(queue_create_infos),
            .enabledLayerCount       = 0,
            .ppEnabledLayerNames     = nullptr,
            .enabledExtensionCount   = as<u32>(stdr::size(extensions)),
            .ppEnabledExtensionNames = stdr::data(extensions),
            .pEnabledFeatures        = &enabled_1_0_features,
        };

        auto result = creation_result {};

        TryTo(vk_device, vk::call_checked<VkDevice>(vkCreateDevice, physical_device.handle().handle, &vk_create_info, nullptr));
        result.handle.device = vk_device;
        result.handle.handle = result.handle.device;
        result.table         = allocate_unsafe<VolkDeviceTable>();
        result.handle.table  = result.table.get();
        volkLoadDeviceTable(result.table.get(), result.handle.device);

        auto       device_owned = true;
        const auto device_guard = core::at_scope_exit_do([&] noexcept {
            if (device_owned) result.handle.table->vkDestroyDevice(result.handle.device, nullptr);
        });

        auto allocator_create_info = VmaAllocatorCreateInfo {
            .flags                          = 0,
            .physicalDevice                 = physical_device.handle().handle,
            .device                         = result.handle.device,
            .preferredLargeHeapBlockSize    = 0,
            .pAllocationCallbacks           = nullptr,
            .pDeviceMemoryCallbacks         = nullptr,
            .pHeapSizeLimit                 = nullptr,
            .pVulkanFunctions               = nullptr,
            .instance                       = physical_device.handle().instance,
            .vulkanApiVersion               = vk::make_version<i32>(1, 4, 0),
            .pTypeExternalMemoryHandleTypes = nullptr,
        };

        TryTo(vk_functions,
              vk::call_checked<VmaVulkanFunctions>(vma_import_functions_from_volk, &allocator_create_info, result.handle.table));

        allocator_create_info.pVulkanFunctions = &vk_functions;

        TryTo(allocator, vk::call_checked<VmaAllocator>(vmaCreateAllocator, &allocator_create_info));
        result.handle.payload.allocator = allocator;
        result.entries                  = std::move(entries);
        device_owned                    = false;

        return result;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto device::create(view::physical_device physical_device, const create_info& info) noexcept -> expected<device> {
        TryTo(result, do_create(physical_device, info));

        auto out            = device { std::move(result.handle) };
        out.m_table         = std::move(result.table);
        out.m_queue_entries = std::move(result.entries);

        return expected<device> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto device::allocate(view::physical_device physical_device, const create_info& info) noexcept -> expected<heap_ptr<device>> {
        TryTo(result, do_create(physical_device, info));

        auto out             = allocate_unsafe<device>(std::move(result.handle));
        out->m_table         = std::move(result.table);
        out->m_queue_entries = std::move(result.entries);

        return { std::move(out) };
    }

    namespace vk {
        /////////////////////////////////////
        /////////////////////////////////////
        auto imgui_vk_loader(const char* func_name_raw, void* user_data) noexcept -> PFN_vkVoidFunction {
            const auto  func_name = string_view { func_name_raw };
            const auto* dev       = std::bit_cast<const gpu::device*>(user_data);
            const auto& table     = dev->device_table();

            if (func_name == "vkAllocateCommandBuffers") return std::bit_cast<PFN_vkVoidFunction>(table.vkAllocateCommandBuffers);
            else if (func_name == "vkAllocateDescriptorSets")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAllocateDescriptorSets);
            else if (func_name == "vkAllocateMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAllocateMemory);
            else if (func_name == "vkBeginCommandBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBeginCommandBuffer);
            else if (func_name == "vkBindBufferMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindBufferMemory);
            else if (func_name == "vkBindImageMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindImageMemory);
            else if (func_name == "vkCmdBindDescriptorSets")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorSets);
            else if (func_name == "vkCmdBindIndexBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindIndexBuffer);
            else if (func_name == "vkCmdBindPipeline")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindPipeline);
            else if (func_name == "vkCmdBindVertexBuffers")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindVertexBuffers);
            else if (func_name == "vkCmdCopyBufferToImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBufferToImage);
            else if (func_name == "vkCmdDrawIndexed")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndexed);
            else if (func_name == "vkCmdPipelineBarrier")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPipelineBarrier);
            else if (func_name == "vkCmdPushConstants")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushConstants);
            else if (func_name == "vkCmdSetScissor")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetScissor);
            else if (func_name == "vkCmdSetViewport")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewport);
            else if (func_name == "vkCreateBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateBuffer);
            else if (func_name == "vkCreateCommandPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateCommandPool);
            else if (func_name == "vkCreateDescriptorPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDescriptorPool);
            else if (func_name == "vkCreateDescriptorSetLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDescriptorSetLayout);
            else if (func_name == "vkCreateFence")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateFence);
            else if (func_name == "vkCreateFramebuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateFramebuffer);
            else if (func_name == "vkCreateGraphicsPipelines")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateGraphicsPipelines);
            else if (func_name == "vkCreateImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateImage);
            else if (func_name == "vkCreateImageView")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateImageView);
            else if (func_name == "vkCreatePipelineLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreatePipelineLayout);
            else if (func_name == "vkCreateRenderPass")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateRenderPass);
            else if (func_name == "vkCreateSampler")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSampler);
            else if (func_name == "vkCreateSemaphore")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSemaphore);
            else if (func_name == "vkCreateShaderModule")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateShaderModule);
            else if (func_name == "vkCreateSwapchainKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSwapchainKHR);
            else if (func_name == "vkDestroyBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyBuffer);
            else if (func_name == "vkDestroyCommandPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyCommandPool);
            else if (func_name == "vkDestroyDescriptorPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDescriptorPool);
            else if (func_name == "vkDestroyDescriptorSetLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDescriptorSetLayout);
            else if (func_name == "vkDestroyFence")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyFence);
            else if (func_name == "vkDestroyFramebuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyFramebuffer);
            else if (func_name == "vkDestroyImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyImage);
            else if (func_name == "vkDestroyImageView")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyImageView);
            else if (func_name == "vkDestroyPipeline")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPipeline);
            else if (func_name == "vkDestroyPipelineLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPipelineLayout);
            else if (func_name == "vkDestroyRenderPass")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyRenderPass);
            else if (func_name == "vkDestroySampler")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroySampler);
            else if (func_name == "vkDestroySemaphore")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroySemaphore);
            else if (func_name == "vkDestroyShaderModule")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyShaderModule);
            else if (func_name == "vkDestroySurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkDestroySurfaceKHR);
            else if (func_name == "vkDestroySwapchainKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroySwapchainKHR);
            else if (func_name == "vkDeviceWaitIdle")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDeviceWaitIdle);
            else if (func_name == "vkEnumeratePhysicalDevices")
                return std::bit_cast<PFN_vkVoidFunction>(vkEnumeratePhysicalDevices);
            else if (func_name == "vkEndCommandBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkEndCommandBuffer);
            else if (func_name == "vkFlushMappedMemoryRanges")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkFlushMappedMemoryRanges);
            else if (func_name == "vkFreeCommandBuffers")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkFreeCommandBuffers);
            else if (func_name == "vkFreeDescriptorSets")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkFreeDescriptorSets);
            else if (func_name == "vkFreeMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkFreeMemory);
            else if (func_name == "vkGetBufferMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferMemoryRequirements);
            else if (func_name == "vkGetDeviceQueue")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceQueue);
            else if (func_name == "vkGetImageMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageMemoryRequirements);
            else if (func_name == "vkGetPhysicalDeviceProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceProperties);
            else if (func_name == "vkGetPhysicalDeviceMemoryProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceMemoryProperties);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceQueueFamilyProperties);
            else if (func_name == "vkGetPhysicalDeviceSurfaceCapabilitiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfaceFormatsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceSurfaceFormatsKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfacePresentModesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDeviceSurfacePresentModesKHR);
            else if (func_name == "vkGetSwapchainImagesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSwapchainImagesKHR);
            else if (func_name == "vkMapMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkMapMemory);
            else if (func_name == "vkQueueSubmit")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueSubmit);
            else if (func_name == "vkQueueWaitIdle")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueWaitIdle);
            else if (func_name == "vkResetCommandPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetCommandPool);
            else if (func_name == "vkResetFences")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetFences);
            else if (func_name == "vkUnmapMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUnmapMemory);
            else if (func_name == "vkUpdateDescriptorSets")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateDescriptorSets);
            else if (func_name == "vkWaitForFences")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWaitForFences);
            else if (func_name == "vkCmdBeginRendering")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginRendering);
            else if (func_name == "vkCmdEndRendering")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRendering);
            else if (func_name == "vkCmdBeginRenderingKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginRenderingKHR);
            else if (func_name == "vkCmdEndRenderingKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRenderingKHR);

            else if (func_name == "vkCmdBeginQuery")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginQuery);
            else if (func_name == "vkCmdBeginRenderPass")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginRenderPass);
            else if (func_name == "vkCmdBlitImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBlitImage);
            else if (func_name == "vkCmdClearAttachments")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdClearAttachments);
            else if (func_name == "vkCmdClearColorImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdClearColorImage);
            else if (func_name == "vkCmdClearDepthStencilImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdClearDepthStencilImage);
            else if (func_name == "vkCmdCopyBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBuffer);
            else if (func_name == "vkCmdCopyImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImage);
            else if (func_name == "vkCmdCopyImageToBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImageToBuffer);
            else if (func_name == "vkCmdCopyQueryPoolResults")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyQueryPoolResults);
            else if (func_name == "vkCmdDispatch")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatch);
            else if (func_name == "vkCmdDispatchIndirect")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatchIndirect);
            else if (func_name == "vkCmdDraw")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDraw);
            else if (func_name == "vkCmdDrawIndexedIndirect")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndexedIndirect);
            else if (func_name == "vkCmdDrawIndirect")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndirect);
            else if (func_name == "vkCmdEndQuery")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndQuery);
            else if (func_name == "vkCmdEndRenderPass")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRenderPass);
            else if (func_name == "vkCmdExecuteCommands")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdExecuteCommands);
            else if (func_name == "vkCmdFillBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdFillBuffer);
            else if (func_name == "vkCmdNextSubpass")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdNextSubpass);
            else if (func_name == "vkCmdResetEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResetEvent);
            else if (func_name == "vkCmdResetQueryPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResetQueryPool);
            else if (func_name == "vkCmdResolveImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResolveImage);
            else if (func_name == "vkCmdSetBlendConstants")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetBlendConstants);
            else if (func_name == "vkCmdSetDepthBias")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBias);
            else if (func_name == "vkCmdSetDepthBounds")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBounds);
            else if (func_name == "vkCmdSetEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetEvent);
            else if (func_name == "vkCmdSetLineWidth")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineWidth);
            else if (func_name == "vkCmdSetStencilCompareMask")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilCompareMask);
            else if (func_name == "vkCmdSetStencilReference")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilReference);
            else if (func_name == "vkCmdSetStencilWriteMask")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilWriteMask);
            else if (func_name == "vkCmdUpdateBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdUpdateBuffer);
            else if (func_name == "vkCmdWaitEvents")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWaitEvents);
            else if (func_name == "vkCmdWriteTimestamp")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteTimestamp);
            else if (func_name == "vkCreateBufferView")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateBufferView);
            else if (func_name == "vkCreateComputePipelines")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateComputePipelines);
            else if (func_name == "vkCreateEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateEvent);
            else if (func_name == "vkCreatePipelineCache")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreatePipelineCache);
            else if (func_name == "vkCreateQueryPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateQueryPool);
            else if (func_name == "vkDestroyBufferView")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyBufferView);
            else if (func_name == "vkDestroyDevice")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDevice);
            else if (func_name == "vkDestroyEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyEvent);
            else if (func_name == "vkDestroyPipelineCache")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPipelineCache);
            else if (func_name == "vkDestroyQueryPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyQueryPool);
            else if (func_name == "vkGetDeviceMemoryCommitment")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceMemoryCommitment);
            else if (func_name == "vkGetEventStatus")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetEventStatus);
            else if (func_name == "vkGetFenceStatus")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetFenceStatus);
            else if (func_name == "vkGetImageSparseMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSparseMemoryRequirements);
            else if (func_name == "vkGetImageSubresourceLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSubresourceLayout);
            else if (func_name == "vkGetPipelineCacheData")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineCacheData);
            else if (func_name == "vkGetQueryPoolResults")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetQueryPoolResults);
            else if (func_name == "vkGetRenderAreaGranularity")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRenderAreaGranularity);
            else if (func_name == "vkInvalidateMappedMemoryRanges")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkInvalidateMappedMemoryRanges);
            else if (func_name == "vkMergePipelineCaches")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkMergePipelineCaches);
            else if (func_name == "vkQueueBindSparse")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueBindSparse);
            else if (func_name == "vkResetCommandBuffer")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetCommandBuffer);
            else if (func_name == "vkResetDescriptorPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetDescriptorPool);
            else if (func_name == "vkResetEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetEvent);
            else if (func_name == "vkSetEvent")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetEvent);
            else if (func_name == "vkBindBufferMemory2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindBufferMemory2);
            else if (func_name == "vkBindImageMemory2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindImageMemory2);
            else if (func_name == "vkCmdDispatchBase")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatchBase);
            else if (func_name == "vkCmdSetDeviceMask")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDeviceMask);
            else if (func_name == "vkCreateDescriptorUpdateTemplate")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDescriptorUpdateTemplate);
            else if (func_name == "vkCreateSamplerYcbcrConversion")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSamplerYcbcrConversion);
            else if (func_name == "vkDestroyDescriptorUpdateTemplate")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDescriptorUpdateTemplate);
            else if (func_name == "vkDestroySamplerYcbcrConversion")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroySamplerYcbcrConversion);
            else if (func_name == "vkGetBufferMemoryRequirements2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferMemoryRequirements2);
            else if (func_name == "vkGetDescriptorSetLayoutSupport")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetLayoutSupport);
            else if (func_name == "vkGetDeviceGroupPeerMemoryFeatures")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceGroupPeerMemoryFeatures);
            else if (func_name == "vkGetDeviceQueue2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceQueue2);
            else if (func_name == "vkGetImageMemoryRequirements2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageMemoryRequirements2);
            else if (func_name == "vkGetImageSparseMemoryRequirements2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSparseMemoryRequirements2);
            else if (func_name == "vkTrimCommandPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkTrimCommandPool);
            else if (func_name == "vkUpdateDescriptorSetWithTemplate")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateDescriptorSetWithTemplate);
            else if (func_name == "vkCmdBeginRenderPass2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginRenderPass2);
            else if (func_name == "vkCmdDrawIndexedIndirectCount")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndexedIndirectCount);
            else if (func_name == "vkCmdDrawIndirectCount")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndirectCount);
            else if (func_name == "vkCmdEndRenderPass2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRenderPass2);
            else if (func_name == "vkCmdNextSubpass2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdNextSubpass2);
            else if (func_name == "vkCreateRenderPass2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateRenderPass2);
            else if (func_name == "vkGetBufferDeviceAddress")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferDeviceAddress);
            else if (func_name == "vkGetBufferOpaqueCaptureAddress")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferOpaqueCaptureAddress);
            else if (func_name == "vkGetDeviceMemoryOpaqueCaptureAddress")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceMemoryOpaqueCaptureAddress);
            else if (func_name == "vkGetSemaphoreCounterValue")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSemaphoreCounterValue);
            else if (func_name == "vkResetQueryPool")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetQueryPool);
            else if (func_name == "vkSignalSemaphore")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSignalSemaphore);
            else if (func_name == "vkWaitSemaphores")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWaitSemaphores);
            else if (func_name == "vkCmdBindVertexBuffers2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindVertexBuffers2);
            else if (func_name == "vkCmdBlitImage2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBlitImage2);
            else if (func_name == "vkCmdCopyBuffer2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBuffer2);
            else if (func_name == "vkCmdCopyBufferToImage2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBufferToImage2);
            else if (func_name == "vkCmdCopyImage2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImage2);
            else if (func_name == "vkCmdCopyImageToBuffer2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImageToBuffer2);
            else if (func_name == "vkCmdPipelineBarrier2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPipelineBarrier2);
            else if (func_name == "vkCmdResetEvent2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResetEvent2);
            else if (func_name == "vkCmdResolveImage2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResolveImage2);
            else if (func_name == "vkCmdSetCullMode")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCullMode);
            else if (func_name == "vkCmdSetDepthBiasEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBiasEnable);
            else if (func_name == "vkCmdSetDepthBoundsTestEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBoundsTestEnable);
            else if (func_name == "vkCmdSetDepthCompareOp")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthCompareOp);
            else if (func_name == "vkCmdSetDepthTestEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthTestEnable);
            else if (func_name == "vkCmdSetDepthWriteEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthWriteEnable);
            else if (func_name == "vkCmdSetEvent2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetEvent2);
            else if (func_name == "vkCmdSetFrontFace")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetFrontFace);
            else if (func_name == "vkCmdSetPrimitiveRestartEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPrimitiveRestartEnable);
            else if (func_name == "vkCmdSetPrimitiveTopology")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPrimitiveTopology);
            else if (func_name == "vkCmdSetRasterizerDiscardEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRasterizerDiscardEnable);
            else if (func_name == "vkCmdSetScissorWithCount")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetScissorWithCount);
            else if (func_name == "vkCmdSetStencilOp")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilOp);
            else if (func_name == "vkCmdSetStencilTestEnable")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilTestEnable);
            else if (func_name == "vkCmdSetViewportWithCount")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportWithCount);
            else if (func_name == "vkCmdWaitEvents2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWaitEvents2);
            else if (func_name == "vkCmdWriteTimestamp2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteTimestamp2);
            else if (func_name == "vkCreatePrivateDataSlot")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreatePrivateDataSlot);
            else if (func_name == "vkDestroyPrivateDataSlot")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPrivateDataSlot);
            else if (func_name == "vkGetDeviceBufferMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceBufferMemoryRequirements);
            else if (func_name == "vkGetDeviceImageMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageMemoryRequirements);
            else if (func_name == "vkGetDeviceImageSparseMemoryRequirements")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageSparseMemoryRequirements);
            else if (func_name == "vkGetPrivateData")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPrivateData);
            else if (func_name == "vkQueueSubmit2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueSubmit2);
            else if (func_name == "vkSetPrivateData")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetPrivateData);
            else if (func_name == "vkCmdBindDescriptorSets2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorSets2);
            else if (func_name == "vkCmdBindIndexBuffer2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindIndexBuffer2);
            else if (func_name == "vkCmdPushConstants2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushConstants2);
            else if (func_name == "vkCmdPushDescriptorSet")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSet);
            else if (func_name == "vkCmdPushDescriptorSet2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSet2);
            else if (func_name == "vkCmdPushDescriptorSetWithTemplate")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSetWithTemplate);
            else if (func_name == "vkCmdPushDescriptorSetWithTemplate2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSetWithTemplate2);
            else if (func_name == "vkCmdSetLineStipple")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineStipple);
            else if (func_name == "vkCmdSetRenderingAttachmentLocations")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRenderingAttachmentLocations);
            else if (func_name == "vkCmdSetRenderingInputAttachmentIndices")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRenderingInputAttachmentIndices);
            else if (func_name == "vkCopyImageToImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyImageToImage);
            else if (func_name == "vkCopyImageToMemory")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyImageToMemory);
            else if (func_name == "vkCopyMemoryToImage")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMemoryToImage);
            else if (func_name == "vkGetDeviceImageSubresourceLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageSubresourceLayout);
            else if (func_name == "vkGetImageSubresourceLayout2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSubresourceLayout2);
            else if (func_name == "vkGetRenderingAreaGranularity")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRenderingAreaGranularity);
            else if (func_name == "vkMapMemory2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkMapMemory2);
            else if (func_name == "vkTransitionImageLayout")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkTransitionImageLayout);
            else if (func_name == "vkUnmapMemory2")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUnmapMemory2);
            else if (func_name == "vkAntiLagUpdateAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAntiLagUpdateAMD);
            else if (func_name == "vkCmdWriteBufferMarkerAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteBufferMarkerAMD);
            else if (func_name == "vkCmdWriteBufferMarker2AMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteBufferMarker2AMD);
            else if (func_name == "vkSetLocalDimmingAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetLocalDimmingAMD);
            else if (func_name == "vkCmdDrawIndexedIndirectCountAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndexedIndirectCountAMD);
            else if (func_name == "vkCmdDrawIndirectCountAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndirectCountAMD);
            else if (func_name == "vkGetShaderInfoAMD")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetShaderInfoAMD);
            else if (func_name == "vkBindDataGraphPipelineSessionMemoryARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindDataGraphPipelineSessionMemoryARM);
            else if (func_name == "vkCmdDispatchDataGraphARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatchDataGraphARM);
            else if (func_name == "vkCreateDataGraphPipelineSessionARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDataGraphPipelineSessionARM);
            else if (func_name == "vkCreateDataGraphPipelinesARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDataGraphPipelinesARM);
            else if (func_name == "vkDestroyDataGraphPipelineSessionARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDataGraphPipelineSessionARM);
            else if (func_name == "vkGetDataGraphPipelineAvailablePropertiesARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDataGraphPipelineAvailablePropertiesARM);
            else if (func_name == "vkGetDataGraphPipelinePropertiesARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDataGraphPipelinePropertiesARM);
            else if (func_name == "vkGetDataGraphPipelineSessionBindPointRequirementsARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDataGraphPipelineSessionBindPointRequirementsARM);
            else if (func_name == "vkGetDataGraphPipelineSessionMemoryRequirementsARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDataGraphPipelineSessionMemoryRequirementsARM);
            else if (func_name == "vkBindTensorMemoryARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindTensorMemoryARM);
            else if (func_name == "vkCmdCopyTensorARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyTensorARM);
            else if (func_name == "vkCreateTensorARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateTensorARM);
            else if (func_name == "vkCreateTensorViewARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateTensorViewARM);
            else if (func_name == "vkDestroyTensorARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyTensorARM);
            else if (func_name == "vkDestroyTensorViewARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyTensorViewARM);
            else if (func_name == "vkGetDeviceTensorMemoryRequirementsARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceTensorMemoryRequirementsARM);
            else if (func_name == "vkGetTensorMemoryRequirementsARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetTensorMemoryRequirementsARM);
            else if (func_name == "vkGetTensorOpaqueCaptureDescriptorDataARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetTensorOpaqueCaptureDescriptorDataARM);
            else if (func_name == "vkGetTensorViewOpaqueCaptureDescriptorDataARM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetTensorViewOpaqueCaptureDescriptorDataARM);
            else if (func_name == "vkCmdSetAttachmentFeedbackLoopEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetAttachmentFeedbackLoopEnableEXT);
            else if (func_name == "vkGetBufferDeviceAddressEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferDeviceAddressEXT);
            else if (func_name == "vkGetCalibratedTimestampsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetCalibratedTimestampsEXT);
            else if (func_name == "vkCmdSetColorWriteEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetColorWriteEnableEXT);
            else if (func_name == "vkCmdBeginConditionalRenderingEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginConditionalRenderingEXT);
            else if (func_name == "vkCmdEndConditionalRenderingEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndConditionalRenderingEXT);
            else if (func_name == "vkCmdBeginCustomResolveEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginCustomResolveEXT);
            else if (func_name == "vkCmdDebugMarkerBeginEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDebugMarkerBeginEXT);
            else if (func_name == "vkCmdDebugMarkerEndEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDebugMarkerEndEXT);
            else if (func_name == "vkCmdDebugMarkerInsertEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDebugMarkerInsertEXT);
            else if (func_name == "vkDebugMarkerSetObjectNameEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDebugMarkerSetObjectNameEXT);
            else if (func_name == "vkDebugMarkerSetObjectTagEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDebugMarkerSetObjectTagEXT);
            else if (func_name == "vkCmdSetDepthBias2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBias2EXT);
            else if (func_name == "vkCmdBindDescriptorBufferEmbeddedSamplersEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorBufferEmbeddedSamplersEXT);
            else if (func_name == "vkCmdBindDescriptorBuffersEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorBuffersEXT);
            else if (func_name == "vkCmdSetDescriptorBufferOffsetsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDescriptorBufferOffsetsEXT);
            else if (func_name == "vkGetBufferOpaqueCaptureDescriptorDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferOpaqueCaptureDescriptorDataEXT);
            else if (func_name == "vkGetDescriptorEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorEXT);
            else if (func_name == "vkGetDescriptorSetLayoutBindingOffsetEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetLayoutBindingOffsetEXT);
            else if (func_name == "vkGetDescriptorSetLayoutSizeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetLayoutSizeEXT);
            else if (func_name == "vkGetImageOpaqueCaptureDescriptorDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageOpaqueCaptureDescriptorDataEXT);
            else if (func_name == "vkGetImageViewOpaqueCaptureDescriptorDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageViewOpaqueCaptureDescriptorDataEXT);
            else if (func_name == "vkGetSamplerOpaqueCaptureDescriptorDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSamplerOpaqueCaptureDescriptorDataEXT);
            else if (func_name == "vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetAccelerationStructureOpaqueCaptureDescriptorDataEXT);
            else if (func_name == "vkGetDeviceFaultInfoEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceFaultInfoEXT);
            else if (func_name == "vkCmdExecuteGeneratedCommandsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdExecuteGeneratedCommandsEXT);
            else if (func_name == "vkCmdPreprocessGeneratedCommandsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPreprocessGeneratedCommandsEXT);
            else if (func_name == "vkCreateIndirectCommandsLayoutEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateIndirectCommandsLayoutEXT);
            else if (func_name == "vkCreateIndirectExecutionSetEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateIndirectExecutionSetEXT);
            else if (func_name == "vkDestroyIndirectCommandsLayoutEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyIndirectCommandsLayoutEXT);
            else if (func_name == "vkDestroyIndirectExecutionSetEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyIndirectExecutionSetEXT);
            else if (func_name == "vkGetGeneratedCommandsMemoryRequirementsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetGeneratedCommandsMemoryRequirementsEXT);
            else if (func_name == "vkUpdateIndirectExecutionSetPipelineEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateIndirectExecutionSetPipelineEXT);
            else if (func_name == "vkUpdateIndirectExecutionSetShaderEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateIndirectExecutionSetShaderEXT);
            else if (func_name == "vkCmdSetDiscardRectangleEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDiscardRectangleEXT);
            else if (func_name == "vkCmdSetDiscardRectangleEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDiscardRectangleEnableEXT);
            else if (func_name == "vkCmdSetDiscardRectangleModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDiscardRectangleModeEXT);
            else if (func_name == "vkDisplayPowerControlEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDisplayPowerControlEXT);
            else if (func_name == "vkGetSwapchainCounterEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSwapchainCounterEXT);
            else if (func_name == "vkRegisterDeviceEventEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkRegisterDeviceEventEXT);
            else if (func_name == "vkRegisterDisplayEventEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkRegisterDisplayEventEXT);
            else if (func_name == "vkGetMemoryHostPointerPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetMemoryHostPointerPropertiesEXT);
            else if (func_name == "vkCmdEndRendering2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRendering2EXT);
            else if (func_name == "vkSetHdrMetadataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetHdrMetadataEXT);
            else if (func_name == "vkCopyImageToImageEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyImageToImageEXT);
            else if (func_name == "vkCopyImageToMemoryEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyImageToMemoryEXT);
            else if (func_name == "vkCopyMemoryToImageEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMemoryToImageEXT);
            else if (func_name == "vkTransitionImageLayoutEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkTransitionImageLayoutEXT);
            else if (func_name == "vkResetQueryPoolEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkResetQueryPoolEXT);
            else if (func_name == "vkGetImageDrmFormatModifierPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageDrmFormatModifierPropertiesEXT);
            else if (func_name == "vkCmdSetLineStippleEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineStippleEXT);
            else if (func_name == "vkCmdDecompressMemoryEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDecompressMemoryEXT);
            else if (func_name == "vkCmdDecompressMemoryIndirectCountEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDecompressMemoryIndirectCountEXT);
            else if (func_name == "vkCmdDrawMeshTasksEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksEXT);
            else if (func_name == "vkCmdDrawMeshTasksIndirectEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksIndirectEXT);
            else if (func_name == "vkCmdDrawMeshTasksIndirectCountEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksIndirectCountEXT);
            else if (func_name == "vkCmdDrawMultiEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMultiEXT);
            else if (func_name == "vkCmdDrawMultiIndexedEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMultiIndexedEXT);
            else if (func_name == "vkBuildMicromapsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBuildMicromapsEXT);
            else if (func_name == "vkCmdBuildMicromapsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildMicromapsEXT);
            else if (func_name == "vkCmdCopyMemoryToMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryToMicromapEXT);
            else if (func_name == "vkCmdCopyMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMicromapEXT);
            else if (func_name == "vkCmdCopyMicromapToMemoryEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMicromapToMemoryEXT);
            else if (func_name == "vkCmdWriteMicromapsPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteMicromapsPropertiesEXT);
            else if (func_name == "vkCopyMemoryToMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMemoryToMicromapEXT);
            else if (func_name == "vkCopyMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMicromapEXT);
            else if (func_name == "vkCopyMicromapToMemoryEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMicromapToMemoryEXT);
            else if (func_name == "vkCreateMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateMicromapEXT);
            else if (func_name == "vkDestroyMicromapEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyMicromapEXT);
            else if (func_name == "vkGetDeviceMicromapCompatibilityEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceMicromapCompatibilityEXT);
            else if (func_name == "vkGetMicromapBuildSizesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetMicromapBuildSizesEXT);
            else if (func_name == "vkWriteMicromapsPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWriteMicromapsPropertiesEXT);
            else if (func_name == "vkSetDeviceMemoryPriorityEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetDeviceMemoryPriorityEXT);
            else if (func_name == "vkGetPipelinePropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelinePropertiesEXT);
            else if (func_name == "vkGetPastPresentationTimingEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPastPresentationTimingEXT);
            else if (func_name == "vkGetSwapchainTimeDomainPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSwapchainTimeDomainPropertiesEXT);
            else if (func_name == "vkGetSwapchainTimingPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSwapchainTimingPropertiesEXT);
            else if (func_name == "vkSetSwapchainPresentTimingQueueSizeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetSwapchainPresentTimingQueueSizeEXT);
            else if (func_name == "vkCreatePrivateDataSlotEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreatePrivateDataSlotEXT);
            else if (func_name == "vkDestroyPrivateDataSlotEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPrivateDataSlotEXT);
            else if (func_name == "vkGetPrivateDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPrivateDataEXT);
            else if (func_name == "vkSetPrivateDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetPrivateDataEXT);
            else if (func_name == "vkCmdSetSampleLocationsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetSampleLocationsEXT);
            else if (func_name == "vkGetShaderModuleCreateInfoIdentifierEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetShaderModuleCreateInfoIdentifierEXT);
            else if (func_name == "vkGetShaderModuleIdentifierEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetShaderModuleIdentifierEXT);
            else if (func_name == "vkCmdBindShadersEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindShadersEXT);
            else if (func_name == "vkCreateShadersEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateShadersEXT);
            else if (func_name == "vkDestroyShaderEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyShaderEXT);
            else if (func_name == "vkGetShaderBinaryDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetShaderBinaryDataEXT);
            else if (func_name == "vkReleaseSwapchainImagesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkReleaseSwapchainImagesEXT);
            else if (func_name == "vkCmdBeginQueryIndexedEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginQueryIndexedEXT);
            else if (func_name == "vkCmdBeginTransformFeedbackEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginTransformFeedbackEXT);
            else if (func_name == "vkCmdBindTransformFeedbackBuffersEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindTransformFeedbackBuffersEXT);
            else if (func_name == "vkCmdDrawIndirectByteCountEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndirectByteCountEXT);
            else if (func_name == "vkCmdEndQueryIndexedEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndQueryIndexedEXT);
            else if (func_name == "vkCmdEndTransformFeedbackEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndTransformFeedbackEXT);
            else if (func_name == "vkCreateValidationCacheEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateValidationCacheEXT);
            else if (func_name == "vkDestroyValidationCacheEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyValidationCacheEXT);
            else if (func_name == "vkGetValidationCacheDataEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetValidationCacheDataEXT);
            else if (func_name == "vkMergeValidationCachesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkMergeValidationCachesEXT);
            else if (func_name == "vkGetPastPresentationTimingGOOGLE")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPastPresentationTimingGOOGLE);
            else if (func_name == "vkGetRefreshCycleDurationGOOGLE")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRefreshCycleDurationGOOGLE);
            else if (func_name == "vkCmdDrawClusterHUAWEI")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawClusterHUAWEI);
            else if (func_name == "vkCmdDrawClusterIndirectHUAWEI")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawClusterIndirectHUAWEI);
            else if (func_name == "vkCmdBindInvocationMaskHUAWEI")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindInvocationMaskHUAWEI);
            else if (func_name == "vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceSubpassShadingMaxWorkgroupSizeHUAWEI);
            else if (func_name == "vkCmdSubpassShadingHUAWEI")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSubpassShadingHUAWEI);
            else if (func_name == "vkAcquirePerformanceConfigurationINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAcquirePerformanceConfigurationINTEL);
            else if (func_name == "vkCmdSetPerformanceMarkerINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPerformanceMarkerINTEL);
            else if (func_name == "vkCmdSetPerformanceOverrideINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPerformanceOverrideINTEL);
            else if (func_name == "vkCmdSetPerformanceStreamMarkerINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPerformanceStreamMarkerINTEL);
            else if (func_name == "vkGetPerformanceParameterINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPerformanceParameterINTEL);
            else if (func_name == "vkInitializePerformanceApiINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkInitializePerformanceApiINTEL);
            else if (func_name == "vkQueueSetPerformanceConfigurationINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueSetPerformanceConfigurationINTEL);
            else if (func_name == "vkReleasePerformanceConfigurationINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkReleasePerformanceConfigurationINTEL);
            else if (func_name == "vkUninitializePerformanceApiINTEL")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUninitializePerformanceApiINTEL);
            else if (func_name == "vkBuildAccelerationStructuresKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBuildAccelerationStructuresKHR);
            else if (func_name == "vkCmdBuildAccelerationStructuresIndirectKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildAccelerationStructuresIndirectKHR);
            else if (func_name == "vkCmdBuildAccelerationStructuresKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildAccelerationStructuresKHR);
            else if (func_name == "vkCmdCopyAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyAccelerationStructureKHR);
            else if (func_name == "vkCmdCopyAccelerationStructureToMemoryKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyAccelerationStructureToMemoryKHR);
            else if (func_name == "vkCmdCopyMemoryToAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryToAccelerationStructureKHR);
            else if (func_name == "vkCmdWriteAccelerationStructuresPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteAccelerationStructuresPropertiesKHR);
            else if (func_name == "vkCopyAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyAccelerationStructureKHR);
            else if (func_name == "vkCopyAccelerationStructureToMemoryKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyAccelerationStructureToMemoryKHR);
            else if (func_name == "vkCopyMemoryToAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCopyMemoryToAccelerationStructureKHR);
            else if (func_name == "vkCreateAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateAccelerationStructureKHR);
            else if (func_name == "vkDestroyAccelerationStructureKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyAccelerationStructureKHR);
            else if (func_name == "vkGetAccelerationStructureBuildSizesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetAccelerationStructureBuildSizesKHR);
            else if (func_name == "vkGetAccelerationStructureDeviceAddressKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetAccelerationStructureDeviceAddressKHR);
            else if (func_name == "vkGetDeviceAccelerationStructureCompatibilityKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceAccelerationStructureCompatibilityKHR);
            else if (func_name == "vkWriteAccelerationStructuresPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWriteAccelerationStructuresPropertiesKHR);
            else if (func_name == "vkBindBufferMemory2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindBufferMemory2KHR);
            else if (func_name == "vkBindImageMemory2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindImageMemory2KHR);
            else if (func_name == "vkGetBufferDeviceAddressKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferDeviceAddressKHR);
            else if (func_name == "vkGetBufferOpaqueCaptureAddressKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferOpaqueCaptureAddressKHR);
            else if (func_name == "vkGetDeviceMemoryOpaqueCaptureAddressKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceMemoryOpaqueCaptureAddressKHR);
            else if (func_name == "vkGetCalibratedTimestampsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetCalibratedTimestampsKHR);
            else if (func_name == "vkCmdBlitImage2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBlitImage2KHR);
            else if (func_name == "vkCmdCopyBuffer2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBuffer2KHR);
            else if (func_name == "vkCmdCopyBufferToImage2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyBufferToImage2KHR);
            else if (func_name == "vkCmdCopyImage2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImage2KHR);
            else if (func_name == "vkCmdCopyImageToBuffer2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyImageToBuffer2KHR);
            else if (func_name == "vkCmdResolveImage2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResolveImage2KHR);
            else if (func_name == "vkCmdCopyMemoryIndirectKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryIndirectKHR);
            else if (func_name == "vkCmdCopyMemoryToImageIndirectKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryToImageIndirectKHR);
            else if (func_name == "vkCmdBeginRenderPass2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginRenderPass2KHR);
            else if (func_name == "vkCmdEndRenderPass2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRenderPass2KHR);
            else if (func_name == "vkCmdNextSubpass2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdNextSubpass2KHR);
            else if (func_name == "vkCreateRenderPass2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateRenderPass2KHR);
            else if (func_name == "vkCreateDeferredOperationKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDeferredOperationKHR);
            else if (func_name == "vkDeferredOperationJoinKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDeferredOperationJoinKHR);
            else if (func_name == "vkDestroyDeferredOperationKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDeferredOperationKHR);
            else if (func_name == "vkGetDeferredOperationMaxConcurrencyKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeferredOperationMaxConcurrencyKHR);
            else if (func_name == "vkGetDeferredOperationResultKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeferredOperationResultKHR);
            else if (func_name == "vkCreateDescriptorUpdateTemplateKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateDescriptorUpdateTemplateKHR);
            else if (func_name == "vkDestroyDescriptorUpdateTemplateKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyDescriptorUpdateTemplateKHR);
            else if (func_name == "vkUpdateDescriptorSetWithTemplateKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateDescriptorSetWithTemplateKHR);
            else if (func_name == "vkCmdDispatchBaseKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatchBaseKHR);
            else if (func_name == "vkCmdSetDeviceMaskKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDeviceMaskKHR);
            else if (func_name == "vkGetDeviceGroupPeerMemoryFeaturesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceGroupPeerMemoryFeaturesKHR);
            else if (func_name == "vkCreateSharedSwapchainsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSharedSwapchainsKHR);
            else if (func_name == "vkCmdDrawIndexedIndirectCountKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndexedIndirectCountKHR);
            else if (func_name == "vkCmdDrawIndirectCountKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawIndirectCountKHR);
            else if (func_name == "vkCmdSetRenderingAttachmentLocationsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRenderingAttachmentLocationsKHR);
            else if (func_name == "vkCmdSetRenderingInputAttachmentIndicesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRenderingInputAttachmentIndicesKHR);
            else if (func_name == "vkGetFenceFdKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetFenceFdKHR);
            else if (func_name == "vkImportFenceFdKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkImportFenceFdKHR);
            else if (func_name == "vkGetMemoryFdKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetMemoryFdKHR);
            else if (func_name == "vkGetMemoryFdPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetMemoryFdPropertiesKHR);
            else if (func_name == "vkGetSemaphoreFdKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSemaphoreFdKHR);
            else if (func_name == "vkImportSemaphoreFdKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkImportSemaphoreFdKHR);
            else if (func_name == "vkCmdSetFragmentShadingRateKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetFragmentShadingRateKHR);
            else if (func_name == "vkGetBufferMemoryRequirements2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetBufferMemoryRequirements2KHR);
            else if (func_name == "vkGetImageMemoryRequirements2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageMemoryRequirements2KHR);
            else if (func_name == "vkGetImageSparseMemoryRequirements2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSparseMemoryRequirements2KHR);
            else if (func_name == "vkCmdSetLineStippleKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineStippleKHR);
            else if (func_name == "vkTrimCommandPoolKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkTrimCommandPoolKHR);
            else if (func_name == "vkCmdEndRendering2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndRendering2KHR);
            else if (func_name == "vkGetDescriptorSetLayoutSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetLayoutSupportKHR);
            else if (func_name == "vkGetDeviceBufferMemoryRequirementsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceBufferMemoryRequirementsKHR);
            else if (func_name == "vkGetDeviceImageMemoryRequirementsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageMemoryRequirementsKHR);
            else if (func_name == "vkGetDeviceImageSparseMemoryRequirementsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageSparseMemoryRequirementsKHR);
            else if (func_name == "vkCmdBindIndexBuffer2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindIndexBuffer2KHR);
            else if (func_name == "vkGetDeviceImageSubresourceLayoutKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceImageSubresourceLayoutKHR);
            else if (func_name == "vkGetImageSubresourceLayout2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSubresourceLayout2KHR);
            else if (func_name == "vkGetRenderingAreaGranularityKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRenderingAreaGranularityKHR);
            else if (func_name == "vkCmdBindDescriptorSets2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorSets2KHR);
            else if (func_name == "vkCmdPushConstants2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushConstants2KHR);
            else if (func_name == "vkCmdPushDescriptorSet2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSet2KHR);
            else if (func_name == "vkCmdPushDescriptorSetWithTemplate2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSetWithTemplate2KHR);
            else if (func_name == "vkCmdBindDescriptorBufferEmbeddedSamplers2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindDescriptorBufferEmbeddedSamplers2EXT);
            else if (func_name == "vkCmdSetDescriptorBufferOffsets2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDescriptorBufferOffsets2EXT);
            else if (func_name == "vkMapMemory2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkMapMemory2KHR);
            else if (func_name == "vkUnmapMemory2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUnmapMemory2KHR);
            else if (func_name == "vkAcquireProfilingLockKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAcquireProfilingLockKHR);
            else if (func_name == "vkReleaseProfilingLockKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkReleaseProfilingLockKHR);
            else if (func_name == "vkCreatePipelineBinariesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreatePipelineBinariesKHR);
            else if (func_name == "vkDestroyPipelineBinaryKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyPipelineBinaryKHR);
            else if (func_name == "vkGetPipelineBinaryDataKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineBinaryDataKHR);
            else if (func_name == "vkGetPipelineKeyKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineKeyKHR);
            else if (func_name == "vkReleaseCapturedPipelineDataKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkReleaseCapturedPipelineDataKHR);
            else if (func_name == "vkGetPipelineExecutableInternalRepresentationsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineExecutableInternalRepresentationsKHR);
            else if (func_name == "vkGetPipelineExecutablePropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineExecutablePropertiesKHR);
            else if (func_name == "vkGetPipelineExecutableStatisticsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineExecutableStatisticsKHR);
            else if (func_name == "vkWaitForPresentKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWaitForPresentKHR);
            else if (func_name == "vkWaitForPresent2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWaitForPresent2KHR);
            else if (func_name == "vkCmdPushDescriptorSetKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSetKHR);
            else if (func_name == "vkCmdTraceRaysIndirect2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdTraceRaysIndirect2KHR);
            else if (func_name == "vkCmdSetRayTracingPipelineStackSizeKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRayTracingPipelineStackSizeKHR);
            else if (func_name == "vkCmdTraceRaysIndirectKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdTraceRaysIndirectKHR);
            else if (func_name == "vkCmdTraceRaysKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdTraceRaysKHR);
            else if (func_name == "vkCreateRayTracingPipelinesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateRayTracingPipelinesKHR);
            else if (func_name == "vkGetRayTracingCaptureReplayShaderGroupHandlesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRayTracingCaptureReplayShaderGroupHandlesKHR);
            else if (func_name == "vkGetRayTracingShaderGroupHandlesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRayTracingShaderGroupHandlesKHR);
            else if (func_name == "vkGetRayTracingShaderGroupStackSizeKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRayTracingShaderGroupStackSizeKHR);
            else if (func_name == "vkCreateSamplerYcbcrConversionKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateSamplerYcbcrConversionKHR);
            else if (func_name == "vkDestroySamplerYcbcrConversionKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroySamplerYcbcrConversionKHR);
            else if (func_name == "vkGetSwapchainStatusKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSwapchainStatusKHR);
            else if (func_name == "vkAcquireNextImageKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAcquireNextImageKHR);
            else if (func_name == "vkQueuePresentKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueuePresentKHR);
            else if (func_name == "vkReleaseSwapchainImagesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkReleaseSwapchainImagesKHR);
            else if (func_name == "vkCmdPipelineBarrier2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPipelineBarrier2KHR);
            else if (func_name == "vkCmdResetEvent2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdResetEvent2KHR);
            else if (func_name == "vkCmdSetEvent2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetEvent2KHR);
            else if (func_name == "vkCmdWaitEvents2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWaitEvents2KHR);
            else if (func_name == "vkCmdWriteTimestamp2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteTimestamp2KHR);
            else if (func_name == "vkQueueSubmit2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueSubmit2KHR);
            else if (func_name == "vkGetSemaphoreCounterValueKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetSemaphoreCounterValueKHR);
            else if (func_name == "vkSignalSemaphoreKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSignalSemaphoreKHR);
            else if (func_name == "vkWaitSemaphoresKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkWaitSemaphoresKHR);
            else if (func_name == "vkCmdDecodeVideoKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDecodeVideoKHR);
            else if (func_name == "vkCmdEncodeVideoKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEncodeVideoKHR);
            else if (func_name == "vkGetEncodedVideoSessionParametersKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetEncodedVideoSessionParametersKHR);
            else if (func_name == "vkBindVideoSessionMemoryKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindVideoSessionMemoryKHR);
            else if (func_name == "vkCmdBeginVideoCodingKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginVideoCodingKHR);
            else if (func_name == "vkCmdControlVideoCodingKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdControlVideoCodingKHR);
            else if (func_name == "vkCmdEndVideoCodingKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndVideoCodingKHR);
            else if (func_name == "vkCreateVideoSessionKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateVideoSessionKHR);
            else if (func_name == "vkCreateVideoSessionParametersKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateVideoSessionParametersKHR);
            else if (func_name == "vkDestroyVideoSessionKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyVideoSessionKHR);
            else if (func_name == "vkDestroyVideoSessionParametersKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyVideoSessionParametersKHR);
            else if (func_name == "vkGetVideoSessionMemoryRequirementsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetVideoSessionMemoryRequirementsKHR);
            else if (func_name == "vkUpdateVideoSessionParametersKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkUpdateVideoSessionParametersKHR);
            else if (func_name == "vkCmdCuLaunchKernelNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCuLaunchKernelNVX);
            else if (func_name == "vkCreateCuFunctionNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateCuFunctionNVX);
            else if (func_name == "vkCreateCuModuleNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateCuModuleNVX);
            else if (func_name == "vkDestroyCuFunctionNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyCuFunctionNVX);
            else if (func_name == "vkDestroyCuModuleNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyCuModuleNVX);
            else if (func_name == "vkGetImageViewHandleNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageViewHandleNVX);
            else if (func_name == "vkGetImageViewHandle64NVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageViewHandle64NVX);
            else if (func_name == "vkGetImageViewAddressNVX")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageViewAddressNVX);
            else if (func_name == "vkCmdSetViewportWScalingNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportWScalingNV);
            else if (func_name == "vkCmdBuildClusterAccelerationStructureIndirectNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildClusterAccelerationStructureIndirectNV);
            else if (func_name == "vkGetClusterAccelerationStructureBuildSizesNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetClusterAccelerationStructureBuildSizesNV);
            else if (func_name == "vkCmdConvertCooperativeVectorMatrixNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdConvertCooperativeVectorMatrixNV);
            else if (func_name == "vkConvertCooperativeVectorMatrixNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkConvertCooperativeVectorMatrixNV);
            else if (func_name == "vkCmdCopyMemoryIndirectNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryIndirectNV);
            else if (func_name == "vkCmdCopyMemoryToImageIndirectNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyMemoryToImageIndirectNV);
            else if (func_name == "vkCmdSetCheckpointNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCheckpointNV);
            else if (func_name == "vkGetQueueCheckpointDataNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetQueueCheckpointDataNV);
            else if (func_name == "vkGetQueueCheckpointData2NV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetQueueCheckpointData2NV);
            else if (func_name == "vkCmdBindPipelineShaderGroupNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindPipelineShaderGroupNV);
            else if (func_name == "vkCmdExecuteGeneratedCommandsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdExecuteGeneratedCommandsNV);
            else if (func_name == "vkCmdPreprocessGeneratedCommandsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPreprocessGeneratedCommandsNV);
            else if (func_name == "vkCreateIndirectCommandsLayoutNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateIndirectCommandsLayoutNV);
            else if (func_name == "vkDestroyIndirectCommandsLayoutNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyIndirectCommandsLayoutNV);
            else if (func_name == "vkGetGeneratedCommandsMemoryRequirementsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetGeneratedCommandsMemoryRequirementsNV);
            else if (func_name == "vkCmdUpdatePipelineIndirectBufferNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdUpdatePipelineIndirectBufferNV);
            else if (func_name == "vkGetPipelineIndirectDeviceAddressNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineIndirectDeviceAddressNV);
            else if (func_name == "vkGetPipelineIndirectMemoryRequirementsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPipelineIndirectMemoryRequirementsNV);
            else if (func_name == "vkCreateExternalComputeQueueNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateExternalComputeQueueNV);
            else if (func_name == "vkDestroyExternalComputeQueueNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyExternalComputeQueueNV);
            else if (func_name == "vkGetExternalComputeQueueDataNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetExternalComputeQueueDataNV);
            else if (func_name == "vkGetMemoryRemoteAddressNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetMemoryRemoteAddressNV);
            else if (func_name == "vkCmdSetFragmentShadingRateEnumNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetFragmentShadingRateEnumNV);
            else if (func_name == "vkGetLatencyTimingsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetLatencyTimingsNV);
            else if (func_name == "vkLatencySleepNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkLatencySleepNV);
            else if (func_name == "vkQueueNotifyOutOfBandNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkQueueNotifyOutOfBandNV);
            else if (func_name == "vkSetLatencyMarkerNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetLatencyMarkerNV);
            else if (func_name == "vkSetLatencySleepModeNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkSetLatencySleepModeNV);
            else if (func_name == "vkCmdDecompressMemoryIndirectCountNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDecompressMemoryIndirectCountNV);
            else if (func_name == "vkCmdDecompressMemoryNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDecompressMemoryNV);
            else if (func_name == "vkCmdDrawMeshTasksIndirectNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksIndirectNV);
            else if (func_name == "vkCmdDrawMeshTasksNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksNV);
            else if (func_name == "vkCmdDrawMeshTasksIndirectCountNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDrawMeshTasksIndirectCountNV);
            else if (func_name == "vkBindOpticalFlowSessionImageNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindOpticalFlowSessionImageNV);
            else if (func_name == "vkCmdOpticalFlowExecuteNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdOpticalFlowExecuteNV);
            else if (func_name == "vkCreateOpticalFlowSessionNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateOpticalFlowSessionNV);
            else if (func_name == "vkDestroyOpticalFlowSessionNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyOpticalFlowSessionNV);
            else if (func_name == "vkCmdBuildPartitionedAccelerationStructuresNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildPartitionedAccelerationStructuresNV);
            else if (func_name == "vkGetPartitionedAccelerationStructuresBuildSizesNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetPartitionedAccelerationStructuresBuildSizesNV);
            else if (func_name == "vkBindAccelerationStructureMemoryNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkBindAccelerationStructureMemoryNV);
            else if (func_name == "vkCmdBuildAccelerationStructureNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBuildAccelerationStructureNV);
            else if (func_name == "vkCmdCopyAccelerationStructureNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdCopyAccelerationStructureNV);
            else if (func_name == "vkCmdTraceRaysNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdTraceRaysNV);
            else if (func_name == "vkCmdWriteAccelerationStructuresPropertiesNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdWriteAccelerationStructuresPropertiesNV);
            else if (func_name == "vkCompileDeferredNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCompileDeferredNV);
            else if (func_name == "vkCreateAccelerationStructureNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateAccelerationStructureNV);
            else if (func_name == "vkCreateRayTracingPipelinesNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCreateRayTracingPipelinesNV);
            else if (func_name == "vkDestroyAccelerationStructureNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkDestroyAccelerationStructureNV);
            else if (func_name == "vkGetAccelerationStructureHandleNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetAccelerationStructureHandleNV);
            else if (func_name == "vkGetAccelerationStructureMemoryRequirementsNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetAccelerationStructureMemoryRequirementsNV);
            else if (func_name == "vkGetRayTracingShaderGroupHandlesNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetRayTracingShaderGroupHandlesNV);
            else if (func_name == "vkCmdSetExclusiveScissorEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetExclusiveScissorEnableNV);
            else if (func_name == "vkCmdSetExclusiveScissorNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetExclusiveScissorNV);
            else if (func_name == "vkCmdBindShadingRateImageNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindShadingRateImageNV);
            else if (func_name == "vkCmdSetCoarseSampleOrderNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoarseSampleOrderNV);
            else if (func_name == "vkCmdSetViewportShadingRatePaletteNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportShadingRatePaletteNV);
            else if (func_name == "vkCmdBindTileMemoryQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindTileMemoryQCOM);
            else if (func_name == "vkGetDynamicRenderingTilePropertiesQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDynamicRenderingTilePropertiesQCOM);
            else if (func_name == "vkGetFramebufferTilePropertiesQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetFramebufferTilePropertiesQCOM);
            else if (func_name == "vkCmdBeginPerTileExecutionQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBeginPerTileExecutionQCOM);
            else if (func_name == "vkCmdDispatchTileQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdDispatchTileQCOM);
            else if (func_name == "vkCmdEndPerTileExecutionQCOM")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdEndPerTileExecutionQCOM);
            else if (func_name == "vkGetDescriptorSetHostMappingVALVE")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetHostMappingVALVE);
            else if (func_name == "vkGetDescriptorSetLayoutHostMappingInfoVALVE")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDescriptorSetLayoutHostMappingInfoVALVE);
            else if (func_name == "vkCmdSetDepthClampRangeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthClampRangeEXT);
            else if (func_name == "vkCmdBindVertexBuffers2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdBindVertexBuffers2EXT);
            else if (func_name == "vkCmdSetCullModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCullModeEXT);
            else if (func_name == "vkCmdSetDepthBoundsTestEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBoundsTestEnableEXT);
            else if (func_name == "vkCmdSetDepthCompareOpEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthCompareOpEXT);
            else if (func_name == "vkCmdSetDepthTestEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthTestEnableEXT);
            else if (func_name == "vkCmdSetDepthWriteEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthWriteEnableEXT);
            else if (func_name == "vkCmdSetFrontFaceEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetFrontFaceEXT);
            else if (func_name == "vkCmdSetPrimitiveTopologyEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPrimitiveTopologyEXT);
            else if (func_name == "vkCmdSetScissorWithCountEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetScissorWithCountEXT);
            else if (func_name == "vkCmdSetStencilOpEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilOpEXT);
            else if (func_name == "vkCmdSetStencilTestEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetStencilTestEnableEXT);
            else if (func_name == "vkCmdSetViewportWithCountEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportWithCountEXT);
            else if (func_name == "vkCmdSetDepthBiasEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthBiasEnableEXT);
            else if (func_name == "vkCmdSetLogicOpEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLogicOpEXT);
            else if (func_name == "vkCmdSetPatchControlPointsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPatchControlPointsEXT);
            else if (func_name == "vkCmdSetPrimitiveRestartEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPrimitiveRestartEnableEXT);
            else if (func_name == "vkCmdSetRasterizerDiscardEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRasterizerDiscardEnableEXT);
            else if (func_name == "vkCmdSetAlphaToCoverageEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetAlphaToCoverageEnableEXT);
            else if (func_name == "vkCmdSetAlphaToOneEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetAlphaToOneEnableEXT);
            else if (func_name == "vkCmdSetColorBlendEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetColorBlendEnableEXT);
            else if (func_name == "vkCmdSetColorBlendEquationEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetColorBlendEquationEXT);
            else if (func_name == "vkCmdSetColorWriteMaskEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetColorWriteMaskEXT);
            else if (func_name == "vkCmdSetDepthClampEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthClampEnableEXT);
            else if (func_name == "vkCmdSetLogicOpEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLogicOpEnableEXT);
            else if (func_name == "vkCmdSetPolygonModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetPolygonModeEXT);
            else if (func_name == "vkCmdSetRasterizationSamplesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRasterizationSamplesEXT);
            else if (func_name == "vkCmdSetSampleMaskEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetSampleMaskEXT);
            else if (func_name == "vkCmdSetTessellationDomainOriginEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetTessellationDomainOriginEXT);
            else if (func_name == "vkCmdSetRasterizationStreamEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRasterizationStreamEXT);
            else if (func_name == "vkCmdSetConservativeRasterizationModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetConservativeRasterizationModeEXT);
            else if (func_name == "vkCmdSetExtraPrimitiveOverestimationSizeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetExtraPrimitiveOverestimationSizeEXT);
            else if (func_name == "vkCmdSetDepthClipEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthClipEnableEXT);
            else if (func_name == "vkCmdSetSampleLocationsEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetSampleLocationsEnableEXT);
            else if (func_name == "vkCmdSetColorBlendAdvancedEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetColorBlendAdvancedEXT);
            else if (func_name == "vkCmdSetProvokingVertexModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetProvokingVertexModeEXT);
            else if (func_name == "vkCmdSetLineRasterizationModeEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineRasterizationModeEXT);
            else if (func_name == "vkCmdSetLineStippleEnableEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetLineStippleEnableEXT);
            else if (func_name == "vkCmdSetDepthClipNegativeOneToOneEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetDepthClipNegativeOneToOneEXT);
            else if (func_name == "vkCmdSetViewportWScalingEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportWScalingEnableNV);
            else if (func_name == "vkCmdSetViewportSwizzleNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetViewportSwizzleNV);
            else if (func_name == "vkCmdSetCoverageToColorEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageToColorEnableNV);
            else if (func_name == "vkCmdSetCoverageToColorLocationNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageToColorLocationNV);
            else if (func_name == "vkCmdSetCoverageModulationModeNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageModulationModeNV);
            else if (func_name == "vkCmdSetCoverageModulationTableEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageModulationTableEnableNV);
            else if (func_name == "vkCmdSetCoverageModulationTableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageModulationTableNV);
            else if (func_name == "vkCmdSetShadingRateImageEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetShadingRateImageEnableNV);
            else if (func_name == "vkCmdSetRepresentativeFragmentTestEnableNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetRepresentativeFragmentTestEnableNV);
            else if (func_name == "vkCmdSetCoverageReductionModeNV")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetCoverageReductionModeNV);
            else if (func_name == "vkGetImageSubresourceLayout2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetImageSubresourceLayout2EXT);
            else if (func_name == "vkCmdSetVertexInputEXT")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdSetVertexInputEXT);
            else if (func_name == "vkCmdPushDescriptorSetWithTemplateKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkCmdPushDescriptorSetWithTemplateKHR);
            else if (func_name == "vkGetDeviceGroupPresentCapabilitiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceGroupPresentCapabilitiesKHR);
            else if (func_name == "vkGetDeviceGroupSurfacePresentModesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkGetDeviceGroupSurfacePresentModesKHR);
            else if (func_name == "vkAcquireNextImage2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(table.vkAcquireNextImage2KHR);

            else if (func_name == "vkCreateDevice")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkDestroyInstance")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumerateDeviceExtensionProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumerateDeviceLayerProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDeviceProcAddr")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFeatures")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFormatProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceImageFormatProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSparseImageFormatProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumeratePhysicalDeviceGroups")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalBufferProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalFenceProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalSemaphoreProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFeatures2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFormatProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceImageFormatProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceMemoryProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSparseImageFormatProperties2")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceToolProperties")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyDataGraphProcessingEnginePropertiesARM")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyDataGraphPropertiesARM")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumeratePhysicalDeviceQueueFamilyPerformanceCountersByRegionARM")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalTensorPropertiesARM")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkAcquireDrmDisplayEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDrmDisplayEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkAcquireXlibDisplayEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetRandROutputDisplayEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCalibrateableTimeDomainsEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateDebugReportCallbackEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkDebugReportMessageEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkDestroyDebugReportCallbackEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCmdBeginDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCmdEndDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCmdInsertDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateDebugUtilsMessengerEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkDestroyDebugUtilsMessengerEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkQueueBeginDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkQueueEndDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkQueueInsertDebugUtilsLabelEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkSetDebugUtilsObjectNameEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkSetDebugUtilsObjectTagEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkSubmitDebugUtilsMessageEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkReleaseDisplayEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateDirectFBSurfaceEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceDirectFBPresentationSupportEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfaceCapabilities2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfacePresentModes2EXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateHeadlessSurfaceEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateMetalSurfaceEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceMultisamplePropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceToolPropertiesEXT")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateImagePipeSurfaceFUCHSIA")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateStreamDescriptorSurfaceGGP")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateAndroidSurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCalibrateableTimeDomainsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumeratePhysicalDeviceGroupsKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateDisplayModeKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateDisplayPlaneSurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDisplayModePropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDisplayPlaneCapabilitiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDisplayPlaneSupportedDisplaysKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceDisplayPlanePropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceDisplayPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalFencePropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalBufferPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalSemaphorePropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFragmentShadingRatesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDisplayModeProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetDisplayPlaneCapabilities2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceDisplayPlaneProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceDisplayProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFeatures2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceFormatProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceImageFormatProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceMemoryProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSparseImageFormatProperties2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfaceCapabilities2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfaceFormats2KHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSurfaceSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceVideoCapabilitiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceVideoFormatPropertiesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateWaylandSurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceWaylandPresentationSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateWin32SurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceWin32PresentationSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateXcbSurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceXcbPresentationSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateXlibSurfaceKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceXlibPresentationSupportKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateIOSSurfaceMVK")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateMacOSSurfaceMVK")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateViSurfaceNN")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkAcquireWinrtDisplayNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetWinrtDisplayNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCooperativeMatrixPropertiesNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCooperativeMatrixFlexibleDimensionsPropertiesNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceCooperativeVectorPropertiesNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceExternalImageFormatPropertiesNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceOpticalFlowImageFormatsNV")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateSurfaceOHOS")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkCreateScreenSurfaceQNX")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDeviceScreenPresentationSupportQNX")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            else if (func_name == "vkGetPhysicalDevicePresentRectanglesKHR")
                return std::bit_cast<PFN_vkVoidFunction>(vkGetPhysicalDevicePresentRectanglesKHR);
            if (const auto fn = vkGetDeviceProcAddr(native_handle_of(dev->handle()), func_name.data())) return fn;

            if (const auto fn = vkGetInstanceProcAddr(VK_NULL_HANDLE, func_name.data())) return fn;

            ensures(false, "unhandled vk func");
            std::unreachable();
        }
    } // namespace vk
} // namespace stormkit::gpu
