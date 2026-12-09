// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <csignal>

export module stormkit.test;

import stormkit.core;
import std;

using namespace stormkit;

export namespace test {
    struct test_func {
        string                name;
        std::function<void()> func;
    };

    struct test_suite_holder {
        auto                 has_test(string_view name) noexcept;
        auto                 run_test(string_view name) noexcept;
        auto                 run_tests() noexcept;
        string               name;
        dynarray<test_func>  tests;
        std::source_location location;
    };

    struct test_suite {
        test_suite(string&&              name,
                   dynarray<test_func>&& tests,
                   source_location_arg   location = std::source_location::current()) noexcept;
    };

    auto expects(bool cond, string_view message, source_location_arg location = std::source_location::current()) noexcept;

    auto parse_args(array_view<const string_view> args) noexcept -> void;
    auto run_tests() noexcept -> int;
} // namespace test

// module :private;

using namespace std::literals;

namespace test {
    enum class status {
        PASSED,
        NOT_PASSED,
        CHECK_MARK,
        CROSS_MARK,
    };

    struct test_state {
        dynarray<std::unique_ptr<test_suite_holder>> test_suites;
        bool                                         verbose        = false;
        bool                                         plain          = false;
        bool                                         test_failed    = false;
        bool                                         skipping       = false;
        std::optional<string>                        requested_test = std::nullopt;
        dynarray<string>                             requested_suites {};
        std::optional<string>                        resume_after = std::nullopt;
        string                                       current_test = {};
        std::size_t                                  total_tests  = 0;
        std::size_t                                  passed_tests = 0;
        std::size_t                                  failed_tests = 0;
    };

    namespace {
        constexpr auto STYLE_MAP = make_static_hash_map<status, console_style>({
          { status::PASSED,     console_style { .fg = console_color::black, .bg = console_color::green } },
          { status::NOT_PASSED, console_style { .fg = console_color::black, .bg = console_color::red }   },
          { status::CHECK_MARK,
           console_style {
              .fg = console_color::green,
            }                                                                                            },
          { status::CROSS_MARK,
           console_style {
              .fg = console_color::red,
            }                                                                                            },
        });

        constexpr auto PASSED     = STYLE_MAP.at(status::PASSED) | "Passed"sv;
        constexpr auto NOT_PASSED = STYLE_MAP.at(status::NOT_PASSED) | "Not Passed"sv;
        constexpr auto CHECK_MARK = STYLE_MAP.at(status::CHECK_MARK) | "✔ "sv;
        constexpr auto CROSS_MARK = STYLE_MAP.at(status::CROSS_MARK) | "❌"sv;
    } // namespace

    auto state() noexcept -> test_state& {
        static test_state instance;
        return instance;
    }

    auto print_summary(std::size_t passed_tests, std::size_t failed_tests) noexcept -> void {
        if (not state().plain) std::print("{}", CHECK_MARK);
        std::print("{} test PASSED", passed_tests);
        if (failed_tests > 0) {
            std::print(", ");
            if (not state().plain) std::print("{}", CROSS_MARK);
            std::print("{} test FAILED", failed_tests);
        }
        std::println("");
        std::cout.flush();
    }

    auto report_crash() noexcept -> void {
        std::cout.flush();

        std::println("");
        std::println("{}", STYLE_MAP.at(status::CROSS_MARK) | "Crashed"sv);

        if (not state().current_test.empty()) {
            std::println("     while running test {}", state().current_test);
            std::println("     resume the run with --resume-after={}", state().current_test);
        }

        const auto executed = state().passed_tests + state().failed_tests;
        if (state().total_tests > executed) { std::println("     {} test did not run", state().total_tests - executed); }

        std::cout.flush();

        print_stacktrace(3);
    }

    auto install_crash_handler() noexcept -> void {
        std::set_terminate([]() noexcept {
            report_crash();
            std::abort();
        });

        std::signal(SIGSEGV, [](i32 signum) noexcept {
            std::signal(signum, SIG_DFL);
            report_crash();
            std::raise(signum);
        });
    }

    auto run_current_test(const test_func& test) noexcept -> bool {
        state().current_test = test.name;
        state().test_failed  = false;

        try {
            test.func();
        } catch (const std::exception& exc) {
            state().test_failed = true;
            std::println("     {} on uncaught exception \"{}\"", STYLE_MAP.at(status::NOT_PASSED) | "FAILURE"sv, exc.what());
        } catch (...) {
            state().test_failed = true;
            std::println("     {} on uncaught exception of unknown type", STYLE_MAP.at(status::NOT_PASSED) | "FAILURE"sv);
        }

        return not state().test_failed;
    }

    // --suite may be repeated: a library target selects every suite of its test directory.
    auto suite_selected(string_view name) noexcept -> bool {
        if (state().requested_suites.empty()) return true;

        for (const auto& suite : state().requested_suites) {
            if (suite == name) return true;
        }

        return false;
    }

    auto test_suite_holder::has_test(string_view _name) noexcept {
        for (const auto& test : tests) {
            if (test.name == _name) return true;
        }

        return false;
    }

    auto test_suite_holder::run_test(string_view _name) noexcept {
        for (const auto& test : tests) {
            if (test.name == _name) {
                if (state().verbose) std::println("     running test {}", test.name);

                const auto passed = run_current_test(test);

                std::println("     {}", (state().test_failed) ? NOT_PASSED : PASSED);
                std::cout.flush();
                if (not state().test_failed) ++state().passed_tests;
                else
                    ++state().failed_tests;

                return passed;
            }
        }
        return true;
    }

    auto test_suite_holder::run_tests() noexcept {
        if (state().verbose) { std::println("   > file: {}", location.file_name()); }

        auto passed_tests = std::size_t { 0u };
        auto failed_tests = std::size_t { 0u };

        for (const auto& test : tests) {
            if (state().skipping) {
                if (test.name == *state().resume_after) { state().skipping = false; }
                continue;
            }

            if (state().verbose) std::println("     running test {}", test.name);

            if (run_current_test(test)) {
                ++passed_tests;
                ++state().passed_tests;
            } else {
                ++failed_tests;
                ++state().failed_tests;
            }

            if (state().verbose) std::println("     {}", (state().test_failed) ? NOT_PASSED : PASSED);

            std::cout.flush();
        }

        print_summary(passed_tests, failed_tests);

        return failed_tests == 0;
    }

    test_suite::test_suite(string&& _name, dynarray<test_func>&& tests, source_location_arg location) noexcept {
        for (auto& holder : state().test_suites) {
            if (holder->name == _name) {
                for (auto& test : tests) { holder->tests.emplace_back(std::move(test)); }
                return;
            }
        }

        auto position = state().test_suites.begin();
        while (position != state().test_suites.end() and (*position)->name < _name) { ++position; }

        state().test_suites.insert(position, std::make_unique<test_suite_holder>(std::move(_name), std::move(tests), location));
    }

    auto expects(bool cond, string_view message, source_location_arg location) noexcept {
        if (not cond) [[unlikely]] {
            state().test_failed = true;
            stormkit::expects(cond, message, location);
            // std::println("{} on expression \"{}\" \n"
            //              "          > line: {}",
            //              STYLE_MAP.at(status::NOT_PASSED) | "FAILURE",
            //              message,
            //              location.line());
        }
    }

    auto split(string_view str, char delim) noexcept -> dynarray<string> {
        auto output = dynarray<string> {};
        auto first  = std::size_t { 0u };

        while (first < str.size()) {
            const auto second = str.find_first_of(delim, first);

            if (first != second) output.emplace_back(str.substr(first, second - first));

            if (second == string_view::npos) break;

            first = second + 1;
        }

        return output;
    }

    auto parse_args(array_view<const string_view> args) noexcept -> void {
        for (const auto& arg : args) {
            if (arg == "--verbose" or arg == "-v") state().verbose = true;
            else if (arg == "--plain" or arg == "-p")
                state().plain = true;
            else if (arg.starts_with("--test_name=")) {
                state().requested_test = split(arg, '=')[1];
            } else if (arg.starts_with("--suite=")) {
                state().requested_suites.emplace_back(split(arg, '=')[1]);
            } else if (arg.starts_with("--resume-after=")) {
                state().resume_after = split(arg, '=')[1];
                state().skipping     = true;
            }
        }
    }

    auto run_tests() noexcept -> int {
        if (state().test_suites.empty()) {
            std::println("{}", NOT_PASSED);
            std::println("no test suite was registered");
            return -1;
        }

        install_crash_handler();

        if (state().requested_test) {
            state().total_tests = 1;
        } else {
            for (const auto& suite : state().test_suites) {
                if (not suite_selected(suite->name)) continue;
                state().total_tests += std::size(suite->tests);
            }
        }

        auto return_code = 0;

        if (state().requested_test) {
            auto found = false;
            for (const auto& suite : state().test_suites) {
                if (suite->has_test(*state().requested_test)) {
                    found = true;
                    if (not suite->run_test(*state().requested_test)) return_code = -1;
                    break;
                }
            }

            if (not found) {
                std::println("{}", NOT_PASSED);
                std::println("no test named '{}' was registered", *state().requested_test);
                return_code = -1;
            }
        } else {
            auto found = false;
            for (const auto& suite : state().test_suites) {
                if (not suite_selected(suite->name)) continue;

                found = true;
                std::println("Running test suite {} ({} tests)", suite->name, std::size(suite->tests));
                if (not suite->run_tests()) return_code = -1;
            }

            if (not found) {
                std::println("{}", NOT_PASSED);
                if (state().requested_suites.size() == 1) {
                    std::println("no test suite named '{}' was registered", state().requested_suites[0]);
                } else {
                    std::println("none of the {} requested test suites was registered", state().requested_suites.size());
                }
                return_code = -1;
            }

            if (state().resume_after and state().skipping) {
                std::println("{}", NOT_PASSED);
                std::println("no test named '{}' was registered", *state().resume_after);
                return_code = -1;
            }
        }

        print_summary(state().passed_tests, state().failed_tests);

        if (state().failed_tests > 0) return_code = -1;

        return return_code;
    }
} // namespace test
