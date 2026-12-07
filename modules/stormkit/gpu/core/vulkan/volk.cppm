// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

export module stormkit.gpu.core:vulkan.volk;

STORMKIT_PUSH_WARNINGS
#if STORMKIT_COMPILER_IS_CLANG
    #pragma clang diagnostic ignored "-Winclude-angled-in-module-purview"
#elif STORMKIT_COMPILER_IS_CL
    #pragma warning(disable: 5244)
#endif
export extern "C++" {
}

STORMKIT_POP_WARNINGS
