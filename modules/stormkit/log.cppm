// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

#include <stormkit/log/api.hpp>

export module stormkit.log;

import std;

import stormkit.core;

namespace stdr = std::ranges;

export {
    namespace stormkit::log {
        struct module;
        enum class severity : u8 {
            info    = 1 << 0,
            warning = 1 << 1,
            error   = 1 << 2,
            fatal   = 1 << 3,
            debug   = 1 << 4,
        };

        [[nodiscard]]
        constexpr auto tag_invoke(as_fn<string_view>,
                                  severity value,
                                  source_location_arg = std::source_location::current()) noexcept -> string_view;
    } // namespace stormkit::log

    template<>
    inline constexpr auto stormkit::core::meta::flag_trait<stormkit::log::severity> = true;

    namespace stormkit::log {
        STORMKIT_LOG_API
        auto parse_args(array_view<const string_view> args) noexcept -> void;

        namespace meta {
            template<typename T>
            concept sinkable = requires(T& t, severity s, const module& m, string_view str) {
                { t.write(s, m, str) } noexcept -> std::same_as<void>;
                { t.flush() } noexcept -> std::same_as<void>;
            };
        } // namespace meta

        using sink_mask = u64;

        class STORMKIT_LOG_API sink {
          public:
            template<meta::sinkable T>
            explicit sink(T&& value) noexcept;

            sink(sink&&) noexcept                         = default;
            sink(const sink&) noexcept                    = delete;
            auto operator=(sink&&) noexcept -> sink&      = delete;
            auto operator=(const sink&) noexcept -> sink& = delete;

            auto write(severity severity, const module& module, string_view string) noexcept -> void;
            auto flush() noexcept -> void;

          private:
            template<typename T>
            explicit sink(heap_ptr<T> owned) noexcept;

            std23::move_only_function<void(severity, const module&, string_view)> write_;
            std23::move_only_function<void()>                                     flush_;
        };

        class STORMKIT_LOG_API logger {
          public:
            using clock_type = std::chrono::high_resolution_clock;

            class STORMKIT_LOG_API sink_selector {
              public:
                sink_selector(logger& owner, sink_mask mask) noexcept;
                ~sink_selector() noexcept;

                sink_selector(const sink_selector&) noexcept                    = delete;
                auto operator=(const sink_selector&) noexcept -> sink_selector& = delete;
                sink_selector(sink_selector&&) noexcept                         = delete;
                auto operator=(sink_selector&&) noexcept -> sink_selector&      = delete;

              private:
                logger&   owner_;
                sink_mask previous_;
            };

            explicit logger(clock_type::time_point start) noexcept;
            logger(clock_type::time_point start, severity mask) noexcept;
            logger(clock_type::time_point start, dynarray<sink>&& sinks) noexcept;
            logger(clock_type::time_point start, dynarray<sink>&& sinks, severity mask) noexcept;
            ~logger() noexcept;

            logger(const logger&) noexcept                    = delete;
            auto operator=(const logger&) noexcept -> logger& = delete;

            logger(logger&&) noexcept                    = delete;
            auto operator=(logger&&) noexcept -> logger& = delete;

            auto write(severity severity, const module& module, string_view string) noexcept -> void;
            auto flush() noexcept -> void;

            template<meta::sinkable T>
            auto add_sink(T&& value) noexcept -> void;

            auto set_severity_mask(severity mask) noexcept -> void;
            auto set_sink_mask(sink_mask mask) noexcept -> void;

            [[nodiscard]]
            auto start_time() const noexcept -> const clock_type::time_point&;
            [[nodiscard]]
            auto severity_mask() const noexcept -> severity;
            [[nodiscard]]
            auto selected_sinks() const noexcept -> sink_mask;

            [[nodiscard]]
            auto select_sinks(sink_mask mask) noexcept -> sink_selector;

            [[nodiscard]]
            auto mutex() noexcept -> std::mutex&;

            template<typename... Ts>
            [[nodiscard]]
            static auto create_logger_instance(Ts&&... param_args) noexcept -> logger;

            template<typename... Ts>
            [[nodiscard]]
            static auto allocate_logger_instance(Ts&&... param_args) noexcept -> heap_ptr<logger>;

            template<class... Ts>
            static auto log(severity                  severity,
                            const module&             module,
                            std::format_string<Ts...> format_string,
                            Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto log(severity severity, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto log_runtime(severity severity, const module& module, string_view format_string, Ts&&... args) noexcept
              -> void;

            template<class... Ts>
            static auto log_runtime(severity severity, string_view format_string, Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto dlog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto ilog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto wlog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto elog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto flog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto dlog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto ilog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto wlog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto elog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto flog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto dlog_runtime(string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto ilog_runtime(string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto wlog_runtime(string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto elog_runtime(string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto flog_runtime(string_view format_string, Ts&&... args) noexcept -> void;

            template<class... Ts>
            static auto dlog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto ilog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto wlog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto elog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void;
            template<class... Ts>
            static auto flog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void;

            [[nodiscard]]
            static auto has_logger() noexcept -> bool;
            [[nodiscard]]
            static auto instance() noexcept -> logger&;

          private:
            clock_type::time_point start_time_;
            severity               severity_mask_;
            sink_mask              sink_mask_;
            std::mutex             mutex_;
            dynarray<sink>         sinks_;
        };

        struct module {
            template<class... Ts>
            auto dlog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto ilog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto wlog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto elog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto flog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void;

            template<class... Ts>
            auto dlog_runtime(string_view format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto ilog_runtime(string_view format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto wlog_runtime(string_view format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto elog_runtime(string_view format_string, Ts&&... args) const noexcept -> void;
            template<class... Ts>
            auto flog_runtime(string_view format_string, Ts&&... args) const noexcept -> void;

            auto flush() const noexcept -> void;

            string_view name = "";
        };

        template<static_string str>
        [[nodiscard]]
        constexpr auto operator""_module() noexcept -> stormkit::log::module;
    } // namespace stormkit::log
}

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

using namespace std::literals;

namespace stormkit::log {
    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto tag_invoke(as_fn<string_view>, severity severity, source_location_arg) noexcept -> string_view {
        switch (severity) {
            case severity::info: return "INFO";
            case severity::warning: return "WARNING";
            case severity::error: return "ERROR";
            case severity::fatal: return "FATAL";
            case severity::debug: return "DEBUG";
            default: break;
        }

        std::unreachable();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename T>
    sink::sink(heap_ptr<T> owned) noexcept {
        EXPECTS(owned != nullptr);

        auto* raw = owned.get();

        write_ = std23::move_only_function<void(severity, const module&, string_view)> {
            [owned = std::move(owned)](severity s, const module& m, string_view str) noexcept { owned->write(s, m, str); }
        };

        flush_ = std23::move_only_function<void()> { [raw]() noexcept { raw->flush(); } };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<meta::sinkable T>
    sink::sink(T&& value) noexcept : sink { allocate_unsafe<std::remove_cvref_t<T>>(std::forward<T>(value)) } {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto sink::write(severity severity, const module& module, string_view string) noexcept -> void {
        write_(severity, module, string);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto sink::flush() noexcept -> void {
        flush_();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::set_severity_mask(severity mask) noexcept -> void {
        severity_mask_ = mask;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::set_sink_mask(sink_mask mask) noexcept -> void {
        sink_mask_ = mask;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::selected_sinks() const noexcept -> sink_mask {
        return sink_mask_;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::select_sinks(sink_mask mask) noexcept -> sink_selector {
        return sink_selector { *this, mask };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline logger::sink_selector::sink_selector(logger& owner, sink_mask mask) noexcept
        : owner_ { owner }, previous_ { owner.sink_mask_ } {
        owner.sink_mask_ = mask;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline logger::sink_selector::~sink_selector() noexcept {
        owner_.sink_mask_ = previous_;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::start_time() const noexcept -> const clock_type::time_point& {
        return start_time_;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::severity_mask() const noexcept -> severity {
        return severity_mask_;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto logger::mutex() noexcept -> std::mutex& {
        return mutex_;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<meta::sinkable T>
    inline auto logger::add_sink(T&& value) noexcept -> void {
        sinks_.emplace_back(std::forward<T>(value));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename... Ts>
    inline auto logger::create_logger_instance(Ts&&... param_args) noexcept -> logger {
        static_assert((meta::sinkable<std::remove_cvref_t<Ts>> and ...), "All arguments must be sinks");

        auto time_point = clock_type::now();

        auto sinks = dynarray<sink> {};
        sinks.reserve(sizeof...(Ts));
        (sinks.emplace_back(sink { std::forward<Ts>(param_args) }), ...);

        return logger { std::move(time_point), std::move(sinks) };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename... Ts>
    inline auto logger::allocate_logger_instance(Ts&&... param_args) noexcept -> heap_ptr<logger> {
        static_assert((meta::sinkable<std::remove_cvref_t<Ts>> and ...), "All arguments must be sinks");

        auto time_point = clock_type::now();

        auto sinks = dynarray<sink> {};
        sinks.reserve(sizeof...(Ts));
        (sinks.emplace_back(sink { std::forward<Ts>(param_args) }), ...);

        return std::move(*allocate<logger>(std::move(time_point), std::move(sinks))
                            .transform_error(core::monadic::assert("Failed to allocate logger instance")));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    inline auto logger::log(severity                  severity,
                            const module&             m,
                            std::format_string<Ts...> format_string,
                            Ts&&... param_args) noexcept -> void {
        EXPECTS(has_logger());

        const auto mask = instance().severity_mask();
        if (not has_flag_bit(mask, severity)) return;

        auto size = std::formatted_size(format_string, std::forward<Ts>(param_args)...);

        if (size <= 64) {
            thread_local auto memory_buffer = array<char, 64> {};
            const auto        end_it        = std::format_to(stdr::begin(memory_buffer),
                                                             std::move(format_string),
                                                             std::forward<Ts>(param_args)...);

            instance().write(severity, m, string_view { stdr::begin(memory_buffer), end_it });
        } else {
            thread_local auto memory_buffer = dynarray<char> {};
            memory_buffer.resize(size);
            const auto end_it = std::format_to(stdr::begin(memory_buffer),
                                               std::move(format_string),
                                               std::forward<Ts>(param_args)...);

            instance().write(severity, m, string_view { stdr::begin(memory_buffer), end_it });
        }
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::log(severity severity, std::format_string<Ts...> format_string, Ts&&... param_args) noexcept -> void {
        log(severity, module {}, std::move(format_string), std::forward<Ts>(param_args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    inline auto logger::log_runtime(severity severity, const module& m, string_view format_string, Ts&&... param_args) noexcept
      -> void {
        EXPECTS(has_logger());

        struct counter {
            usize n { 0 };
            using difference_type = long;

            auto operator*() const noexcept { return std::ignore; }

            auto operator++() noexcept -> counter& {
                ++n;
                return *this;
            }

            auto operator++(int) noexcept -> counter { return counter { n++ }; }
        };

        const auto mask = instance().severity_mask();
        if (not has_flag_bit(mask, severity)) return;

        auto args = std::format_args { std::forward<Ts>(param_args)... };

        auto c = counter {};
        c      = std::vformat_to(c, format_string, args);

        if (c.n <= 64) {
            thread_local auto memory_buffer = array<char, 64> {};
            const auto        end_it        = std::format_to(stdr::begin(memory_buffer),
                                                             std::move(format_string),
                                                             std::forward<Ts>(param_args)...);

            instance().write(severity, m, string_view { stdr::begin(memory_buffer), end_it });
        } else {
            thread_local auto memory_buffer = dynarray<char> {};
            memory_buffer.resize(c.n);
            const auto end_it = std::vformat_to(stdr::begin(memory_buffer), std::move(format_string), args);

            instance().write(severity, m, string_view { stdr::begin(memory_buffer), end_it });
        }
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::log_runtime(severity severity, string_view format_string, Ts&&... param_args) noexcept -> void {
        log(severity, module {}, std::move(format_string), std::forward<Ts>(param_args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::dlog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::debug, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::ilog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::info, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::wlog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::warning, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::elog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::error, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::flog(std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::fatal, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::dlog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::debug, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::ilog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::info, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::wlog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::warning, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::elog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::error, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::flog(const module& module, std::format_string<Ts...> format_string, Ts&&... args) noexcept -> void {
        log(severity::fatal, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::dlog_runtime(string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::debug, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::ilog_runtime(string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::info, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::wlog_runtime(string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::warning, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::elog_runtime(string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::error, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::flog_runtime(string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::fatal, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::dlog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::debug, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::ilog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::info, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::wlog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::warning, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::elog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::error, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto logger::flog_runtime(const module& module, string_view format_string, Ts&&... args) noexcept -> void {
        log_runtime(severity::fatal, module, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::dlog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void {
        logger::dlog(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::ilog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void {
        logger::ilog(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::wlog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void {
        logger::wlog(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::elog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void {
        logger::elog(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::flog(std::format_string<Ts...> format_string, Ts&&... args) const noexcept -> void {
        logger::flog(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::dlog_runtime(string_view format_string, Ts&&... args) const noexcept -> void {
        logger::dlog_runtime(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::ilog_runtime(string_view format_string, Ts&&... args) const noexcept -> void {
        logger::ilog_runtime(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::wlog_runtime(string_view format_string, Ts&&... args) const noexcept -> void {
        logger::wlog_runtime(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::elog_runtime(string_view format_string, Ts&&... args) const noexcept -> void {
        logger::elog_runtime(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<class... Ts>
    STORMKIT_FORCE_INLINE
    inline auto module::flog_runtime(string_view format_string, Ts&&... args) const noexcept -> void {
        logger::flog_runtime(*this, std::move(format_string), std::forward<Ts>(args)...);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto module::flush() const noexcept -> void {
        logger::instance().flush();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<static_string str>
    STORMKIT_FORCE_INLINE
    constexpr auto operator""_module() noexcept -> stormkit::log::module {
        return module { str };
    }
} // namespace stormkit::log
