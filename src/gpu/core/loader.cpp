// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/gpu/vulkan.hpp>

module stormkit.gpu.core;

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    auto initialize_backend() -> expected<void> {
        return vk::call_checked(volkInitialize);
    }
} // namespace stormkit::gpu
