// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#if defined(__cpp_lib_constexpr_format) and __cpp_lib_constexpr_format >= 202511L
    #define CONSTEXPR_FORMAT true
#else
    #define CONSTEXPR_FORMAT false
#endif

export module stormkit.math.geometry;

import std;

import stormkit.core.meta;
import stormkit.core.typesafe.safecasts;
import stormkit.core.typesafe.checked_value;
import stormkit.core.types;
import stormkit.core.hash;
import stormkit.core.containers.accessor;
import stormkit.core.string.format;

import stormkit.math.arithmetic;
import stormkit.math.extent;
import stormkit.math.linear.vector;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::math {
    template<typename Storage_type, cmeta::arithmetic T>
    struct width_accessor {
        element_accessor<Storage_type, T, 2> width;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct height_accessor {
        element_accessor<Storage_type, T, 3> height;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct left_accessor {
        element_accessor<Storage_type, T, 0> left;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct top_accessor {
        element_accessor<Storage_type, T, 1> top;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct right_accessor {
        element_accessor<Storage_type, T, 2> right;
    };

    template<typename Storage_type, cmeta::arithmetic T>
    struct bottom_accessor {
        element_accessor<Storage_type, T, 3> bottom;
    };
} // namespace stormkit::math

namespace stormkit::math {
    template<cmeta::arithmetic T>
    using rect_base = vec_base<T,
                               4,
                               cmeta::bind_back<x_accessor, T>::template type,
                               cmeta::bind_back<y_accessor, T>::template type,
                               cmeta::bind_back<width_accessor, T>::template type,
                               cmeta::bind_back<height_accessor, T>::template type>;
    template<cmeta::arithmetic T>
    using bounding_rect_base = vec_base<T,
                                        4,
                                        cmeta::bind_back<left_accessor, T>::template type,
                                        cmeta::bind_back<top_accessor, T>::template type,
                                        cmeta::bind_back<right_accessor, T>::template type,
                                        cmeta::bind_back<bottom_accessor, T>::template type>;
} // namespace stormkit::math

export namespace stormkit::math {
    template<cmeta::arithmetic T>
    struct rect: rect_base<T> {
        using value_type = T;
        using rect_base<T>::operator->;
    };

    using irect = rect<i32>;
    using urect = rect<u32>;
    using frect = rect<f32>;

    template<cmeta::arithmetic T>
    struct bounding_rect: bounding_rect_base<T> {
        using value_type = T;
        using bounding_rect_base<T>::operator->;
    };

    using ibounding_rect = bounding_rect<i32>;
    using ubounding_rect = bounding_rect<u32>;
    using fbounding_rect = bounding_rect<f32>;

    template<core::meta::hash Ret, core::meta::arithmetic T>
    constexpr auto tag_invoke(hash_fn<Ret>, const rect<T>& value) noexcept -> Ret;

    template<core::meta::hash Ret, core::meta::arithmetic T>
    constexpr auto tag_invoke(hash_fn<Ret>, const bounding_rect<T>& value) noexcept -> Ret;

    template<typename CharT, core::meta::arithmetic T>
    constexpr auto tag_invoke(format_as_fn<CharT>, const rect<T>& value, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out());

    template<typename CharT, core::meta::arithmetic T>
    constexpr auto tag_invoke(format_as_fn<CharT>, const bounding_rect<T>& value, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out());

    template<core::meta::arithmetic T>
    constexpr auto tag_invoke(as_fn<string>, const rect<T>& value, source_location_arg = std::source_location::current()) noexcept
      -> string;

    template<core::meta::arithmetic T>
    constexpr auto tag_invoke(as_fn<string>,
                              const bounding_rect<T>& value,
                              source_location_arg = std::source_location::current()) noexcept -> string;

    template<typename T>
    constexpr auto to_bounding_rect(const rect<T>& value) noexcept -> bounding_rect<T>;

    template<typename T>
    constexpr auto to_rect(const bounding_rect<T>& value) noexcept -> rect<T>;

    template<typename T>
    constexpr auto AABB(const rect<T>& rect1, const rect<T>& rect2) noexcept -> bool;

    template<typename T>
    constexpr auto AABB(const vec2<T>& pos, const bounding_rect<T>& rect) noexcept -> bool;

    template<typename T>
    constexpr auto AABB(const vec2<T>& pos, const rect<T>& rect) noexcept -> bool;
} // namespace stormkit::math

export template<cmeta::arithmetic T>
inline constexpr auto std::format_kind<stormkit::math::rect<T>> = std::range_format::disabled;

export template<cmeta::arithmetic T>
inline constexpr auto std::format_kind<stormkit::math::bounding_rect<T>> = std::range_format::disabled;

export template<cmeta::arithmetic T>
struct std::tuple_size<stormkit::math::rect<T>>: std::integral_constant<stormkit::usize, 4> {};

export template<stormkit::usize Index, cmeta::arithmetic T>
struct std::tuple_element<Index, stormkit::math::rect<T>> {
    using type = T;
};

export template<cmeta::arithmetic T>
struct std::tuple_size<stormkit::math::bounding_rect<T>>: std::integral_constant<stormkit::usize, 4> {};

export template<stormkit::usize Index, cmeta::arithmetic T>
struct std::tuple_element<Index, stormkit::math::bounding_rect<T>> {
    using type = T;
};

namespace stormkit::math {
    ////////////////////////////////////////
    ////////////////////////////////////////
    template<core::meta::hash Ret, core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(hash_fn<Ret>, const rect<T>& value) noexcept -> Ret {
        return hash_of<Ret, T, T, T, T>(value->x, value->y, value->width, value->height);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<core::meta::hash Ret, core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(hash_fn<Ret>, const bounding_rect<T>& value) noexcept -> Ret {
        return hash_of<Ret, T, T, T, T>(value->left, value->top, value->right, value->bottom);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename CharT, core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const rect<T>& value, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(),
                              "[rect .x = {}, .y = {}, .width = {}, .height = {}]",
                              value->x.value(),
                              value->y.value(),
                              value->width.value(),
                              value->height.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename CharT, core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const bounding_rect<T>& value, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(),
                              "[bounding_rect .left = {}, .top = {}, .right = {}, .bottom = {}]",
                              value->left.value(),
                              value->top.value(),
                              value->right.value(),
                              value->bottom.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(as_fn<string>, const rect<T>& value, source_location_arg) noexcept -> string {
#if not CONSTEXPR_FORMAT
        return std::format("{}", value);
#else
        if consteval {
            return "";
        } else {
            return std::format("{}", value);
        }
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(as_fn<string>, const bounding_rect<T>& value, source_location_arg) noexcept -> string {
#if not CONSTEXPR_FORMAT
        return std::format("{}", value);
#else
        if consteval {
            return "";
        } else {
            return std::format("{}", value);
        }
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto to_bounding_rect(const rect<T>& _rect) noexcept -> bounding_rect<T> {
        return { _rect->x, _rect->y, _rect->x + _rect->width, _rect->y + _rect->height };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto to_rect(const bounding_rect<T>& _rect) noexcept -> rect<T> {
        return { _rect->left, _rect->top, _rect->right - _rect->left, _rect->bottom - _rect->top };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto AABB(const bounding_rect<T>& rect1, const bounding_rect<T>& rect2) noexcept -> bool {
        return rect1->left < rect2->right
               and rect1->right > rect2->left
               and rect1->top < rect2->bottom
               and rect1->bottom > rect2->top;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto AABB(const rect<T>& rect1, const rect<T>& rect2) noexcept -> bool {
        return AABB(to_bounding_rect(rect1), to_bounding_rect(rect2));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto AABB(const vec2<T>& pos, const bounding_rect<T>& rect) noexcept -> bool {
        return pos->x >= rect->left and pos->x <= rect->right and pos->y >= rect->top and pos->y <= rect->bottom;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    STORMKIT_FORCE_INLINE STORMKIT_PURE
    constexpr auto AABB(const vec2<T>& pos, const rect<T>& rect) noexcept -> bool {
        return AABB(pos, to_bounding_rect(rect));
    }
} // namespace stormkit::math

static_assert(std::tuple_size_v<stormkit::math::irect> == 4);
static_assert(std::tuple_size_v<stormkit::math::fbounding_rect> == 4);
static_assert(std::same_as<std::tuple_element_t<2, stormkit::math::frect>, float>);
static_assert(std::same_as<std::tuple_element_t<0, const stormkit::math::urect>, const unsigned int>);
