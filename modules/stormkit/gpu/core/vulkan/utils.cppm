// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.core:vulkan.utils;

import std;

import stormkit.core;
import stormkit.log;
import stormkit.math;

import :vulkan.enums;
import :vulkan.structs;

namespace stdr = std::ranges;

namespace cmeta    = stormkit::core::meta;
namespace cmonadic = stormkit::core::monadic;

using namespace stormkit::literals;

export namespace stormkit::gpu::vk {
    namespace meta {
        template<typename Func, typename... Ts>
        concept vulkan_fn = std::invocable<Func, Ts...>;

        template<typename Func, typename Out, typename... Ts>
        concept has_out_argument = vulkan_fn<Func, Ts..., Out*>;

        template<typename Func, typename... Ts>
        concept return_void = vulkan_fn<Func, Ts...> and cmeta::is<std::invoke_result_t<Func, Ts...>, void>;

        template<typename Func, typename... Ts>
        concept return_result = vulkan_fn<Func, Ts...> and cmeta::is<std::invoke_result_t<Func, Ts...>, VkResult>;
    } // namespace meta

    template<cmeta::integral T>
    [[nodiscard]]
    constexpr auto make_version(T major, T minor, T patch) noexcept -> u32;
    [[nodiscard]]
    constexpr auto version_major(cmeta::integral auto version) noexcept -> u32;
    [[nodiscard]]
    constexpr auto version_minor(cmeta::integral auto version) noexcept -> u32;
    [[nodiscard]]
    constexpr auto version_patch(cmeta::integral auto version) noexcept -> u32;

    template<typename VkType, typename GpuType>
        requires(cmeta::enumeration<GpuType> and (cmeta::enumeration<VkType> or cmeta::arithmetic<VkType>))
    [[nodiscard]]
    constexpr auto to_vk(const GpuType& value) noexcept -> VkType;

    [[nodiscard]]
    constexpr auto to_vk(const math::irect& rect) noexcept -> VkRect2D;

    [[nodiscard]]
    constexpr auto to_vk(const math::ivec3& offset) noexcept -> VkOffset3D;

    [[nodiscard]]
    constexpr auto to_vk(const math::iextent3& extent) noexcept -> VkExtent3D;

    [[nodiscard]]
    constexpr auto to_vk(const math::uextent3& extent) noexcept -> VkExtent3D;

    [[nodiscard]]
    constexpr auto to_vk(const math::uextent2& extent) noexcept -> VkExtent2D;

    template<typename... Ts, meta::vulkan_fn<Ts...> Func>
        requires meta::return_void<Func, Ts...>
    auto call(const Func& func, Ts&&... args) noexcept -> void;

    template<typename Out, typename... Ts, meta::vulkan_fn<Ts...> Func>
        requires(not meta::return_void<Func, Ts...>)
    [[nodiscard]]
    auto call(const Func& func, Ts&&... args) noexcept -> Out;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_void<Func, Ts..., Out*>
    [[nodiscard]]
    auto call(const Func& func, Ts&&... args) noexcept -> Out;

    template<VkResult... Success_results, typename... Ts, meta::return_result<Ts...> Func>
    auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<void>;

    template<cmeta::is<VkResult> Out, VkResult... Success_results, typename... Ts, meta::return_result<Ts...> Func>
    auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<Out>;

    template<typename Out, typename... Ts, VkResult... Success_results, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_result<Func, Ts..., Out*>
    auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<Out>;

    template<typename... Ts, meta::return_result<Ts...> Func>
    auto call_unchecked(const Func& func, Ts&&... args) noexcept -> void;

    template<cmeta::is<VkResult> Out, typename... Ts, meta::return_result<Ts...> Func>
    [[nodiscard]]
    auto call_unchecked(const Func& func, Ts&&... args) noexcept -> VkResult;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_result<Func, Ts..., Out*>
    [[nodiscard]]
    auto call_unchecked(const Func& func, Ts&&... args) noexcept -> Out;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_void<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    [[nodiscard]]
    auto allocate(usize count, const Func& func, Ts&&... args) noexcept -> dynarray<Out>;

    template<typename Out, typename... Ts, VkResult... Success_results, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_result<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    auto allocate_checked(usize count, const Func& func, Ts&&... args) noexcept -> expected<dynarray<Out>>;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_result<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    [[nodiscard]]
    auto allocate_unchecked(usize count, const Func& func, Ts&&... args) noexcept -> dynarray<Out>;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_void<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    [[nodiscard]]
    auto enumerate(const Func& func, Ts&&... args) noexcept -> dynarray<Out>;

    template<typename Out, typename... Ts, VkResult... Success_results, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_result<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    auto enumerate_checked(const Func& func, Ts&&... args) noexcept -> expected<dynarray<Out>>;

    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_result<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    [[nodiscard]]
    auto enumerate_unchecked(const Func& func, Ts&&... args) noexcept -> dynarray<Out>;
} // namespace stormkit::gpu::vk

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu::vk {
    /////////////////////////////////////
    /////////////////////////////////////
    template<cmeta::integral T>
    STORMKIT_FORCE_INLINE
    STORMKIT_CONST
    constexpr auto make_version(T major, T minor, T patch) noexcept -> u32 {
        return version_major(major) | version_minor(minor) | version_patch(patch);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto version_major(cmeta::integral auto version) noexcept -> u32 {
        return as<u32>(version) >> 22u;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto version_minor(cmeta::integral auto version) noexcept -> u32 {
        return ((as<u32>(version) >> 12u) & 0x3ffu);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto version_patch(cmeta::integral auto version) noexcept -> u32 {
        return as<u32>(version) & 0xfffu;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename VkType, typename GpuType>
        requires(cmeta::enumeration<GpuType> and (cmeta::enumeration<VkType> or cmeta::arithmetic<VkType>))
    STORMKIT_FORCE_INLINE
    STORMKIT_CONST
    STORMKIT_INTRINSIC
    constexpr auto to_vk(const GpuType& value) noexcept -> VkType {
        return as<VkType>(as<u32>(value));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto to_vk(const math::irect& rect) noexcept -> VkRect2D {
        return VkRect2D {
            .offset = { rect->x,              rect->y               },
            .extent = { as<u32>(rect->width), as<u32>(rect->height) },
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto to_vk(const math::ivec3& offset) noexcept -> VkOffset3D {
        return VkOffset3D { .x = offset->x, .y = offset->y, .z = offset->z };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto to_vk(const math::iextent3& extent) noexcept -> VkExtent3D {
        return VkExtent3D {
            .width  = as<u32>(extent->width),
            .height = as<u32>(extent->height),
            .depth  = as<u32>(extent->depth),
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto to_vk(const math::uextent3& extent) noexcept -> VkExtent3D {
        return VkExtent3D { .width = extent->width, .height = extent->height, .depth = extent->depth };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST STORMKIT_INTRINSIC
    constexpr auto to_vk(const math::uextent2& extent) noexcept -> VkExtent2D {
        return VkExtent2D { .width = extent->width, .height = extent->height };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename... Ts, meta::vulkan_fn<Ts...> Func>
        requires meta::return_void<Func, Ts...> 
    STORMKIT_FORCE_INLINE
    inline auto call(const Func& func, Ts&&... args) noexcept -> void {
        std::invoke(func, std::forward<Ts>(args)...);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::vulkan_fn<Ts...> Func>
        requires(not meta::return_void<Func, Ts...>)
    STORMKIT_FORCE_INLINE
    inline auto call(const Func& func, Ts&&... args) noexcept -> Out {
        return std::invoke(func, std::forward<Ts>(args)...);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_void<Func, Ts..., Out*> 
    STORMKIT_FORCE_INLINE
    inline auto call(const Func& func, Ts&&... args) noexcept -> Out {
        auto out = Out {};
        std::invoke(func, std::forward<Ts>(args)..., &out);
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<VkResult... Success_results_, typename... Ts, meta::return_result<Ts...> Func>
    inline auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<void> {
        static constexpr auto success_results = array { VK_SUCCESS, Success_results_... };

        using out_expected_type = expected<void>;
        auto out_expected       = out_expected_type { std::in_place };

        const auto result = std::invoke(func, std::forward<Ts>(args)...);
        if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
            out_expected = std::unexpected { as<gpu::result>(result) };

        return out_expected;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<cmeta::is<VkResult> Out, VkResult... Success_results_, typename... Ts, meta::return_result<Ts...> Func>
    inline auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<Out> {
        static constexpr auto success_results = array { VK_SUCCESS, Success_results_... };

        using out_expected_type = expected<Out>;
        auto out_expected       = out_expected_type { std::in_place };

        const auto result = std::invoke(func, std::forward<Ts>(args)...);
        if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
            out_expected = std::unexpected { as<gpu::result>(result) };
        else
            out_expected = result;

        return out_expected;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, VkResult... Success_results_, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_result<Func, Ts..., Out*>
    inline auto call_checked(const Func& func, Ts&&... args) noexcept -> expected<Out> {
        static constexpr auto success_results = array { VK_SUCCESS, Success_results_... };

        using out_expected_type = expected<Out>;
        auto out_expected       = out_expected_type { std::in_place };

        auto       out    = Out {};
        const auto result = std::invoke(func, std::forward<Ts>(args)..., &out);
        if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
            out_expected = std::unexpected { as<gpu::result>(result) };
        else
            out_expected = out;

        return out_expected;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename... Ts, meta::return_result<Ts...> Func>
    STORMKIT_FORCE_INLINE
    inline auto call_unchecked(const Func& func, Ts&&... args) noexcept -> void {
        const auto _ = std::invoke(func, std::forward<Ts>(args)...);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<cmeta::is<VkResult> Out, typename... Ts, meta::return_result<Ts...> Func>
    STORMKIT_FORCE_INLINE
    inline auto call_unchecked(const Func& func, Ts&&... args) noexcept -> Out {
        return std::invoke(func, std::forward<Ts>(args)...);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires meta::return_result<Func, Ts..., Out*>
    STORMKIT_FORCE_INLINE
    inline auto call_unchecked(const Func& func, Ts&&... args) noexcept -> Out {
        auto       out = Out {};
        const auto _   = std::invoke(func, std::forward<Ts>(args)..., &out);
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_void<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    inline auto allocate(usize count, const Func& func, Ts&&... args) noexcept -> dynarray<Out> {
        auto out = dynarray<Out> {};
        out.resize(count, VK_NULL_HANDLE);
        std::invoke(func, std::forward<Ts>(args)..., stdr::data(out));
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, VkResult... Success_results_, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_result<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    inline auto allocate_checked(usize count, const Func& func, Ts&&... args) noexcept -> expected<dynarray<Out>> {
        static constexpr auto success_results = array { VK_SUCCESS, Success_results_... };

        using out_expected_type = expected<dynarray<Out>>;
        auto out_expected       = out_expected_type { std::in_place };

        auto& out = out_expected.value();
        out.resize(count, VK_NULL_HANDLE);
        const auto result = std::invoke(func, std::forward<Ts>(args)..., stdr::data(out));
        if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
            out_expected = std::unexpected { as<gpu::result>(result) };

        return out_expected;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts...> Func>
        requires(meta::return_result<Func, Ts..., Out*> and not cmeta::same_as<Out, void>)
    inline auto allocate_unchecked(usize count, const Func& func, Ts&&... args) noexcept -> dynarray<Out> {
        auto out = dynarray<Out> {};
        out.resize(count, VK_NULL_HANDLE);
        const auto _ = std::invoke(func, std::forward<Ts>(args)..., stdr::data(out));
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_void<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    inline auto enumerate(const Func& func, Ts&&... args) noexcept -> dynarray<Out> {
        auto out  = dynarray<Out> {};
        auto size = 0_u32;
        std::invoke(func, std::forward<Ts>(args)..., &size, nullptr);
        out.resize(size);
        std::invoke(func, std::forward<Ts>(args)..., &size, stdr::data(out));

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, VkResult... Success_results_, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_result<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    inline auto enumerate_checked(const Func& func, Ts&&... args) noexcept -> expected<dynarray<Out>> {
        static constexpr auto success_results = array { VK_SUCCESS, Success_results_... };

        using out_expected_type = expected<dynarray<Out>>;
        auto out_expected       = out_expected_type { std::in_place };

        auto out  = dynarray<Out> {};
        auto size = 0_u32;
        {
            const auto result = std::invoke(func, std::forward<Ts>(args)..., &size, nullptr);
            if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
                out_expected = std::unexpected { as<gpu::result>(result) };
        }
        out.resize(size);
        {
            const auto result = std::invoke(func, std::forward<Ts>(args)..., &size, stdr::data(out));
            if (not stdr::any_of(success_results, cmonadic::is(result))) [[likely]]
                out_expected = std::unexpected { as<gpu::result>(result) };
            else
                out_expected = std::move(out);
        }

        return out_expected;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Out, typename... Ts, meta::has_out_argument<Out, Ts..., u32*> Func>
        requires(meta::return_result<Func, Ts..., u32*, Out*> and not cmeta::same_as<Out, void>)
    inline auto enumerate_unchecked(const Func& func, Ts&&... args) noexcept -> dynarray<Out> {
        auto       out  = dynarray<Out> {};
        auto       size = 0_u32;
        const auto _    = std::invoke(func, std::forward<Ts>(args)..., &size, nullptr);
        out.resize(size);
        const auto _ = std::invoke(func, std::forward<Ts>(args)..., &size, stdr::data(out));

        return out;
    }
} // namespace stormkit::gpu::vk
