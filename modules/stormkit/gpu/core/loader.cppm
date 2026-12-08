// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/gpu/api.hpp>

export module stormkit.gpu.core:loader;

import :structs;

export namespace stormkit::gpu {
    STORMKIT_GPU_API
    auto initialize_backend() -> expected<void>;
} // namespace stormkit::gpu
