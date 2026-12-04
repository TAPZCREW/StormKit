// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.math;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;
using namespace std::literals;

namespace {
    auto _ = test::test_suite {
        "core.math.linear.vector",
        {
          { "linear.vector.operator[]",
            [] static {
                auto a = math::ivec2 { 2, 3 };
                EXPECTS(a[0] == 2);
                const auto c = math::ivec3 { 1, 3, 3 };
                EXPECTS(c[1] == 3);
                const auto b = math::ivec4 { 5, 3, 9, 2 };
                EXPECTS(b[2] == 9);

                a[0] = 5;
            } },
          { "linear.vector.swizzle",
            [] static {
                const auto a = math::ivec3 { 1, 3, 3 };
                const auto b = a.xyx();

                EXPECTS(b->x == a->x);
                EXPECTS(b->y == a->y);
                EXPECTS(b->z == a->x);
            } },
          { "linear.vector.as",
            [] static {
                const auto a = math::uvec2 { 2u, 3u };
                const auto f = as<f32>(a);
                EXPECTS(f->x == 2.f);
                EXPECTS(f->y == 3.f);

                const auto i = as<i32>(math::fvec3 { 1.5f, 3.f, 7.f });
                EXPECTS(i->x == 1);
                EXPECTS(i->y == 3);
                EXPECTS(i->z == 7);
            } },
          {
            "linear.vector.add",
            [] static {
                const auto a = math::ivec2 { 2, 3 };
                const auto b = math::ivec2 { 3, 2 };

                const auto result = add(a, b);
                EXPECTS(result->x == 5);
                EXPECTS(result->y == 5);
            },
          }, {
            "linear.vector.sub",
            [] static {
                const auto a = math::ivec2 { 2, 3 };
                const auto b = math::ivec2 { 3, 2 };

                const auto result = sub(a, b);
                EXPECTS(result->x == -1);
                EXPECTS(result->y == 1);
            },
          }, {
            "linear.vector.mul",
            [] static {
                const auto a = math::ivec2 { 10, 6 };

                const auto result = mul(a, 2);
                EXPECTS(result->x == 20);
                EXPECTS(result->y == 12);
            },
          }, {
            "linear.vector.div",
            [] static {
                const auto a = math::ivec2 { 10, 6 };

                const auto result = div(a, 2);
                EXPECTS(result->x == 5);
                EXPECTS(result->y == 3);
            },
          }, {
            "linear.vector.dot",
            [] static {
                const auto a = math::ivec2 { 2, 3 };
                const auto b = math::ivec2 { 3, 2 };

                EXPECTS(math::dot(a, b) == 12);
            },
          }, {
            "linear.vector.cross",
            [] static {
                const auto a = math::ivec3 { 2, 3, 2 };
                const auto b = math::ivec3 { 3, 2, 3 };

                const auto result = math::cross(a, b);
                EXPECTS(result->x == 5 and result->y == 0 and result->z == -5);
            },
          }, {
            "linear.vector.normalize",
            [] static {
                const auto a = math::fvec2 {
                    1,
                    2,
                };

                const auto result = math::normalize(a);
                EXPECTS(is(result->x, 1.f / std::sqrt(1.f + 4.f)));
                EXPECTS(result->y == 2.f / std::sqrt(1.f + 4.f));
            },
          }, {
            "linear.vector.structured_bindings",
            [] static noexcept {
                static_assert(std::tuple_size_v<math::fvec3> == 3);

                auto v         = math::ivec3 { 1, 2, 3 };
                auto [x, y, z] = v;
                EXPECTS(x == 1);
                EXPECTS(y == 2);
                EXPECTS(z == 3);

                auto& [rx, ry, rz] = v;
                rz                 = 9;
                EXPECTS(v[2] == 9);

                const auto& [cx, cy, cz] = v;
                EXPECTS(cx == 1);
                EXPECTS(cz == 9);
            },
          }, },
    };
} // namespace
