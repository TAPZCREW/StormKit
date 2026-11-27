// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/api.hpp>
#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

export module stormkit.math.linear.matrix:base;

import std;

import stormkit.core.meta;
import stormkit.core.types;
import stormkit.core.typesafe;
import stormkit.core.ranges;
import stormkit.core.contract;
import stormkit.core.functional;
import stormkit.core.containers.utils;
import stormkit.core.string.format;

import stormkit.math.arithmetic;
import stormkit.core.console.style;

namespace cmeta = stormkit::core::meta;
namespace stdr  = std::ranges;
namespace stdv  = std::views;

using namespace std::literals;
using namespace stormkit::core::literals;

export namespace stormkit::math {
    using row_index = strong_type<usize, struct row_index_tag, "row_index", capabilities::arithmetic>;
    using col_index = strong_type<usize, struct col_index_tag, "col_index", capabilities::arithmetic>;

    namespace literals {
        constexpr auto operator""_row(unsigned long long x) noexcept -> row_index;
        constexpr auto operator""_col(unsigned long long x) noexcept -> col_index;
    } // namespace literals

    inline constexpr struct get_row_type final {
    } row = {};

    inline constexpr struct get_col_type final {
    } col = {};

    // M => rows
    // N => columns
    template<cmeta::arithmetic T, usize M, usize N>
    struct STORMKIT_TRIVIALLY_RELOCATABLE alignas(array<T, M * N>) mat {
        using value_type   = T;
        using storage_type = array<T, M * N>;
        template<bool Const>
        using view_type = mdarray_view<meta::conditional<Const, const T, T>, std26::extents<usize, M, N>>;
        template<bool Const>
        using view_1d_type = mdarray_view<meta::conditional<Const, const T, T>, std26::extents<usize, M * N>>;
        using size_type    = usize;

        template<bool Const>
        using row_type = mdarray_view<meta::conditional<Const, const T, T>, std26::extents<usize, N>>;
        template<bool Const>
        using col_type = mdarray_view<meta::conditional<Const, const T, T>, std26::extents<usize, M>>;

        using storage_type = array<T, M * N>;

        using reference       = value_type&;
        using const_reference = const value_type&;
        template<bool Const>
        using conditional_reference = cmeta::conditional<Const, const_reference, reference>;

        using pointer       = storage_type::pointer;
        using const_pointer = storage_type::const_pointer;
        template<bool Const>
        using conditional_pointer = cmeta::conditional<Const, const_pointer, pointer>;

        using iterator       = storage_type::iterator;
        using const_iterator = storage_type::const_iterator;
        template<bool Const>
        using conditional_iterator = cmeta::conditional<Const, const_iterator, iterator>;

        using reverse_iterator       = storage_type::reverse_iterator;
        using const_reverse_iterator = storage_type::const_reverse_iterator;
        template<bool Const>
        using conditional_reverse_iterator = cmeta::conditional<Const, const_reverse_iterator, reverse_iterator>;

        storage_type storage;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, size_type i) noexcept
          -> conditional_reference<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, row_index row) noexcept
          -> row_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, col_index col) noexcept
          -> col_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, size_type i, size_type j) noexcept
          -> conditional_reference<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, get_row_type, size_type j) noexcept
          -> row_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator[](this Self& self STORMKIT_LIFETIMEBOUND, get_col_type, size_type j) noexcept
          -> col_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto data(this Self& self STORMKIT_LIFETIMEBOUND) noexcept -> conditional_pointer<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto begin(this Self& self STORMKIT_LIFETIMEBOUND) noexcept
          -> conditional_iterator<cmeta::const_qualified<Self>>;
        [[nodiscard]]
        constexpr auto cbegin() const & noexcept STORMKIT_LIFETIMEBOUND -> const_iterator;

        template<typename Self>
        [[nodiscard]]
        constexpr auto end(this Self& self STORMKIT_LIFETIMEBOUND) noexcept -> conditional_iterator<cmeta::const_qualified<Self>>;
        [[nodiscard]]
        constexpr auto cend() const & noexcept STORMKIT_LIFETIMEBOUND -> const_iterator;

        template<typename Self>
        [[nodiscard]]
        constexpr auto rbegin(this Self& self STORMKIT_LIFETIMEBOUND) noexcept
          -> conditional_reverse_iterator<cmeta::const_qualified<Self>>;
        [[nodiscard]]
        constexpr auto crbegin() const & noexcept STORMKIT_LIFETIMEBOUND -> const_reverse_iterator;

        template<typename Self>
        [[nodiscard]]
        constexpr auto rend(this Self& self STORMKIT_LIFETIMEBOUND) noexcept
          -> conditional_reverse_iterator<cmeta::const_qualified<Self>>;
        [[nodiscard]]
        constexpr auto crend() const & noexcept STORMKIT_LIFETIMEBOUND -> const_reverse_iterator;

        constexpr auto fill(T value) noexcept -> void;

        template<typename Self>
        constexpr auto swap(this Self& self, Self& other) noexcept -> void;

        template<typename Self>
        [[nodiscard]]
        constexpr auto row(STORMKIT_LIFETIMEBOUND this Self& self, size_type i) noexcept
          -> row_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr auto col(STORMKIT_LIFETIMEBOUND this Self& self, size_type i) noexcept
          -> col_type<cmeta::const_qualified<Self>>;

        template<typename Self>
        [[nodiscard]]
        constexpr operator view_type<cmeta::const_qualified<Self>>(this Self& self STORMKIT_LIFETIMEBOUND) noexcept;
        template<typename Self>
        [[nodiscard]]
        constexpr operator view_1d_type<cmeta::const_qualified<Self>>(this Self& self STORMKIT_LIFETIMEBOUND) noexcept;

        static constexpr auto size() noexcept -> size_type;
        static constexpr auto extent(size_type extent_id) noexcept -> size_type;
        template<usize Extent_id>
        static constexpr auto extent() noexcept -> size_type;
        static constexpr auto row_extent() noexcept -> size_type;
        static constexpr auto col_extent() noexcept -> size_type;

        [[nodiscard]]
        static constexpr auto identity() noexcept -> decltype(auto)
            requires(M == N);
    };

    namespace meta {
        template<typename T>
        concept is_mat = cmeta::specialization_of_nttp_tv<T, mat>;

        template<typename T>
        concept is_square_mat = is_mat<T> and (T::row_extent() == T::col_extent());

        template<typename T, usize N>
        concept is_mat_n = is_square_mat<T> and T::row_extent() == N;

        template<typename T>
        concept is_mat_2 = is_mat_n<T, 2>;

        template<typename T>
        concept is_mat_3 = is_mat_n<T, 3>;

        template<typename T>
        concept is_mat_4 = is_mat_n<T, 4>;

        namespace plain {
            template<typename T>
            concept is_mat = meta::is_mat<cmeta::to_plain_type<T>>;

            template<typename T>
            concept is_square_mat = meta::is_square_mat<cmeta::to_plain_type<T>>;

            template<typename T, usize N>
            concept is_mat_n = meta::is_mat_n<cmeta::to_plain_type<T>, N>;

            template<typename T>
            concept is_mat_2 = meta::is_mat_2<cmeta::to_plain_type<T>>;

            template<typename T>
            concept is_mat_3 = meta::is_mat_3<cmeta::to_plain_type<T>>;

            template<typename T>
            concept is_mat_4 = meta::is_mat_4<cmeta::to_plain_type<T>>;
        } // namespace plain

        namespace decayed {
            template<typename T>
            concept is_mat = meta::is_mat<cmeta::to_decayed_type<T>>;

            template<typename T>
            concept is_square_mat = meta::is_square_mat<cmeta::to_decayed_type<T>>;

            template<typename T, usize N>
            concept is_mat_n = meta::is_mat_n<cmeta::to_decayed_type<T>, N>;

            template<typename T>
            concept is_mat_2 = meta::is_mat_2<cmeta::to_decayed_type<T>>;

            template<typename T>
            concept is_mat_3 = meta::is_mat_3<cmeta::to_decayed_type<T>>;

            template<typename T>
            concept is_mat_4 = meta::is_mat_4<cmeta::to_decayed_type<T>>;
        } // namespace decayed
    } // namespace meta

    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto operator==(const mat<T, M, N>& lhs, const mat<T, M, N>& rhs) noexcept -> bool;

    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto operator<=>(const mat<T, M, N>& lhs, const mat<T, M, N>& rhs) noexcept -> synth_three_way_result<T>;

    template<usize Index, meta::plain::is_mat T>
    constexpr auto get(T&& vec) noexcept -> cmeta::forward_like<T, typename T::value_type>;

    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto swap(mat<T, M, N>& lhs, mat<T, M, N>& rhs) noexcept -> void;

    template<typename T>
    using mat2x2 = mat<T, 2, 2>;
    template<typename T>
    using mat3x3 = mat<T, 3, 3>;
    template<typename T>
    using mat4x4 = mat<T, 4, 4>;

    template<typename T>
    using mat2x3 = mat<T, 2, 3>;
    template<typename T>
    using mat2x4 = mat<T, 2, 4>;

    template<typename T>
    using mat3x2 = mat<T, 3, 2>;
    template<typename T>
    using mat3x4 = mat<T, 3, 4>;

    template<typename T>
    using mat4x3 = mat<T, 4, 3>;
    template<typename T>
    using mat4x2 = mat<T, 4, 2>;

    using fmat2 = mat2x2<f32>;
    using imat2 = mat2x2<i32>;
    using umat2 = mat2x2<u32>;

    using fmat3 = mat3x3<f32>;
    using imat3 = mat3x3<i32>;
    using umat3 = mat3x3<u32>;

    using fmat4 = mat4x4<f32>;
    using imat4 = mat4x4<i32>;
    using umat4 = mat4x4<u32>;

    using fmat2x3 = mat2x3<f32>;
    using imat2x3 = mat2x3<i32>;
    using umat2x3 = mat2x3<u32>;

    using fmat3x2 = mat3x2<f32>;
    using imat3x2 = mat3x2<i32>;
    using umat3x2 = mat3x2<u32>;

    using fmat4x3 = mat4x3<f32>;
    using imat4x3 = mat4x3<i32>;
    using umat4x3 = mat4x3<u32>;

    using fmat3x4 = mat3x4<f32>;
    using imat3x4 = mat3x4<i32>;
    using umat3x4 = mat3x4<u32>;

    using fmat4x2 = mat4x2<f32>;
    using imat4x2 = mat4x2<i32>;
    using umat4x2 = mat4x2<u32>;

    using fmat2x4 = mat2x4<f32>;

    using imat2x4 = mat2x4<i32>;
    using umat2x4 = mat2x4<u32>;

    template<typename CharT, cmeta::arithmetic T, usize M, usize N>
    constexpr auto tag_invoke(format_as_fn<CharT>, const mat<T, M, N>& matrix, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out());

    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto tag_invoke(cmeta::tag<mutable_view_of>, mat<T, M, N>& mat STORMKIT_LIFETIMEBOUND) noexcept
      -> array_view<T, M * N>;

    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto tag_invoke(cmeta::tag<view_of>, const mat<T, M, N>& mat STORMKIT_LIFETIMEBOUND) noexcept
      -> array_view<const T, M * N>;
} // namespace stormkit::math

export template<stormkit::math::meta::is_mat T>
inline constexpr auto std::format_kind<T> = std::range_format::disabled;

export template<cmeta::arithmetic T, stormkit::usize M, stormkit::usize N>
struct std::tuple_size<stormkit::math::mat<T, M, N>>: std::integral_constant<stormkit::usize, M * N> {};

export template<stormkit::usize Index, cmeta::arithmetic T, stormkit::usize M, stormkit::usize N>
struct std::tuple_element<Index, stormkit::math::mat<T, M, N>> {
    using type = T;
};

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::math {
    namespace literals {
        /////////////////////////////////////
        /////////////////////////////////////
        STORMKIT_FORCE_INLINE STORMKIT_CONST
        constexpr auto operator""_row(unsigned long long x) noexcept -> row_index {
            return row_index { x };
        }

        /////////////////////////////////////
        /////////////////////////////////////
        STORMKIT_FORCE_INLINE STORMKIT_CONST
        constexpr auto operator""_col(unsigned long long x) noexcept -> col_index {
            return col_index { x };
        }
    } // namespace literals

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, size_type i) noexcept
      -> conditional_reference<cmeta::const_qualified<Self>> {
        return self.storage[i];
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, row_index row) noexcept -> row_type<cmeta::const_qualified<Self>> {
        return self.row(row.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, col_index col) noexcept -> col_type<cmeta::const_qualified<Self>> {
        return self.col(col.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, size_type i, size_type j) noexcept
      -> conditional_reference<cmeta::const_qualified<Self>> {
        return self.storage[i * N + j];
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, get_row_type, size_type i) noexcept
      -> row_type<cmeta::const_qualified<Self>> {
        return self.row(i);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::operator[](this Self& self, get_col_type, size_type i) noexcept
      -> col_type<cmeta::const_qualified<Self>> {
        return self.col(i);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::data(this Self& self) noexcept -> conditional_pointer<cmeta::const_qualified<Self>> {
        return stdr::data(self.storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::begin(this Self& self) noexcept -> conditional_iterator<cmeta::const_qualified<Self>> {
        return stdr::begin(self.storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::cbegin() const & noexcept -> const_iterator {
        return stdr::cbegin(storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::end(this Self& self) noexcept -> conditional_iterator<cmeta::const_qualified<Self>> {
        return stdr::end(self.storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::cend() const & noexcept -> const_iterator {
        return stdr::cend(storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::rbegin(this Self& self) noexcept -> conditional_reverse_iterator<cmeta::const_qualified<Self>> {
        return stdr::rbegin(self.storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::crbegin() const & noexcept -> const_reverse_iterator {
        return stdr::crbegin(storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::rend(this Self& self) noexcept -> conditional_reverse_iterator<cmeta::const_qualified<Self>> {
        return stdr::rend(self.storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::crend() const & noexcept -> const_reverse_iterator {
        return stdr::crend(storage);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::fill(T value) noexcept -> void {
        return storage.fill(value);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    constexpr auto mat<T, M, N>::identity() noexcept -> decltype(auto)
        requires(M == N)
    {
        auto matrix = mat<T, M, N> {};
        for (auto i : range(M)) matrix[i, i] = T { 1 };
        return matrix;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::row(this Self& self, usize id) noexcept -> row_type<cmeta::const_qualified<Self>> {
        EXPECTS(id < M);
        return std26::submdspan(static_cast<view_type<cmeta::const_qualified<Self>>>(self), id, std26::full_extent);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto mat<T, M, N>::col(this Self& self, usize id) noexcept -> col_type<cmeta::const_qualified<Self>> {
        EXPECTS(id < N);
        return std26::submdspan(static_cast<view_type<cmeta::const_qualified<Self>>>(self), std26::full_extent, id);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr mat<T, M, N>::operator view_type<cmeta::const_qualified<Self>>(this Self& self) noexcept {
        return view_type<cmeta::const_qualified<Self>> { stdr::data(self.storage), std26::extents<usize, M, N> {} };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr mat<T, M, N>::operator view_1d_type<cmeta::const_qualified<Self>>(this Self& self) noexcept {
        return view_1d_type<cmeta::const_qualified<Self>> { stdr::data(self.storage), std26::extents<usize, M * N> {} };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto mat<T, M, N>::size() noexcept -> size_type {
        return row_extent() * col_extent();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto mat<T, M, N>::extent(size_type extent_id) noexcept -> size_type {
        expects(extent_id <= 1, "Invalid extent ID!");
        if (extent_id == 0) return row_extent();
        else if (extent_id == 1)
            return col_extent();
        else
            std::unreachable();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    template<usize Extent_id>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto mat<T, M, N>::extent() noexcept -> size_type {
        static_assert(Extent_id <= 1, "Invalid extent ID!");
        if constexpr (Extent_id == 0) return row_extent();
        else if constexpr (Extent_id == 1)
            return col_extent();
        else
            std::unreachable();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto mat<T, M, N>::row_extent() noexcept -> size_type {
        return M;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto mat<T, M, N>::col_extent() noexcept -> size_type {
        return N;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename CharT, cmeta::arithmetic T, usize M, usize N>
    constexpr auto tag_invoke(format_as_fn<CharT>, const mat<T, M, N>& matrix, cmeta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        auto i               = 0;
        auto chunk_by_extent = [&i](auto, auto) mutable {
            const auto insert = i++ < (N - 1);
            if (not insert) i = 0;

            return insert;
        };
        format_to(ctx, "[mat");
        format_to(ctx, "{}", M);
        format_to(ctx, "x");
        format_to(ctx, "{}", N);
        format_to(ctx, ":");

        auto       l                = 0_u32;
        auto       max_digit        = 0_u32;
        const auto matrix_as_linear = view_of(matrix);
        for (auto v : matrix_as_linear)
            max_digit = std::max(max_digit, unchecked_narrow<i64>(v) == 0 ? 2_u32 : unchecked_narrow<u32>(log10(v) + 2));

        for (auto&& slice : matrix_as_linear | stdv::chunk_by(chunk_by_extent)) {
            if constexpr (cmeta::integral<T>) {
                format_to(ctx,
                          "{}|{:n:>{}}|{}",
                          (l > 0) ? "         "sv : " "sv,
                          slice,
                          max_digit,
                          (l != (M - 1)) ? "\n"sv : "]"sv);
            } else {
                format_to(ctx,
                          "{}| {:n:>{}.5f}|{}",
                          (l > 0) ? "         "sv : " "sv,
                          slice,
                          max_digit,
                          (l != (M - 1)) ? "\n"sv : "]"sv);
            }
            ++l;
        }

        return ctx.out();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(cmeta::tag<mutable_view_of>, mat<T, M, N>& mat STORMKIT_LIFETIMEBOUND) noexcept
      -> array_view<T, M * N> {
        return array_view<T, M * N> { mat };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<cmeta::arithmetic T, usize M, usize N>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(cmeta::tag<view_of>, const mat<T, M, N>& mat STORMKIT_LIFETIMEBOUND) noexcept
      -> array_view<const T, M * N> {
        return array_view<const T, M * N> { mat };
    }

    static_assert(alignof(mat<u8, 4, 2>) == alignof(array<u8, 4 * 2>));
    static_assert(sizeof(mat<u8, 4, 2>) == sizeof(array<u8, 4 * 2>));
    static_assert(cmeta::trivially_relocatable<mat<u8, 4, 2>>);
    static_assert(alignof(mat<i16, 4, 2>) == alignof(array<i16, 4 * 2>));
    static_assert(sizeof(mat<i16, 4, 2>) == sizeof(array<i16, 4 * 2>));
    static_assert(cmeta::trivially_relocatable<mat<i16, 4, 2>>);
    static_assert(alignof(mat<i32, 4, 2>) == alignof(array<i32, 4 * 2>));
    static_assert(sizeof(mat<i32, 4, 2>) == sizeof(array<i32, 4 * 2>));
    static_assert(cmeta::trivially_relocatable<mat<i32, 4, 2>>);
    static_assert(alignof(mat<f32, 4, 2>) == alignof(array<f32, 4 * 2>));
    static_assert(sizeof(mat<f32, 4, 2>) == sizeof(array<f32, 4 * 2>));
    static_assert(cmeta::trivially_relocatable<mat<f32, 4, 2>>);

    static_assert(alignof(mat<u8, 3, 3>) == alignof(array<u8, 3 * 3>));
    static_assert(sizeof(mat<u8, 3, 3>) == sizeof(array<u8, 3 * 3>));
    static_assert(cmeta::trivially_relocatable<mat<u8, 3, 3>>);
    static_assert(alignof(mat<i16, 3, 3>) == alignof(array<i16, 3 * 3>));
    static_assert(sizeof(mat<i16, 3, 3>) == sizeof(array<i16, 3 * 3>));
    static_assert(cmeta::trivially_relocatable<mat<i16, 3, 3>>);
    static_assert(alignof(mat<i32, 3, 3>) == alignof(array<i32, 3 * 3>));
    static_assert(sizeof(mat<i32, 3, 3>) == sizeof(array<i32, 3 * 3>));
    static_assert(cmeta::trivially_relocatable<mat<i32, 3, 3>>);
    static_assert(alignof(mat<f32, 3, 3>) == alignof(array<f32, 3 * 3>));
    static_assert(sizeof(mat<f32, 3, 3>) == sizeof(array<f32, 3 * 3>));
    static_assert(cmeta::trivially_relocatable<mat<f32, 3, 3>>);
} // namespace stormkit::math
