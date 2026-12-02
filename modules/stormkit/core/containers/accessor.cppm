// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

export module stormkit.core.containers.accessor;

import std;

import stormkit.core.types;
import stormkit.core.typesafe.safecasts;
import stormkit.core.meta.type_manipulation;
import stormkit.core.meta.concepts;
import stormkit.core.string.format;

export namespace stormkit { inline namespace core {
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    struct STORMKIT_VIEW element_accessor;

    template<typename Storage_type, typename T, usize... Indices>
        requires(meta::reference<Storage_type>)
    struct STORMKIT_VIEW compound_accessor;

    namespace meta {
        template<typename T>
        concept is_element_accessor = specialization_of_nttp_ttv<T, element_accessor>;

        template<typename T>
        concept is_compound_accessor = specialization_of_nttp_ttv<T, compound_accessor>;

        namespace plain {
            template<typename T>
            concept is_element_accessor = meta::is_element_accessor<meta::to_plain_type<T>>;

            template<typename T>
            concept is_compound_accessor = meta::is_compound_accessor<meta::to_plain_type<T>>;
        } // namespace plain

        namespace decayed {
            template<typename T>
            concept is_element_accessor = meta::is_element_accessor<meta::to_decayed_type<T>>;

            template<typename T>
            concept is_compound_accessor = meta::is_compound_accessor<meta::to_decayed_type<T>>;
        } // namespace decayed
    } // namespace meta

    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    struct STORMKIT_VIEW element_accessor {
        using value_type   = T;
        using element_type = meta::forward_ref_to<Storage_type, meta::forward_const_to<Storage_type, value_type>>;

        static constexpr auto index = Index;

        Storage_type storage;

        constexpr auto value(this auto&& self) noexcept -> element_type;

        constexpr operator element_type(this auto&& self) noexcept;

        constexpr auto operator&() noexcept -> meta::remove_refs_of<element_type>*
            requires(meta::lvalue_ref<element_type>);

        template<typename U>
        constexpr auto operator=(U&& val) noexcept -> element_accessor&
            requires(meta::assignable_from<element_type, U>);

        constexpr auto operator*(this auto&& self) noexcept -> decltype(auto)
            requires(meta::has_deref_operator<element_type>);
        constexpr auto operator->() noexcept -> meta::remove_refs_of<element_type>*
            requires(meta::has_deref_call_operator<element_type>);

        template<typename U>
        constexpr auto operator+(const U& other) const noexcept -> decltype(value() + other)
            requires(meta::has_add_operator<T, const U&>);

        template<typename U>
        constexpr auto operator-(const U& other) const noexcept -> decltype(value() - other)
            requires(meta::has_sub_operator<T, const U&>);

        template<typename U>
        constexpr auto operator*(const U& other) const noexcept -> decltype(value() * other)
            requires(meta::has_mul_operator<T, const U&>);

        template<typename U>
        constexpr auto operator/(const U& other) const noexcept -> decltype(value() / other)
            requires(meta::has_div_operator<T, const U&>);

        template<typename U>
        constexpr auto operator%(const U& other) const noexcept -> decltype(value() % other)
            requires(meta::has_mod_operator<T, const U&>);

        constexpr auto operator+() const noexcept -> decltype(+value())
            requires(meta::has_unary_plus_operator<element_type>);

        constexpr auto operator-() const noexcept -> decltype(-value())
            requires(meta::has_unary_minus_operator<element_type>);

        template<typename U>
        constexpr auto operator+=(const U& other) noexcept -> element_accessor&
            requires(meta::has_add_assign_operator<element_type, const U&>);

        template<typename U>
        constexpr auto operator-=(const U& other) noexcept -> element_accessor&
            requires(meta::has_sub_assign_operator<element_type, const U&>);

        template<typename U>
        constexpr auto operator*=(const U& other) noexcept -> element_accessor&
            requires(meta::has_mul_assign_operator<element_type, const U&>);

        template<typename U>
        constexpr auto operator/=(const U& other) noexcept -> element_accessor&
            requires(meta::has_div_assign_operator<element_type, const U&>);

        template<typename U>
        constexpr auto operator%=(const U& other) noexcept -> element_accessor&
            requires(meta::has_mod_assign_operator<element_type, const U&>);

        template<typename U>
        constexpr auto operator==(const U& other) const noexcept -> bool
            requires(not meta::plain::is_element_accessor<U> and meta::has_equality_operator<T, U>);

        template<meta::plain::is_element_accessor U>
        constexpr auto operator==(const U& other) const noexcept -> bool
            requires(meta::has_equality_operator<T, typename U::value_type>);

        template<typename U>
        constexpr auto operator<=>(const U& other) const noexcept -> decltype(value() <=> other)
            requires(not meta::plain::is_element_accessor<U> and meta::has_three_way_comparaison_operator<T, U>);

        template<meta::plain::is_element_accessor U>
        constexpr auto operator<=>(const U& other) const noexcept -> decltype(value() <=> other.value())
            requires(meta::has_three_way_comparaison_operator<T, typename U::value_type>);
    };

    template<typename Storage_type, typename T, usize... Indices>
        requires(meta::reference<Storage_type>)
    struct STORMKIT_VIEW compound_accessor {
        using value_type = T;
    };

    template<meta::is_element_accessor First, typename Second>
        requires(stormkit::core::is_fn<stormkit::core::equal>::template tag_invokable<typename First::value_type, Second>)
    [[nodiscard]]
    constexpr auto tag_invoke(is_fn<equal>, const First& first, const Second& second) noexcept -> bool;

    template<typename To, meta::plain::is_element_accessor Element>
        requires(stormkit::core::as_fn<To>::template tag_invokable<typename Element::value_type>)
    [[nodiscard]]
    constexpr auto tag_invoke(as_fn<To>, const Element& element, source_location_arg = std::source_location::current()) noexcept
      -> To;

    template<typename CharT, meta::plain::is_element_accessor Element>
        requires(std::formattable<typename Element::value_type, CharT>)
    constexpr auto tag_invoke(format_as_fn<CharT>, const Element& element, meta::format_context auto& ctx) -> decltype(ctx.out());

    template<typename Storage_type, template<class> typename... Bound_accessors>
        requires(meta::reference<Storage_type>)
    struct STORMKIT_VIEW accessor_view final: public Bound_accessors<Storage_type>... {
        constexpr explicit accessor_view(Storage_type storage) noexcept;

        template<typename Self>
        [[nodiscard]]
        constexpr auto operator->(this Self&& self) noexcept -> decltype(auto);
    };
}} // namespace stormkit::core

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit { inline namespace core {
    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::value(this auto&& self) noexcept -> element_type {
        return std::forward<element_type>(self.storage[index]);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr element_accessor<Storage_type, T, Index>::operator element_type(this auto&& self) noexcept {
        return std::forward<element_type>(self.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator&() noexcept -> meta::remove_refs_of<element_type>*
        requires(meta::lvalue_ref<element_type>)
    {
        return &value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator=(U&& val) noexcept -> element_accessor&
        requires(meta::assignable_from<element_type, U>)
    {
        storage[index] = std::forward<U>(val);
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator*(this auto&& self) noexcept -> decltype(auto)
        requires(meta::has_deref_operator<element_type>)
    {
        return *self.value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
                constexpr auto element_accessor<Storage_type, T, Index>::operator->() noexcept
                -> meta::remove_refs_of<element_type>*
                    requires(meta::has_deref_call_operator<element_type>)
    {
        return &value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator==(const U& other) const noexcept -> bool
        requires(not meta::plain::is_element_accessor<U> and meta::has_equality_operator<T, U>)
    {
        return value() == other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<meta::plain::is_element_accessor U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator==(const U& other) const noexcept -> bool
        requires(meta::has_equality_operator<T, typename U::value_type>)
    {
        return value() == other.value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator<=>(const U& other) const noexcept
      -> decltype(value() <=> other)
        requires(not meta::plain::is_element_accessor<U> and meta::has_three_way_comparaison_operator<T, U>)
    {
        return value() <=> other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<meta::plain::is_element_accessor U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator<=>(const U& other) const noexcept
      -> decltype(value() <=> other.value())
        requires(meta::has_three_way_comparaison_operator<T, typename U::value_type>)
    {
        return value() <=> other.value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator+(const U& other) const noexcept -> decltype(value() + other)
        requires(meta::has_add_operator<T, const U&>)
    {
        return value() + other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator-(const U& other) const noexcept -> decltype(value() - other)
        requires(meta::has_sub_operator<T, const U&>)
    {
        return value() - other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator*(const U& other) const noexcept -> decltype(value() * other)
        requires(meta::has_mul_operator<T, const U&>)
    {
        return value() * other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator/(const U& other) const noexcept -> decltype(value() / other)
        requires(meta::has_div_operator<T, const U&>)
    {
        return value() / other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator%(const U& other) const noexcept -> decltype(value() % other)
        requires(meta::has_mod_operator<T, const U&>)
    {
        return value() % other;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator+() const noexcept -> decltype(+value())
        requires(meta::has_unary_plus_operator<element_type>)
    {
        return +value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator-() const noexcept -> decltype(-value())
        requires(meta::has_unary_minus_operator<element_type>)
    {
        return -value();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator+=(const U& other) noexcept -> element_accessor&
        requires(meta::has_add_assign_operator<element_type, const U&>)
    {
        value() += other;
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator-=(const U& other) noexcept -> element_accessor&
        requires(meta::has_sub_assign_operator<element_type, const U&>)
    {
        value() -= other;
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator*=(const U& other) noexcept -> element_accessor&
        requires(meta::has_mul_assign_operator<element_type, const U&>)
    {
        value() *= other;
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator/=(const U& other) noexcept -> element_accessor&
        requires(meta::has_div_assign_operator<element_type, const U&>)
    {
        value() /= other;
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, typename T, usize Index>
        requires(meta::reference<Storage_type>)
    template<typename U>
    STORMKIT_FORCE_INLINE
    constexpr auto element_accessor<Storage_type, T, Index>::operator%=(const U& other) noexcept -> element_accessor&
        requires(meta::has_mod_assign_operator<element_type, const U&>)
    {
        value() %= other;
        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<meta::is_element_accessor First, typename Second>
        requires(stormkit::core::is_fn<stormkit::core::equal>::template tag_invokable<typename First::value_type, Second>)
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(is_fn<equal>, const First& first, const Second& second) noexcept -> bool {
        return is(first.value(), second);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename To, meta::plain::is_element_accessor Element>
        requires(stormkit::core::as_fn<To>::template tag_invokable<typename Element::value_type>)
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(as_fn<To>, const Element& element, source_location_arg) noexcept -> To {
        return as<To>(element.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename CharT, meta::plain::is_element_accessor Element>
        requires(std::formattable<typename Element::value_type, CharT>)
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const Element& element, meta::format_context auto& ctx)
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(), "{}", element.value());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, template<class> typename... Bound_accessors>
        requires(meta::reference<Storage_type>)
    STORMKIT_FORCE_INLINE
    constexpr accessor_view<Storage_type, Bound_accessors...>::accessor_view(Storage_type storage) noexcept
        : Bound_accessors<Storage_type> { std::forward<Storage_type>(storage) }... {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename Storage_type, template<class> typename... Bound_accessors>
        requires(meta::reference<Storage_type>)
    template<typename Self>
    STORMKIT_FORCE_INLINE
    constexpr auto accessor_view<Storage_type, Bound_accessors...>::operator->(this Self&& self) noexcept -> decltype(auto) {
        return &self;
    }
}} // namespace stormkit::core
