// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

#include <cstdlib>

import std;

import stormkit.core;
import stormkit.platform.win32;

using namespace stormkit;

namespace {
    auto build_args(int argc, char** argv) -> dynarray<string_view> {
        auto args = dynarray<string_view> {};
        args.reserve(as<usize>(argc));

        for (auto i : stormkit::range<usize>(argc)) args.emplace_back(argv[i]);

        return args;
    }
} // namespace

extern auto user_main(array_view<const string_view>) -> int;

auto main(int argc, char** argv) -> int {
    const auto args = build_args(argc, argv);

    open_console(false);

    setup_signal_handler();
    set_current_thread_name("stormkit:main_thread");

    return user_main(args);
}

auto WinMain(::win32::HINSTANCE, ::win32::HINSTANCE, ::win32::LPSTR, int) -> int {
    const auto args = build_args(__argc, __argv);

    open_console(false);

    setup_signal_handler();
    set_current_thread_name("stormkit:main_thread");

    return user_main(args);
}
