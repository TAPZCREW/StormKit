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
        "core.math.combinatoric",
        {
          { "combinatoric.factoriel.integral",
            [] static noexcept {
                EXPECTS(math::factoriel(0) == 1);
                EXPECTS(math::factoriel(1) == 1);
                EXPECTS(math::factoriel(2) == 2);
                EXPECTS(math::factoriel(5) == 120);
                EXPECTS(math::factoriel(10) == 3628800);
                EXPECTS(math::factoriel(13_i64) == 6227020800_i64);
            } },
          { "combinatoric.factoriel.unsigned",
            [] static noexcept {
                EXPECTS(math::factoriel(0_u8) == 1_u8);
                EXPECTS(math::factoriel(4_u8) == 24_u8);
                EXPECTS(math::factoriel(0_u32) == 1_u32);
                EXPECTS(math::factoriel(6_u64) == 720_u64);
            } },
          { "combinatoric.factoriel.negative",
            [] static noexcept {
                EXPECTS(math::factoriel(-5) == 120);
                EXPECTS(math::factoriel(-1) == 1);
            } },
          { "combinatoric.factoriel.floating_point",
            [] static noexcept {
                EXPECTS(math::factoriel(0.f) == 1.f);
                EXPECTS(math::factoriel(5.f) == 120.f);
                EXPECTS(math::factoriel(6.) == 720.);
            } },
          { "combinatoric.factoriel.loop_path",
            [] static noexcept {
                EXPECTS(math::factoriel(15_i64) == 1307674368000_i64);
                EXPECTS(math::factoriel(20_i64) == 2432902008176640000_i64);
                EXPECTS(math::factoriel(15.) == 1307674368000.);
            } },
          }
    };
} // namespace