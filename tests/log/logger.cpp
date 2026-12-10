// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.log;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace {
    auto temp_log_dir(string_view test_name) noexcept -> std::filesystem::path {
        const auto stamp
          = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        return std::filesystem::temp_directory_path() / std::format("{}_{}", test_name, stamp);
    }

    auto clean_log_dir(const std::filesystem::path& dir) noexcept -> void {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }

    auto read_log_file(const std::filesystem::path& path) noexcept -> string {
        std::ifstream file { path };
        return { std::istreambuf_iterator<char> { file }, std::istreambuf_iterator<char> {} };
    }

    auto _ = test::test_suite {
        "log.logger",
        {
          { "log.severity.to_string",
            [] static noexcept {
                EXPECTS(as<string_view>(log::severity::info) == "INFO");
                EXPECTS(as<string_view>(log::severity::warning) == "WARNING");
                EXPECTS(as<string_view>(log::severity::error) == "ERROR");
                EXPECTS(as<string_view>(log::severity::fatal) == "FATAL");
                EXPECTS(as<string_view>(log::severity::debug) == "DEBUG");
            } },
          { "log.severity.flags",
            [] static noexcept {
                constexpr auto mask = log::severity::info | log::severity::warning;
                EXPECTS(has_flag_bit(mask, log::severity::info));
                EXPECTS(has_flag_bit(mask, log::severity::warning));
                EXPECTS(not has_flag_bit(mask, log::severity::error));
                EXPECTS(not has_flag_bit(mask, log::severity::debug));
                EXPECTS(has_flag_bit(log::severity::info | log::severity::error | log::severity::fatal, log::severity::fatal));
            } },
          { "log.module.literal",
            [] static noexcept {
                using log::operator""_module;
                constexpr auto m = "test_module"_module;
                EXPECTS(m.name == "test_module");
                EXPECTS(log::module {}.name == "");
            } },
          { "log.logger.no_instance", [] static noexcept { EXPECTS(not log::logger::has_logger()); } },
          { "log.logger.console",
            [] static noexcept {
                {
                    auto instance = log::logger::create_logger_instance(log::console_sink {});
                    EXPECTS(log::logger::has_logger());
                    EXPECTS(&log::logger::instance() == &instance);
                    EXPECTS(instance.severity_mask()
                            == (log::severity::info | log::severity::error | log::severity::fatal | log::severity::warning));
                    EXPECTS(instance.start_time() <= log::logger::clock_type::now());

                    log::logger::ilog("console info {}", 42);
                    log::logger::wlog("console warning");
                    log::logger::dlog("this debug message is masked out");

                    instance.set_severity_mask(log::severity::debug);
                    EXPECTS(instance.severity_mask() == log::severity::debug);
                    log::logger::dlog("debug is visible now");
                }
                EXPECTS(not log::logger::has_logger());
            } },
          { "log.logger.file",
            [] static noexcept {
                using log::operator""_module;
                const auto dir = temp_log_dir("stormkit_log_tests_file");
                {
                    auto instance = log::logger::create_logger_instance(log::file_sink { dir });
                    EXPECTS(log::logger::has_logger());
                    EXPECTS(std::filesystem::exists(dir));

                    log::logger::ilog("hello {}", 42);
                    "FileMod"_module.ilog("module message");
                    "FileMod"_module.flush();
                    instance.flush();
                }

                const auto base        = read_log_file(dir / "log.txt");
                const auto with_module = read_log_file(dir / "FileMod-log.txt");
                EXPECTS(base.find("INFO") != string::npos);
                EXPECTS(base.find("hello 42") != string::npos);
                EXPECTS(with_module.find("INFO") != string::npos);
                EXPECTS(with_module.find("FileMod") != string::npos);
                EXPECTS(with_module.find("module message") != string::npos);
                clean_log_dir(dir);
            } },
          { "log.logger.mask",
            [] static noexcept {
                const auto dir = temp_log_dir("stormkit_log_tests_mask");
                {
                    auto instance = log::logger::create_logger_instance(log::file_sink { dir });
                    instance.set_severity_mask(log::severity::error);
                    EXPECTS(instance.severity_mask() == log::severity::error);

                    log::logger::ilog("this info message is masked out");
                    instance.flush();
                    EXPECTS(read_log_file(dir / "log.txt").empty());

                    instance.set_severity_mask(log::severity::info);
                    log::logger::ilog("this info message is visible");
                    instance.flush();
                    EXPECTS(read_log_file(dir / "log.txt").find("this info message is visible") != string::npos);
                }
                clean_log_dir(dir);
            } },
          { "log.logger.allocate",
            [] static noexcept {
                {
                    auto instance = log::logger::allocate_logger_instance(log::console_sink {});
                    EXPECTS(instance != nullptr);
                    EXPECTS(log::logger::has_logger());
                    EXPECTS(&log::logger::instance() == instance.get());
                    log::logger::elog("error message from an allocated logger");
                }
                EXPECTS(not log::logger::has_logger());
            } },
          { "log.parse_args",
            [] static noexcept {
                const std::array debug_args { string_view { "--debug" } };
                log::parse_args(debug_args);
                {
                    auto instance = log::logger::create_logger_instance(log::console_sink {});
                    EXPECTS(has_flag_bit(instance.severity_mask(), log::severity::debug));
                }

                const std::array short_debug_args { string_view { "-d" } };
                log::parse_args(short_debug_args);
                {
                    auto instance = log::logger::create_logger_instance(log::console_sink {});
                    EXPECTS(has_flag_bit(instance.severity_mask(), log::severity::debug));
                }

                log::parse_args(std::span<const string_view> {});
                {
                    auto instance = log::logger::create_logger_instance(log::console_sink {});
                    EXPECTS(not has_flag_bit(instance.severity_mask(), log::severity::debug));
                }
                log::parse_args(std::span<const string_view> {});
            } },
          }
    };
} // namespace
