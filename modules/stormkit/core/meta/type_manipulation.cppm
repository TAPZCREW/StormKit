// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#define CONCEPTS(modifier)                                                                                     \
    template<typename First, typename Second>                                                                  \
    concept same_as = meta::same_as<modifier<First>, modifier<Second>>;                                        \
    template<typename First, typename Second>                                                                  \
    concept is = meta::is<modifier<First>, modifier<Second>>;                                                  \
    template<typename First, typename... Ts>                                                                   \
    concept is_any_of = meta::is_any_of<modifier<First>, modifier<Ts>...>;                                     \
    template<typename First, typename... Ts>                                                                   \
    concept same_as_any_of = meta::same_as_any_of<modifier<First>, modifier<Ts>...>;                           \
    template<typename First, typename... Ts>                                                                   \
    concept same_types_as = meta::same_types_as<modifier<First>, modifier<Ts>...>;                             \
    template<typename First, typename Second>                                                                  \
    concept convertible_to = meta::convertible_to<modifier<First>, modifier<Second>>;                          \
    template<typename First, typename Second>                                                                  \
    concept explicitly_convertible_to = meta::explicitly_convertible_to<modifier<First>, modifier<Second>>;    \
    template<typename First>                                                                                   \
    concept boolean_testable = meta::boolean_testable<modifier<First>>;                                        \
    template<typename First>                                                                                   \
    concept std_optional = meta::std_optional<modifier<First>>;                                                \
    template<typename First>                                                                                   \
    concept std_expected = meta::std_expected<modifier<First>>;                                                \
    template<typename First>                                                                                   \
    concept std_variant = meta::std_variant<modifier<First>>;                                                  \
    template<typename First>                                                                                   \
    concept std_span = meta::std_span<modifier<First>>;                                                        \
    template<typename First>                                                                                   \
    concept std_mdspan = meta::std_mdspan<modifier<First>>;                                                    \
    template<typename First>                                                                                   \
    concept std_array = meta::std_array<modifier<First>>;                                                      \
    template<typename First>                                                                                   \
    concept std_reference_wrapper = meta::std_reference_wrapper<modifier<First>>;                              \
    template<typename First>                                                                                   \
    concept raw_pointer = meta::raw_pointer<modifier<First>>;                                                  \
    template<typename First>                                                                                   \
    concept view_pointer = meta::view_pointer<modifier<First>>;                                                \
    template<typename First, typename Second>                                                                  \
    concept view_pointer_to = meta::view_pointer_to<modifier<First>, modifier<Second>>;                        \
    template<typename First>                                                                                   \
    concept owning_pointer = meta::owning_pointer<modifier<First>>;                                            \
    template<typename First, typename Second>                                                                  \
    concept owning_pointer_to = meta::owning_pointer_to<modifier<First>, modifier<Second>>;                    \
    template<typename First>                                                                                   \
    concept pointer = meta::pointer<modifier<First>>;                                                          \
    template<typename First, typename Second>                                                                  \
    concept pointer_to = meta::pointer_to<modifier<First>, modifier<Second>>;                                  \
    template<typename First>                                                                                   \
    concept has_element_type = meta::has_element_type<modifier<First>>;                                        \
    template<typename First>                                                                                   \
    concept has_value_type = meta::has_value_type<modifier<First>>;                                            \
    template<typename First>                                                                                   \
    concept has_error_type = meta::has_error_type<modifier<First>>;                                            \
    template<typename First>                                                                                   \
    concept has_expected_type = meta::has_expected_type<modifier<First>>;                                      \
    template<typename First>                                                                                   \
    concept wrapped_value = meta::wrapped_value<modifier<First>>;                                              \
    template<typename First, typename Second>                                                                  \
    concept wrapped_value_of = meta::wrapped_value_of<modifier<First>, modifier<Second>>;                      \
    template<typename First>                                                                                   \
    concept polymorphic = meta::polymorphic<modifier<First>>;                                                  \
    template<typename First>                                                                                   \
    concept polymorphic_pointer = meta::polymorphic_pointer<modifier<First>>;                                  \
    template<typename First>                                                                                   \
    concept polymorphic_reference = meta::polymorphic_reference<modifier<First>>;                              \
    template<typename First>                                                                                   \
    concept polymorphic_indirection = meta::polymorphic_indirection<modifier<First>>;                          \
    template<typename First>                                                                                   \
    concept scoped_enum = meta::scoped_enum<modifier<First>>;                                                  \
    template<typename First>                                                                                   \
    concept c_enum = meta::c_enum<modifier<First>>;                                                            \
    template<typename First>                                                                                   \
    concept enumeration = meta::enumeration<modifier<First>>;                                                  \
    template<typename First>                                                                                   \
    concept integral = meta::integral<modifier<First>>;                                                        \
    template<typename First>                                                                                   \
    concept floating_point = meta::floating_point<modifier<First>>;                                            \
    template<typename First>                                                                                   \
    concept arithmetic = meta::arithmetic<modifier<First>>;                                                    \
    template<typename First>                                                                                   \
    concept scalar = meta::scalar<modifier<First>>;                                                            \
    template<typename First, typename... Ts>                                                                   \
    concept predicate = meta::predicate<modifier<First>, modifier<Ts>...>;                                     \
    template<typename First, typename Second>                                                                  \
    concept unary_predicate = meta::unary_predicate<modifier<First>, modifier<Second>>;                        \
    template<typename First, typename Second>                                                                  \
    concept binary_predicate = meta::binary_predicate<modifier<First>, modifier<Second>>;                      \
    template<typename First>                                                                                   \
    concept character = meta::character<modifier<First>>;                                                      \
    template<typename First>                                                                                   \
    concept const_qualified = meta::const_qualified<modifier<First>>;                                          \
    template<typename First>                                                                                   \
    concept volatile_qualified = meta::volatile_qualified<modifier<First>>;                                    \
    template<typename First, typename Second>                                                                  \
    concept brace_initializable_to = meta::brace_initializable_to<modifier<First>, modifier<Second>>;          \
    template<typename First>                                                                                   \
    concept unsigned_integer = meta::unsigned_integer<modifier<First>>;                                        \
    template<typename First>                                                                                   \
    concept signed_integer = meta::signed_integer<modifier<First>>;                                            \
    template<typename First, typename Second>                                                                  \
    concept same_signeness_as = meta::same_signeness_as<modifier<First>, modifier<Second>>;                    \
    template<typename First, typename Second>                                                                  \
    concept is_sign_narrowing = meta::is_sign_narrowing<modifier<First>, modifier<Second>>;                    \
    template<typename First, typename Second>                                                                  \
    concept is_byte_narrowing = meta::is_byte_narrowing<modifier<First>, modifier<Second>>;                    \
    template<typename First, typename Second>                                                                  \
    concept is_narrowing = meta::is_narrowing<modifier<First>, modifier<Second>>;                              \
    template<typename First, typename Second>                                                                  \
    concept has_equality_operator = meta::has_equality_operator<modifier<First>, modifier<Second>>;            \
    template<typename First>                                                                                   \
    concept default_constructible = meta::default_constructible<modifier<First>>;                              \
    template<typename First, typename Second>                                                                  \
    concept assignable_from = meta::assignable_from<modifier<First>, modifier<Second>>;                        \
    template<typename First, typename... Ts>                                                                   \
    concept constructible_from = meta::constructible_from<modifier<First>, modifier<Ts>...>;                   \
    template<typename First>                                                                                   \
    concept destructible = meta::destructible<modifier<First>>;                                                \
    template<typename First>                                                                                   \
    concept copyable = meta::copyable<modifier<First>>;                                                        \
    template<typename First>                                                                                   \
    concept movable = meta::movable<modifier<First>>;                                                          \
    template<typename First>                                                                                   \
    concept copy_assignable = meta::copy_assignable<modifier<First>>;                                          \
    template<typename First>                                                                                   \
    concept move_assignable = meta::move_assignable<modifier<First>>;                                          \
    template<typename First>                                                                                   \
    concept trivially_copyable = meta::trivially_copyable<modifier<First>>;                                    \
    template<typename First>                                                                                   \
    concept trivially_movable = meta::trivially_movable<modifier<First>>;                                      \
    template<typename First, typename Second>                                                                  \
    concept trivially_assignable_from = meta::trivially_assignable_from<modifier<First>, modifier<Second>>;    \
    template<typename First>                                                                                   \
    concept trivially_copy_assignable = meta::trivially_copy_assignable<modifier<First>>;                      \
    template<typename First>                                                                                   \
    concept trivially_move_assignable = meta::trivially_move_assignable<modifier<First>>;                      \
    template<typename First>                                                                                   \
    concept noexcept_default_constructible = meta::noexcept_default_constructible<modifier<First>>;            \
    template<typename First, typename... Ts>                                                                   \
    concept noexcept_constructible_from = meta::noexcept_constructible_from<modifier<First>, modifier<Ts>...>; \
    template<typename First>                                                                                   \
    concept noexcept_copyable = meta::noexcept_copyable<modifier<First>>;                                      \
    template<typename First>                                                                                   \
    concept noexcept_movable = meta::noexcept_movable<modifier<First>>;                                        \
    template<typename First>                                                                                   \
    concept noexcept_copy_assignable = meta::noexcept_copy_assignable<modifier<First>>;                        \
    template<typename First>                                                                                   \
    concept noexcept_move_assignable = meta::noexcept_move_assignable<modifier<First>>;                        \
    template<typename First, typename Second>                                                                  \
    concept noexcept_assignable_from = meta::noexcept_assignable_from<modifier<First>, modifier<Second>>;      \
    template<typename First>                                                                                   \
    concept noexcept_destructible = meta::noexcept_destructible<modifier<First>>;                              \
    template<typename First>                                                                                   \
    concept prefer_pass_by_value = meta::prefer_pass_by_value<modifier<First>>;                                \
    template<typename First>                                                                                   \
    concept prefer_pass_by_ref = meta::prefer_pass_by_ref<modifier<First>>;                                    \
    template<typename First>                                                                                   \
    concept hash = meta::hash<modifier<First>>;

export module stormkit.core.meta.type_manipulation;

import std;

import stormkit.core.meta.concepts;
import stormkit.core.meta.algorithms;

namespace stormkit { inline namespace core { namespace meta::details {
    template<typename T, typename U>
    struct forward_const_to;

    template<typename T, typename U>
    struct forward_ref_to;

    template<typename...>
    struct replace_first;

    template<typename A, template<class...> typename C, typename B, typename... Ts>
    struct replace_first<A, C<B, Ts...>> {
        using type = C<A, Ts...>;
    };

    template<typename A, template<class, auto, class...> typename C, typename B, auto D, typename... Ts>
    struct replace_first<A, C<B, D, Ts...>> {
        using type = C<A, D, Ts...>;
    };

    template<template<class...> typename C, typename... Bind_args>
    struct bind_back {
        template<class... Front_args>
        using type = C<Front_args..., Bind_args...>;
    };

    template<template<class...> typename C, typename... Bind_args>
    struct bind_front {
        template<class... Back_args>
        using type = C<Bind_args..., Back_args...>;
    };
}}} // namespace stormkit::core::meta::details

export namespace stormkit { inline namespace core { namespace meta {
    /*
    template<template<class...> typename C, typename... Bind_args>
    using bind_back = typename details::bind_back<C, Bind_args...>::type;

    template<template<class...> typename C, typename... Bind_args>
    using bind_front = typename details::bind_front<C, Bind_args...>::type;
    */

    template<template<class...> typename C, typename... Bind_args>
    struct bind_back {
        template<class... Front_args>
        using type = C<Front_args..., Bind_args...>;
    };

    template<template<class...> typename C, typename... Bind_args>
    struct bind_front {
        template<class... Back_args>
        using type = C<Bind_args..., Back_args...>;
    };

    template<typename T>
    using to_plain_type = std::remove_cvref_t<T>;

    template<typename T>
    using to_decayed_type = std::decay_t<T>;

    template<typename T>
    using add_const_to = std::add_const_t<T>;

    template<typename T>
    using add_volatile_to = std::add_volatile_t<T>;

    template<typename T>
    using add_rvalue_ref_to = std::add_rvalue_reference_t<T>;

    template<typename T>
    using add_lvalue_ref_to = std::add_lvalue_reference_t<T>;

    template<typename T>
    using remove_const_of = std::remove_const_t<T>;

    template<typename T>
    using remove_volatile_of = std::remove_volatile_t<T>;

    template<typename T>
    using remove_cv_of = std::remove_cv_t<T>;

    template<typename T>
    using remove_refs_of = std::remove_reference_t<T>;

    template<typename T>
    using remove_pointer_of = std::remove_pointer_t<T>;

    template<typename T>
    using remove_indirections_of = remove_pointer_of<remove_refs_of<T>>;

    template<typename T, typename U>
    using forward_const_to = details::forward_const_to<T, U>::type;

    template<typename T, typename U>
    using forward_ref_to = details::forward_ref_to<T, U>::type;

    template<typename T, typename U>
    using forward_like = forward_ref_to<T, forward_const_to<T, U>>;

    template<typename T, typename Container>
    using replace_first = details::replace_first<T, Container>::type;

    namespace decayed {
        template<typename S, template<class...> typename T>
        concept specialization_of = meta::specialization_of<meta::to_decayed_type<S>, T>;

        template<typename S, template<auto...> typename T>
        concept specialization_of_nttp_v = meta::specialization_of_nttp_v<meta::to_decayed_type<S>, T>;

        template<typename S, template<class, auto...> typename T>
        concept specialization_of_nttp_tv = meta::specialization_of_nttp_tv<meta::to_decayed_type<S>, T>;

        template<typename S, template<class, auto, class...> typename T>
        concept specialization_of_nttp_tvt = meta::specialization_of_nttp_tvt<meta::to_decayed_type<S>, T>;

        template<typename S, template<class, class, auto...> typename T>
        concept specialization_of_nttp_ttv = meta::specialization_of_nttp_ttv<meta::to_decayed_type<S>, T>;

        template<typename S, template<class, auto, template<class> class...> typename T>
        concept specialization_of_nttp_tvc = meta::specialization_of_nttp_tvc<meta::to_decayed_type<S>, T>;

        template<typename S, template<class, class, auto, template<class> class...> typename T>
        concept specialization_of_nttp_ttvc = meta::specialization_of_nttp_ttvc<meta::to_decayed_type<S>, T>;

        CONCEPTS(meta::to_decayed_type)
    } // namespace decayed

    namespace plain {
        template<typename S, template<class...> typename T>
        concept specialization_of = meta::specialization_of<meta::to_plain_type<S>, T>;

        template<typename S, template<auto...> typename T>
        concept specialization_of_nttp_v = meta::specialization_of_nttp_v<meta::to_plain_type<S>, T>;

        template<typename S, template<class, auto...> typename T>
        concept specialization_of_nttp_tv = meta::specialization_of_nttp_tv<meta::to_plain_type<S>, T>;

        template<typename S, template<class, auto, class...> typename T>
        concept specialization_of_nttp_tvt = meta::specialization_of_nttp_tvt<meta::to_plain_type<S>, T>;

        template<typename S, template<class, class, auto...> typename T>
        concept specialization_of_nttp_ttv = meta::specialization_of_nttp_ttv<meta::to_plain_type<S>, T>;

        template<typename S, template<class, auto, template<class> class...> typename T>
        concept specialization_of_nttp_tvc = meta::specialization_of_nttp_tvc<meta::to_plain_type<S>, T>;

        template<typename S, template<class, class, auto, template<class> class...> typename T>
        concept specialization_of_nttp_ttvc = meta::specialization_of_nttp_ttvc<meta::to_plain_type<S>, T>;

        CONCEPTS(meta::to_plain_type)
    } // namespace plain
}}} // namespace stormkit::core::meta

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit { inline namespace core { namespace meta::details {
    template<typename T, typename U>
    struct forward_const_to {
      private:
        using T1 = remove_indirections_of<T>;
        using U1 = conditional<const_qualified<T1>, add_const_to<U>, U>;
        using U2 = conditional<volatile_qualified<T1>, add_volatile_to<U1>, U1>;

      public:
        using type = U2;
    };

    template<typename T, typename U>
    struct forward_ref_to {
      private:
        using U2 = conditional<lvalue_ref<T>, add_lvalue_ref_to<U>, U>;
        using U3 = conditional<rvalue_ref<T>, add_rvalue_ref_to<U2>, U2>;

      public:
        using type = U2;
    };
}}} // namespace stormkit::core::meta::details
