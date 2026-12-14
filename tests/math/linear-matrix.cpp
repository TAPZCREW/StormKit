// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.math;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;
using namespace stormkit::math::literals;
using namespace std::literals;

using stormkit::math::col;
using stormkit::math::row;

namespace stdv = std::views;

namespace {
    auto _ = test::test_suite {
        "core.math.linear.matrix",
        {
          { "linear.matrix.view_of.linear",
            [] static {
                auto a = math::imat4 { 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 3, 4, 0, 0, 0 };
                EXPECTS((a[0, 0] == 0));
                EXPECTS((a[0, 1] == 1));
                EXPECTS((a[1, 2] == 2));

                const auto span  = view_of(a);
                auto       span2 = mutable_view_of(a);

                EXPECTS(span[0] == 0);
                EXPECTS(span[1] == 1);

                span2[0] = 1;

                EXPECTS(span[0] == 1);
            } },
          { "linear.matrix.operator[]",
            [] static {
                auto a = math::imat4 { 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 3, 4, 0, 0, 0 };
                EXPECTS((a[0, 0] == 0));
                EXPECTS((a[0, 1] == 1));
                EXPECTS((a[row, 0][0] == 0));
                EXPECTS((a[row, 0][1] == 1));
                EXPECTS((a[0, 0] == 0));
                EXPECTS((a[0, 1] == 1));

                a[0, 1] = 5;

                EXPECTS((a[0, 1] == 5));
                EXPECTS((a[0_row][1] == 5));
                EXPECTS((a[0, 1] == 5));
            } },
          {
            "linear.matrix.determinant",
            [] static {
                const auto det_1 = math::determinant(math::imat2 { 2, 1, 4, 5 });
                EXPECTS(det_1 == 6);

                const auto det_2 = math::determinant(math::imat3 { 2, 1, 1, 1, 0, 1, 0, 3, 1 });
                EXPECTS(det_2 == -4);

                const auto det_3 = math::determinant(math::imat4 { 2, 1, 1, 8, 1, 0, 1, 0, 0, 3, 1, -3, 7, 2, 3, 1 });
                EXPECTS(det_3 == 114);
            },
          }, {
            "linear.matrix.transpose",
            [] static {
                const auto a = math::mat3x4<i32> {
                    { 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 3 }
                };

                const auto result = math::transpose(a);
                EXPECTS(result.row_extent() == 4);
                EXPECTS(result.col_extent() == 3);
                // std::println("\n{}\n{}", a, result);
                // for (auto [i, j] : multi_range(4, 3)) std::println("[{} {}] = {}", i, j, result[i, j]);

                EXPECTS((result[1, 0] == 1));
                EXPECTS((result[2, 1] == 2));
                EXPECTS((result[3, 2] == 3));

                EXPECTS((result[1, 2] == 0));
                EXPECTS((result[2, 3] == 0));
                EXPECTS((result[3, 0] == 0));

                const auto b = math::mat3x4<i32> {
                    0, 1, 0, //
                    0, 0, 2, //
                    0, 0, 0, //
                    0, 0, 0,
                }; //

                const auto result2 = math::transpose(b);
                EXPECTS((result[1, 0] == 1));
                EXPECTS((result[2, 1] == 2));

                EXPECTS((result[0, 1] == 0));
                EXPECTS((result[1, 2] == 0));
            }

            ,
          }, {
            "linear.matrix.is_inversible",
            [] static {
                EXPECTS(math::is_inversible(math::imat2 { -3, 1, 5, 0 }));
                EXPECTS(not math::is_inversible(math::mat<int, 2, 3> { 2, 3, 4, 2, 1, 8 }));
            },
          }, {
            "linear.matrix.cofactor",
            [] static {
                const auto a        = math::fmat2 { 1.f, 2.f, 3.f, 4.f };
                const auto result_1 = math::cofactor(a);
                EXPECTS(is(result_1[0, 0], 4));
                EXPECTS(is(result_1[0, 1], -3.f));
                EXPECTS(is(result_1[1, 0], -2.f));
                EXPECTS(is(result_1[1, 1], 1.f));

                const auto b        = math::fmat3 { 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 8.f };
                const auto result_2 = math::cofactor(b);
                EXPECTS(is(result_2[0, 0], -8.f));
                EXPECTS(is(result_2[0, 1], 10.f));
                EXPECTS(is(result_2[0, 2], -3.f));
                EXPECTS(is(result_2[1, 0], 8.f));
                EXPECTS(is(result_2[1, 1], -13.f));
                EXPECTS(is(result_2[1, 2], 6.f));
                EXPECTS(is(result_2[2, 0], -3.f));
                EXPECTS(is(result_2[2, 1], 6.f));
                EXPECTS(is(result_2[2, 2], -3.f));
            },
          }, {
            "linear.matrix.inverse",
            [] static {
                const auto a        = math::fmat2 { 1.f, 2.f, 3.f, 4.f };
                const auto result_1 = math::inverse(a);
                EXPECTS(is(result_1[0, 0], -2.f));
                EXPECTS(is(result_1[0, 1], 1.f));
                EXPECTS(is(result_1[1, 0], 3.f / 2.f));
                EXPECTS(is(result_1[1, 1], -1.f / 2.f));

                const auto b        = math::fmat3 { 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 8.f };
                const auto result_2 = math::inverse(b);
                EXPECTS(is(result_2[0, 0], -8.f / 3.f));
                EXPECTS(is(result_2[0, 1], 8.f / 3.f));
                EXPECTS(is(result_2[0, 2], -1.f));
                EXPECTS(is(result_2[1, 0], 10.f / 3.f));
                EXPECTS(is(result_2[1, 1], -13.f / 3.f));
                EXPECTS(is(result_2[1, 2], 2.f));
                EXPECTS(is(result_2[2, 0], -1.f));
                EXPECTS(is(result_2[2, 1], 2.f));
                EXPECTS(is(result_2[2, 2], -1.f));
            },
          }, {
            "linear.matrix.is_orthogonal",
            [] static {
                EXPECTS(math::is_orthogonal(math::imat3 { 0, 1, 0, 0, 0, 1, 1, 0, 0 }));
                EXPECTS(not math::is_orthogonal(math::mat<int, 2, 3> {}));
            },
          }, {
            "linear.matrix.mul.scalar",
            [] static {
                const auto a = math::imat4 { 22, 0, 0, 0, 0, 4, 0, 0, 0, 0, 8, 0, 0, 0, 0, 10 };
                const auto b = 2;

                const auto result = math::mul(a, b);
                EXPECTS((result[0, 0] == 44));
                EXPECTS((result[1, 1] == 8));
                EXPECTS((result[2, 2] == 16));
                EXPECTS((result[3, 3] == 20));
            },
          }, {
            "linear.matrix.div.scalar",
            [] static {
                const auto a = math::imat4 { 22, 0, 0, 0, 0, 4, 0, 0, 0, 0, 8, 0, 0, 0, 0, 10 };
                const auto b = 2;

                const auto result = math::div(a, b);
                EXPECTS((result[0, 0] == 11));
                EXPECTS((result[1, 1] == 2));
                EXPECTS((result[2, 2] == 4));
                EXPECTS((result[3, 3] == 5));
            },
          }, {
            "linear.matrix.mul.matrix",
            [] static {
                const auto a = math::imat4 { 22, 0, 0, 0, 0, 4, 0, 0, 0, 0, 8, 0, 0, 0, 0, 10 };
                const auto b = math::imat4 { 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 10, 0, 0, 0, 0, 26 };

                const auto result = math::mul(a, b);
                EXPECTS((result[0, 0] == 44));
                EXPECTS((result[1, 1] == 4));
                EXPECTS((result[2, 2] == 80));
                EXPECTS((result[3, 3] == 260));
            },
          }, {
            "linear.matrix.div.matrix",
            [] static {
                const auto a = math::fmat2 { 0, 1, 2, 3 };
                const auto b = math::fmat2 { 1, 2, 3, 4 };

                const auto result = math::div(a, b);
                EXPECTS(is(result[0, 0], 3.f / 2.f));
                EXPECTS(is(result[0, 1], -1.f / 2.f));
                EXPECTS(is(result[1, 0], 1.f / 2.f));
                EXPECTS(is(result[1, 1], 1.f / 2.f));
            },
          }, {
            "linear.matrix.translate",
            [] static {
                constexpr auto a = math::fmat4::identity();
                const auto     b = math::fvec3 { 3, 2, 3 };

                const auto result = math::translate(a, b);
                EXPECTS((result[0, 0] == 1));
                EXPECTS((result[1, 1] == 1));
                EXPECTS((result[2, 2] == 1));
                EXPECTS((result[0, 3] == 3));
                EXPECTS((result[1, 3] == 2));
                EXPECTS((result[2, 3] == 3));
                EXPECTS((result[3, 3] == 1));
            },
          }, {
            "linear.matrix.scale",
            [] static {
                const auto a = math::imat4::identity();
                const auto b = math::ivec3 { 3, 2, 3 };

                const auto result = math::scale(a, b);
                EXPECTS((result[0, 0] == 3));
                EXPECTS((result[1, 1] == 2));
                EXPECTS((result[2, 2] == 3));
                EXPECTS((result[3, 3] == 1));
            },
          }, { "linear.matrix.as_string",
            [] static {
                constexpr auto OUTPUT =
                  R"([mat4x3: |  1,   2,   3|
         |  4,   5,   6|
         |  7,   8,   9|
         | 10,  11,  12|])"sv;
                auto a = math::imat4x3 {
                    { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 }
                };
                using T = decltype(a);

                const auto as_string = as<string>(a);
                EXPECTS((as_string == OUTPUT));
            } },
          { "linear.matrix.rotate",
            [] static {
                const auto m = math::rotate(math::fmat4::identity(), math::radians(90.f), math::fvec3 { 0.f, 1.f, 0.f });

                EXPECTS(std::abs(m[0, 0]) < 1e-5f);
                EXPECTS(std::abs(m[1, 0]) < 1e-5f);
                EXPECTS(std::abs(m[2, 0] + 1.f) < 1e-5f);
                EXPECTS(std::abs(m[0, 1]) < 1e-5f);
                EXPECTS(std::abs(m[1, 1] - 1.f) < 1e-5f);
                EXPECTS(std::abs(m[2, 1]) < 1e-5f);
                EXPECTS(std::abs(m[0, 2] - 1.f) < 1e-5f);
                EXPECTS(std::abs(m[1, 2]) < 1e-5f);
                EXPECTS(std::abs(m[2, 2]) < 1e-5f);
                EXPECTS(std::abs(m[3, 3] - 1.f) < 1e-5f);
            } },
          { "linear.matrix.rotate.orthonormal",
            [] static {
                // rotate() must yield a proper rotation (det == 1, R * R^T == I) for any
                // angle and axis; the 90 deg case alone hides missing (1 - cos) terms.
                const auto axes = std::array<math::fvec3, 3> {
                    math::fvec3 { 0.f, 1.f, 0.f },
                    math::fvec3 { 1.f, 0.f, 0.f },
                    math::normalize(math::fvec3 { 1.f, 2.f, 3.f })
                };

                for (const auto& axis : axes) {
                    for (const auto degrees : { 0.f, 30.f, 60.f, 120.f, 180.f, 270.f, 359.f }) {
                        const auto m = math::rotate(math::fmat4::identity(), math::radians(degrees), axis);

                        EXPECTS(std::abs(math::determinant(m) - 1.f) < 1e-4f);

                        const auto gram = math::mul(m, math::transpose(m));
                        for (auto i : stdv::iota(0u, 4u)) {
                            for (auto j : stdv::iota(0u, 4u)) {
                                const auto expected = (i == j) ? 1.f : 0.f;
                                EXPECTS(std::abs(gram[i, j] - expected) < 1e-4f);
                            }
                        }
                    }
                }
            } },
          { "linear.matrix.rotate.half_turn",
            [] static {
                // 180 deg around Y maps x to -x and z to -z, leaving y untouched.
                const auto m = math::rotate(math::fmat4::identity(), math::radians(180.f), math::fvec3 { 0.f, 1.f, 0.f });

                EXPECTS(std::abs(m[0, 0] + 1.f) < 1e-5f);
                EXPECTS(std::abs(m[1, 1] - 1.f) < 1e-5f);
                EXPECTS(std::abs(m[2, 2] + 1.f) < 1e-5f);
                EXPECTS(std::abs(m[0, 2]) < 1e-5f);
                EXPECTS(std::abs(m[2, 0]) < 1e-5f);
            } },
          { "linear.matrix.look_at",
            [] static {
                // Camera at +Z looking at the origin: the view basis must have x = right (+X),
                // y = up (+Y) and z = forward (-Z), so a point east of the target lands on the
                // positive x side and the target sits in front (positive z).
                const auto v = math::look_at(math::fvec3 { 0.f, 0.f, 5.f },
                                             math::fvec3 { 0.f, 0.f, 0.f },
                                             math::fvec3 { 0.f, 1.f, 0.f });

                EXPECTS(std::abs(v[0, 0] - 1.f) < 1e-5f);
                EXPECTS(std::abs(v[1, 1] - 1.f) < 1e-5f);
                EXPECTS(std::abs(v[2, 2] + 1.f) < 1e-5f);
                EXPECTS(std::abs(v[3, 2] - 5.f) < 1e-5f);
                EXPECTS(std::abs(v[3, 3] - 1.f) < 1e-5f);
                EXPECTS(std::abs(v[0, 2]) < 1e-5f);
                EXPECTS(std::abs(v[2, 0]) < 1e-5f);
                EXPECTS(std::abs(v[3, 0]) < 1e-5f);
                EXPECTS(std::abs(v[3, 1]) < 1e-5f);

                // Pitched camera (as in the textured cube example): x must stay +X.
                const auto pitched = math::look_at(math::fvec3 { 0.f, 3.f, 5.f },
                                                   math::fvec3 { 0.f, 0.f, 0.f },
                                                   math::fvec3 { 0.f, 1.f, 0.f });
                EXPECTS(std::abs(pitched[0, 0] - 1.f) < 1e-5f);
                EXPECTS(std::abs(pitched[1, 1] - 0.8574929f) < 1e-5f);
                EXPECTS(std::abs(pitched[2, 2] + 0.8574929f) < 1e-5f);
            } },
          },
    };
} // namespace
