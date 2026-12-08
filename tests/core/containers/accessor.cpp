// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit::core;

namespace {
    using array_type = std::array<u32, 2>;

    template<usize Index>
    using accessor_type = element_accessor<array_type&, u32, Index>;

    template<typename Accessor>
    concept add_assign_accessible = requires(Accessor accessor) { accessor += 1; };

    auto _ = test::test_suite {
        "core.containers.accessor",
        {
          { "binary",
            [] {
                array_type values { 3, 5 };

                auto first  = accessor_type<0> { values };
                auto second = accessor_type<1> { values };

                EXPECTS(first + 2 == 5);
                EXPECTS(2 + first == 5);
                EXPECTS(first + second == 8);

                EXPECTS(second - first == 2);
                EXPECTS(first - 1 == 2);

                EXPECTS(first * second == 15);
                EXPECTS(first * 2 == 6);

                EXPECTS(second / first == 1);
                EXPECTS(second % first == 2);
            } },
          { "unary",
            [] {
                std::array<int, 2> values { -3, 5 };

                auto first = element_accessor<std::array<int, 2>&, int, 0> { values };

                EXPECTS(-first == 3);
                EXPECTS(+first == -3);
            } },
          { "assign",
            [] {
                array_type values { 3, 5 };

                auto first = accessor_type<0> { values };

                first += 2;
                EXPECTS(values[0] == 5);

                first -= 1;
                EXPECTS(values[0] == 4);

                first *= 2;
                EXPECTS(values[0] == 8);

                first /= 3;
                EXPECTS(values[0] == 2);

                first %= 2;
                EXPECTS(values[0] == 0);
            } },
          { "comparison",
            [] {
                array_type values { 3, 5 };
                array_type others { 1, 9 };

                auto first  = accessor_type<0> { values };
                auto second = accessor_type<1> { values };
                auto third  = accessor_type<0> { others };

                EXPECTS(first < second);
                EXPECTS(second > first);
                EXPECTS(third < first);
                EXPECTS(first <= second);
                EXPECTS(second >= first);
                EXPECTS(first == second - 2);
                EXPECTS(first != third);
                EXPECTS(first + 2 == second);
            } },
          { "const_storage",
            [] {
                const array_type values { 3, 5 };

                using const_accessor = element_accessor<const array_type&, u32, 0>;

                auto first  = const_accessor { values };
                auto second = element_accessor<const array_type&, u32, 1> { values };

                EXPECTS(first + 2 == 5);
                EXPECTS(first * second == 15);
                EXPECTS(not add_assign_accessible<const_accessor>);
            } },
          }
    };
} // namespace
