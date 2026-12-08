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
          { "geometry.rect.hash",
            [] static {
                static_assert(meta::has_hasher<math::irect>);

                const auto r = math::irect { 1, 2, 3, 4 };
                EXPECTS(hash_of<hash64>(r) == hash_of<hash64>(math::irect { 1, 2, 3, 4 }));
            } },
          { "geometry.bounding_rect.hash",
            [] static {
                static_assert(meta::has_hasher<math::ibounding_rect>);

                const auto br = math::ibounding_rect { 1, 2, 6, 8 };
                EXPECTS(hash_of<hash64>(br) == hash_of<hash64>(math::ibounding_rect { 1, 2, 6, 8 }));
            } },
          { "geometry.rect.structured_bindings",
            [] static noexcept {
                static_assert(std::tuple_size_v<math::irect> == 4);

                const auto r               = math::irect { 1, 2, 3, 4 };
                auto [x, y, width, height] = r;
                EXPECTS(x == 1);
                EXPECTS(y == 2);
                EXPECTS(width == 3);
                EXPECTS(height == 4);
            } },
          { "geometry.bounding_rect.structured_bindings",
            [] static noexcept {
                static_assert(std::tuple_size_v<math::ibounding_rect> == 4);

                const auto br                   = math::ibounding_rect { 1, 2, 6, 8 };
                auto [left, top, right, bottom] = br;
                EXPECTS(left == 1);
                EXPECTS(top == 2);
                EXPECTS(right == 6);
                EXPECTS(bottom == 8);
            } },
          }
    };
} // namespace
