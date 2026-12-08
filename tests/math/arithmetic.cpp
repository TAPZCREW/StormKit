// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.math;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;
using namespace stormkit::literals;

namespace {
    auto _ = test::test_suite {
        "core.math.arithmetic",
        {
          { "arithmetic.floor",
            [] static noexcept {
                EXPECTS(math::floor(1.7f) == 1.f);
                EXPECTS(math::floor(1.2) == 1.);
                EXPECTS(math::floor(-1.2f) == -2.f);
                EXPECTS(math::floor(-2.) == -2.);
                EXPECTS(math::floor(3) == 3);
            } },
          { "arithmetic.log",
            [] static noexcept {
                EXPECTS(math::log2(1.0) == 0.0);
                EXPECTS(math::log2(8.0) == 3.0);
                EXPECTS(math::log2(1024.0) == 10.0);
                EXPECTS(math::log10(1.0) == 0.0);
                EXPECTS(math::log10(100.0) == 2.0);
                EXPECTS(math::log10(1000000.0) == 6.0);
            } },
          { "arithmetic.min_max",
            [] static noexcept {
                EXPECTS(math::min(3, 5) == 3);
                EXPECTS(math::min(5, 3) == 3);
                EXPECTS(math::min(-1, -2) == -2);
                EXPECTS(math::max(3, 5) == 5);
                EXPECTS(math::max(5, 3) == 5);
                EXPECTS(math::max(-1, -2) == -1);
                EXPECTS(math::min(1.5f, 2.5f) == 1.5f);
                EXPECTS(math::max(1.5f, 2.5f) == 2.5f);
            } },
          { "arithmetic.scale.integral",
            [] static noexcept {
                EXPECTS(math::scale(5, 0, 10, 0, 100) == 50);
                EXPECTS(math::scale(0, 0, 10, 0, 100) == 0);
                EXPECTS(math::scale(10, 0, 10, 0, 100) == 100);
                EXPECTS(math::scale(5, 0, 10, -50, 50) == 0);
            } },
          { "arithmetic.scale.floating_point",
            [] static noexcept {
                EXPECTS(math::scale(0.5f, 0.f, 1.f, 0.f, 100.f) == 50.f);
                EXPECTS(math::scale(0.25, 0., 1., 0., 10.) == 2.5);
                EXPECTS(math::scale(-1.f, 0.f, 1.f, 0.f, 100.f) == 0.f);
                EXPECTS(math::scale(2.f, 0.f, 1.f, 0.f, 100.f) == 100.f);
            } },
          { "arithmetic.scale.mixed_types",
            [] static noexcept { EXPECTS(is(math::scale(5_u8, 0_u8, 10_u8, 0.f, 100.f), 50.f)); } },
          { "arithmetic.abs",
            [] static noexcept {
                EXPECTS(math::abs(-5) == 5);
                EXPECTS(math::abs(5) == 5);
                EXPECTS(math::abs(0) == 0);
                EXPECTS(math::abs(-5.5f) == 5.5f);
                EXPECTS(math::abs(3_u8) == 3);
            } },
          { "arithmetic.is_positive",
            [] static noexcept {
                EXPECTS(math::is_positive(1));
                EXPECTS(math::is_positive(0));
                EXPECTS(not math::is_positive(-1));
                EXPECTS(math::is_positive(0.5f));
                EXPECTS(not math::is_positive(-0.5f));
                EXPECTS(math::is_positive(7_u8));
            } },
          { "arithmetic.is_negative",
            [] static noexcept {
                EXPECTS(math::is_negative(-1));
                EXPECTS(not math::is_negative(0));
                EXPECTS(not math::is_negative(1));
                EXPECTS(math::is_negative(-0.5f));
                EXPECTS(not math::is_negative(3_u8));
            } },
          }
    };
} // namespace