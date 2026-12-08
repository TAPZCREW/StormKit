// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit::core;
using namespace stormkit::literals;

namespace {
    auto _ = test::test_suite {
        "core.typesafe.safecasts.float",
        {
          { "float.from_integral",
            [] static noexcept {
                EXPECTS(as<f32>(1_i8) == 1.f);
                EXPECTS(as<f32>(1_i32) == 1.f);
                EXPECTS(as<f32>(1_i64) == 1.f);
                EXPECTS(as<f32>(1_i128) == 1.f);

                EXPECTS(as<f64>(1_u8) == 1.);
                EXPECTS(as<f64>(1_u32) == 1.);
                EXPECTS(as<f64>(1_u64) == 1.);
                EXPECTS(as<f64>(1_u128) == 1.);

                EXPECTS(as<f32>(byte { 1 }) == 1.f);
            } },
          { "float.to_integral",
            [] static noexcept {
                EXPECTS(as<i8>(1.f) == 1);
                EXPECTS(as<i32>(42.f) == 42);
                EXPECTS(as<i64>(2.) == 2);
                EXPECTS(as<u32>(7.f) == 7_u32);
                EXPECTS(as<u64>(7.) == 7_u64);
            } },
          { "float.float_cast",
            [] static noexcept {
                EXPECTS(as<f32>(1.5) == 1.5f);
                EXPECTS(as<f64>(1.5f) == 1.5);
                EXPECTS(is(as<f32>(1.5), 1.5));
            } },
          { "float.is.equal",
            [] static noexcept {
                EXPECTS(is(1.5f, 1.5));
                EXPECTS(is(1.5, 1.5f));
                EXPECTS(is(19.f, 19));
                EXPECTS(not is(1.5f, 2.5f));
                EXPECTS(is(1_i32, 1.0f));
                EXPECTS(not is(1_i32, 1.5f));
            } },
          { "float.roundtrip",
            [] static noexcept {
                EXPECTS(as<f32>(as<i32>(42.f)) == 42.f);
                EXPECTS(as<f64>(as<u64>(7.)) == 7.);
                EXPECTS(as<f32>(as<f64>(1.25)) == 1.25f);
            } },
          }
    };
} // namespace