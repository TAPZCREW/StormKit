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
        "core.typesafe.safecasts.byte",
        {
          { "byte.from_arithmetic",
            [] static noexcept {
                EXPECTS(as<byte>(1_i8) == 1_b);
                EXPECTS(as<byte>(1_i16) == 1_b);
                EXPECTS(as<byte>(1_i32) == 1_b);
                EXPECTS(as<byte>(1_i64) == 1_b);
                EXPECTS(as<byte>(1_i128) == 1_b);

                EXPECTS(as<byte>(1_u8) == 1_b);
                EXPECTS(as<byte>(1_u16) == 1_b);
                EXPECTS(as<byte>(1_u32) == 1_b);
                EXPECTS(as<byte>(1_u64) == 1_b);
                EXPECTS(as<byte>(1_u128) == 1_b);

                EXPECTS(as<byte>(1.0f) == 1_b);
                EXPECTS(as<byte>(1.0) == 1_b);
            } },
          { "byte.to_arithmetic",
            [] static noexcept {
                EXPECTS(as<i8>(1_b) == 1);
                EXPECTS(as<u8>(1_b) == 1_u8);
                EXPECTS(as<i32>(255_b) == 255);
                EXPECTS(as<u64>(255_b) == 255_u64);
                EXPECTS(as<f32>(255_b) == 255.f);
                EXPECTS(as<f64>(255_b) == 255.);
            } },
          { "byte.roundtrip",
            [] static noexcept {
                EXPECTS(as<byte>(as<i32>(128_b)) == 128_b);
                EXPECTS(as<byte>(as<u16>(7_b)) == 7_b);
                EXPECTS(as<byte>(as<f32>(42_b)) == 42_b);
            } },
          }
    };
} // namespace