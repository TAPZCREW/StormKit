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
    enum class color : u8 {
        red   = 0,
        green = 1,
        blue  = 2,
    };

    enum class big_flag : i64 {
        first  = 1,
        second = 2,
    };

    auto _ = test::test_suite {
        "core.typesafe.safecasts.enumeration",
        {
          { "enumeration.from_arithmetic",
            [] static noexcept {
                EXPECTS(as<color>(1_u8) == color::green);
                EXPECTS(as<color>(2_i32) == color::blue);
                EXPECTS(as<color>(1_b) == color::green);
                EXPECTS(as<big_flag>(1_i64) == big_flag::first);
            } },
          { "enumeration.to_arithmetic",
            [] static noexcept {
                EXPECTS(as<u8>(color::green) == 1_u8);
                EXPECTS(as<i32>(color::blue) == 2);
                EXPECTS(as<i64>(big_flag::second) == 2);
                EXPECTS(as<f32>(color::blue) == 2.f);
            } },
          { "enumeration.underlying",
            [] static noexcept {
                static_assert(meta::is<decltype(as<underlying>(color::red)), u8>);
                EXPECTS(as<underlying>(color::blue) == 2_u8);
                static_assert(meta::is<decltype(as<underlying>(big_flag::first)), i64>);
                EXPECTS(as<underlying>(big_flag::second) == 2_i64);
            } },
          { "enumeration.byte_roundtrip",
            [] static noexcept {
                EXPECTS(as<byte>(color::blue) == 2_b);
                EXPECTS(as<color>(2_b) == color::blue);
            } },
          { "enumeration.roundtrip",
            [] static noexcept {
                EXPECTS(as<u8>(as<color>(1_u8)) == 1_u8);
                EXPECTS(as<i64>(as<big_flag>(2_i64)) == 2_i64);
            } },
          }
    };
} // namespace