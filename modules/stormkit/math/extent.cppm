// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

export module stormkit.math.extent;

import std;

import stormkit.core.contract;
import stormkit.core.meta;
import stormkit.core.hash;
import stormkit.core.ranges;
import stormkit.core.types;
import stormkit.core.typesafe;
import stormkit.core.containers.accessor;
import stormkit.core.string.format;

import stormkit.math.arithmetic;
import stormkit.math.linear.vector;

namespace cmeta = stormkit::core::meta;

using namespace stormkit;
using namespace std::literals;

namespace stdr = std::ranges;

export namespace stormkit::math {
    template<typename Storage_type, cmeta::arithmetic T>
    struct extent_width_accessor {
        element_accessor<Storage_type, T, 0> width;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct extent_height_accessor {
        element_accessor<Storage_type, T, 1> height;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct extent_depth_accessor {
        element_accessor<Storage_type, T, 2> depth;
    };

    template<cmeta::arithmetic T, usize N>
    struct extent;
} // namespace stormkit::math

namespace stormkit::math {
    template<cmeta::arithmetic T>
    using extent2_base = vec_base<T,
                                  2,
                                  cmeta::bind_back<extent_width_accessor, T>::template type,
                                  cmeta::bind_back<extent_height_accessor, T>::template type>;

    template<cmeta::arithmetic T>
    using extent3_base = vec_base<T,
                                  3,
                                  cmeta::bind_back<extent_width_accessor, T>::template type,
                                  cmeta::bind_back<extent_height_accessor, T>::template type,
                                  cmeta::bind_back<extent_depth_accessor, T>::template type>;
} // namespace stormkit::math

export namespace stormkit::math {
    template<cmeta::arithmetic T>
    struct extent<T, 2>: extent2_base<T> {
        using value_type    = extent2_base<T>::value_type;
        using ordering_type = cmeta::arithmetic_ordering_type<T>;
        using size_type     = extent2_base<T>::size_type;
        using extent2_base<T>::operator->;

        static constexpr auto RANK = size_type { 2 };
    };

    template<cmeta::arithmetic T>
    using extent2 = extent<T, 2>;

    using fextent2 = extent2<f32>;
    using uextent2 = extent2<u32>;
    using iextent2 = extent2<i32>;

    template<cmeta::arithmetic T>
    struct extent<T, 3>: extent3_base<T> {
        using value_type    = extent3_base<T>::value_type;
        using ordering_type = cmeta::arithmetic_ordering_type<T>;
        using size_type     = extent3_base<T>::size_type;
        using extent3_base<T>::operator->;

        static constexpr auto RANK = size_type { 3 };
    };

    template<cmeta::arithmetic T>
    using extent3 = extent<T, 3>;

    using fextent3 = extent3<f32>;
    using uextent3 = extent3<u32>;
    using iextent3 = extent3<i32>;

    template<cmeta::arithmetic T>
    extent(T, T) -> extent<T, 2>;

    template<cmeta::arithmetic T>
    extent(T, T, T) -> extent<T, 3>;

    namespace meta {
        template<typename T>
        concept is_extent = cmeta::specialization_of_nttp_tv<T, extent>;

        template<typename T>
        concept is_extent2 = is_extent<T> and requires(T) { requires T::RANK == cmeta::size_type<T> { 2 }; };

        template<typename T>
        concept is_extent3 = is_extent<T> and requires(T) { requires T::RANK == cmeta::size_type<T> { 3 }; };
    } // namespace meta

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator<=>(const Extent& first, const Extent& second) noexcept -> typename Extent::ordering_type;

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator==(const Extent& first, const Extent& second) noexcept -> bool;

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator*(const Extent& extent, typename Extent::value_type factor) noexcept -> Extent;

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator/(const Extent& extent, typename Extent::value_type factor) noexcept -> Extent;

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator*=(Extent& extent, typename Extent::value_type factor) noexcept -> Extent&;

    template<meta::is_extent Extent>
    [[nodiscard]]
    constexpr auto operator/=(Extent& extent, typename Extent::value_type factor) noexcept -> Extent&;

    template<typename CharT, cmeta::arithmetic T>
    constexpr auto tag_invoke(format_as_fn<CharT>, const extent2<T>& matrix, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out());

    template<typename CharT, cmeta::arithmetic T>
    constexpr auto tag_invoke(format_as_fn<CharT>, const extent3<T>& matrix, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out());

    template<meta::is_extent To, meta::is_extent From>
    constexpr auto tag_invoke(as_fn<To>, const From& extent, source_location_arg = std::source_location::current()) noexcept
      -> To;
} // namespace stormkit::math

export template<stormkit::math::meta::is_extent Extent>
inline constexpr auto std::format_kind<Extent> = std::range_format::disabled;

export template<cmeta::arithmetic T, stormkit::usize N>
struct std::tuple_size<stormkit::math::extent<T, N>>: std::integral_constant<stormkit::usize, N> {};

export template<stormkit::usize Index, cmeta::arithmetic T, stormkit::usize N>
struct std::tuple_element<Index, stormkit::math::extent<T, N>> {
    using type = T;
};

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::math {
    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    STORMKIT_CONST
    constexpr auto operator<=>(const Extent& first, const Extent& second) noexcept -> typename Extent::ordering_type {
        using ordering_type = cmeta::ordering_type<Extent>;

        for (auto i : range(Extent::RANK))
            if (auto ret = first[i] <=> second[i]; ret != 0) return ret;

        return ordering_type::equivalent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    STORMKIT_PURE
    constexpr auto operator==(const Extent& first, const Extent& second) noexcept -> bool {
        for (auto i : range(Extent::RANK))
            if (first[i] != second[i]) return false;

        return true;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    STORMKIT_CONST
    constexpr auto operator*(const Extent& extent, typename Extent::value_type factor) noexcept -> Extent {
        auto out = auto(extent);
        out *= factor;
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    STORMKIT_CONST
    constexpr auto operator/(const Extent& extent, typename Extent::value_type factor) noexcept -> Extent {
        auto out = auto(extent);
        out /= factor;
        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    constexpr auto operator*=(Extent& extent, typename Extent::value_type factor) noexcept -> Extent& {
        for (auto i : range(Extent::RANK)) extent[i] *= factor;

        return extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent Extent>
    constexpr auto operator/=(Extent& extent, typename Extent::value_type factor) noexcept -> Extent& {
        for (auto i : range(Extent::RANK)) extent[i] /= factor;

        return extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename CharT, cmeta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const extent2<T>& extent, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(), "[extent2 .width = {}, .height = {}]", extent->width.value(), extent->height.value());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename CharT, cmeta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const extent3<T>& extent, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(),
                              "[extent3 .width = {}, .height = {}, .depth = {}]",
                              extent->width.value(),
                              extent->height.value(),
                              extent->depth.value());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_extent To, meta::is_extent From>
    constexpr auto tag_invoke(as_fn<To>, const From& extent, source_location_arg) noexcept -> To {
        using to_value_type = cmeta::value_type<To>;

        auto out = To {};
        if constexpr (To::RANK > From::RANK)
            for (auto i : range(From::RANK)) out[i] = as<to_value_type>(extent[i]);
        else
            for (auto i : range(To::RANK)) out[i] = as<to_value_type>(extent[i]);

        return out;
    }
} // namespace stormkit::math

static_assert(sizeof(math::uextent2) == sizeof(array<u32, 2>));
static_assert(sizeof(math::uextent3) == sizeof(array<u32, 3>));

static_assert(sizeof(math::iextent2) == sizeof(array<i32, 2>));
static_assert(sizeof(math::iextent3) == sizeof(array<i32, 3>));

static_assert(sizeof(math::extent2<u16>) == sizeof(array<u16, 2>));
static_assert(sizeof(math::extent3<u16>) == sizeof(array<u16, 3>));

static_assert(sizeof(math::extent2<i16>) == sizeof(array<i16, 2>));
static_assert(sizeof(math::extent3<i16>) == sizeof(array<i16, 3>));

static_assert(sizeof(math::fextent2) == sizeof(array<f32, 2>));
static_assert(sizeof(math::fextent3) == sizeof(array<f32, 3>));

static_assert(math::fextent2::RANK == 2);
static_assert(math::fextent3::RANK == 3);
static_assert(math::fextent3::RANK != 2);
static_assert(math::fextent2::RANK != 3);

static_assert(math::meta::is_extent<math::fextent2>);
static_assert(math::meta::is_extent<math::fextent3>);
static_assert(math::meta::is_extent2<math::fextent2>);
static_assert(not math::meta::is_extent2<math::fextent3>);
static_assert(math::meta::is_extent3<math::fextent3>);
static_assert(not math::meta::is_extent3<math::fextent2>);

static_assert(as<math::iextent3>(math::fextent2 { 1.f, 2.f })[0] == 1);

constexpr auto ext2_check = math::uextent2 { 1u, 2u };
constexpr auto ext3_check = math::uextent3 { 1u, 2u, 3u };

static_assert(ext2_check->width == 1u);
static_assert(ext2_check->height == 2u);
static_assert(ext3_check->depth == 3u);

static_assert(std::tuple_size_v<math::uextent2> == 2);
static_assert(std::tuple_size_v<math::uextent3> == 3);
static_assert(std::same_as<std::tuple_element_t<0, math::fextent2>, float>);
static_assert(std::same_as<std::tuple_element_t<2, const math::iextent3>, const int>);
