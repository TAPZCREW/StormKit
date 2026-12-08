// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

export module stormkit.math.combinatoric;

import std;

import stormkit.core.types;
import stormkit.core.typesafe;
import stormkit.core.meta;
import stormkit.core.contract;

import stormkit.math.arithmetic;

namespace stdr = std::ranges;

export namespace stormkit::math {
    namespace details {
        inline constexpr auto ftable = array<u64, 14> {
            1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880, 3628800, 39916800, 479001600, 6227020800
        };
    }

    template<core::meta::arithmetic T>
    constexpr auto factoriel(T n) noexcept -> T;
} // namespace stormkit::math

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::math {
    /////////////////////////////////////
    /////////////////////////////////////
    template<core::meta::arithmetic T>
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto factoriel(T n) noexcept -> T {
        if constexpr (core::meta::integral<T>) {
            const auto i = [](auto n) static noexcept {
                if constexpr (core::meta::signed_integer<T>) return abs(n);
                else
                    return static_cast<usize>(n);
            }(n);

            if constexpr (sizeof(T) <= 4) {
                expects(details::ftable[i], "factoriel<i8> with n >= 5 result in integer overflow");
                return static_cast<T>(details::ftable[i]);
            } else {
                if (i < stdr::size(details::ftable)) return static_cast<T>(details::ftable[i]);
            }
        }

        auto res = T { 1 };
        for (auto i = T { 2 }; i <= n; ++i) res *= i;
        return res;
    }
} // namespace stormkit::math
