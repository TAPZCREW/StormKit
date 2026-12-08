// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

#include <stormkit/core/platform_macro.hpp>

#include <stormkit/gpu/api.hpp>

#define STORMKIT_DEFINE_VK_PLATFORM
#define VOLK_IMPLEMENTATION
#include <stormkit/gpu/vulkan.hpp>

#include "assert.hpp"

#define VMA_CALL_PRE STORMKIT_GPU_API
#define VMA_IMPLEMENTATION
#define VMA_ASSERT(expr) vma_assert(expr, #expr)
#include <vk_mem_alloc.h>
