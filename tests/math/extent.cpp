// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.math;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace {
    auto _ = test::test_suite {
        "core.math.extent",
        {
          { "extent.tuple_protocol",
            [] static noexcept {
                static_assert(std::tuple_size_v<math::uextent2> == 2);
                static_assert(std::tuple_size_v<math::uextent3> == 3);
                static_assert(std::same_as<std::tuple_element_t<0, math::fextent2>, float>);
                static_assert(std::same_as<std::tuple_element_t<2, math::iextent3>, int>);
                EXPECTS(true);
            } },
          { "extent.structured_bindings",
            [] static noexcept {
                const auto e         = math::uextent2 { 1u, 2u };
                auto [width, height] = e;
                EXPECTS(width == 1u);
                EXPECTS(height == 2u);

                const auto d      = math::uextent3 { 1u, 2u, 3u };
                auto [dw, dh, dd] = d;
                EXPECTS(dw == 1u);
                EXPECTS(dh == 2u);
                EXPECTS(dd == 3u);
            } },
          { "extent.structured_bindings.reference",
            [] static noexcept {
                auto e                = math::iextent2 { 1, 2 };
                auto& [width, height] = e;
                width                 = 7;
                EXPECTS(e[0] == 7);

                const auto& [cw, ch] = e;
                EXPECTS(cw == 7);
                EXPECTS(ch == 2);
            } },
          }
    };
} // namespace
