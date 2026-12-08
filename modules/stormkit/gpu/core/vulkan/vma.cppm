// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#define VMA_STATIC_VULKAN_FUNCTIONS  0
// #ifdef STORMKIT_GPU_BUILD
#define VMA_CALL_PRE STORMKIT_GPU_API
// #endif
#include <vk_mem_alloc.h>

export module stormkit.gpu.core:vulkan.vma;

STORMKIT_PUSH_WARNINGS
#if STORMKIT_COMPILER_IS_CLANG
    #pragma clang diagnostic ignored "-Winclude-angled-in-module-purview"
#elif STORMKIT_COMPILER_IS_CL
    #pragma warning(disable: 5244)
#endif
export extern "C" {
    using ::VMA_MEMORY_USAGE_UNKNOWN;
    using ::vmaAllocateMemoryForBuffer;
    using ::vmaAllocateMemoryForImage;
    using ::VmaAllocation;
    using ::VmaAllocationCreateInfo;
    using ::VmaAllocationInfo;
    using ::VmaAllocator;
    using ::VmaAllocatorCreateInfo;
    using ::vmaBindBufferMemory;
    using ::vmaBindImageMemory;
    using ::vmaCreateAllocator;
    using ::vmaDestroyAllocator;
    using ::vmaFlushAllocation;
    using ::vmaFreeMemory;
    using ::vmaGetAllocationInfo;
    using ::vmaMapMemory;
    using ::vmaUnmapMemory;
    using ::VmaVulkanFunctions;
}

STORMKIT_POP_WARNINGS
