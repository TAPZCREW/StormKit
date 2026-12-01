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
        "core.math.geometry",
        {
          { "geometry.rect.format",
            [] static {
                const auto r = math::irect { 1, 2, 3, 4 };

                EXPECTS(std::format("{}", r) == "[rect .x = 1, .y = 2, .width = 3, .height = 4]"sv);
            } },
          { "geometry.bounding_rect.format",
            [] static {
                const auto br = math::ibounding_rect { 1, 2, 6, 8 };

                EXPECTS(std::format("{}", br) == "[bounding_rect .left = 1, .top = 2, .right = 6, .bottom = 8]"sv);
            } },
          { "geometry.rect.as_string",
            [] static {
                const auto r = math::irect { 1, 2, 3, 4 };

                EXPECTS(as<string>(r) == std::format("{}", r));
            } },
          { "geometry.bounding_rect.as_string",
            [] static {
                const auto br = math::fbounding_rect { 1.f, 2.f, 6.f, 8.f };

                EXPECTS(as<string>(br) == std::format("{}", br));
            } },
          }
    };
} // namespace
