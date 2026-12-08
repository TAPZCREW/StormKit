// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

#ifndef STORMKIT_CORE_PRIVATE_TAG_MACRO_HPP
#define STORMKIT_CORE_PRIVATE_TAG_MACRO_HPP

#define STORMKIT_PRIVATE_ALLOCATABLE     \
    template<typename T, typename... Ts> \
    friend auto core::allocate_unsafe(Ts&&... args) noexcept(core::meta::noexcept_constructible_from<T, Ts...>) -> heap_ptr<T>

#endif
