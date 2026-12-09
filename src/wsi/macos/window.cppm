
// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <stormkit/core/contract_macro.hpp>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wnullability-extension"
#pragma clang diagnostic ignored "-Wc11-extensions"
#pragma clang diagnostic ignored "-Wsign-conversion"
#if __has_include(<wsi-Swift.h>)
    #include <wsi-Swift.h>
#endif
#pragma clang diagnostic pop

#include "swift/CppBridge.hpp"

export module stormkit.wsi:macos.window;

import std;

import stormkit.core;
import stormkit.wsi;

import :common.window_base;

namespace stdr  = std::ranges;
namespace stdv  = std::views;
namespace stdfs = std::filesystem;

export namespace stormkit::wsi::macos {
    class window: public ::stormkit::wsi::common::window_base {
      public:
        explicit window(window_manager) noexcept { macOS::initCocoaProcess(); };

        ~window() noexcept = default;

        window(const window&) noexcept                    = delete;
        auto operator=(const window&) noexcept -> window& = delete;

        window(window&& other) noexcept : window_ { std::move(other.window_) } {
            window_->updateID(std::bit_cast<u64>(std::bit_cast<uptr>(this)));
        }

        auto operator=(window&& other) noexcept -> window& {
            if (&other == this) [[unlikely]]
                return *this;

            window_ = std::move(other.window_);
            window_->updateID(std::bit_cast<u64>(std::bit_cast<uptr>(this)));

            return *this;
        }

        auto open(string&& title, const math::uextent2& size, window_flag flags) noexcept -> core::system_result<void> {
            const auto resizeable  = has_flag_bit(flags, window_flag::resizeable);
            const auto borderless  = has_flag_bit(flags, window_flag::borderless);
            const auto metal_layer = has_flag_bit(flags, window_flag::external_context);
            window_                = macOS::Window::init(swift::String { title },
                                                         as<f64>(size->width),
                                                         as<f64>(size->height),
                                                         resizeable,
                                                         borderless,
                                                         metal_layer,
                                                         std::bit_cast<u64>(std::bit_cast<uptr>(this)));

            if (not window_->isOpen()) {
                close();
                return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
            }
            window_base::set_title(std::move(title));
            state_.active = true;
            state_.open   = true;
            state_.extent = size;
            return {};
        }

        auto close() noexcept -> void {
            window_ = {};
            state_  = {};
        }

        auto handle_events() noexcept -> core::system_result<void> {
            macOS::processEvents();
            return {};
        }

        auto clear(const ucolor_rgb& color) noexcept -> core::system_result<void> {
            if (not state_.open) return std::unexpected { core::error_code::from_stderrc(std::errc::bad_file_descriptor) };
            const auto value = as<u32>(color.r) << 16 | as<u32>(color.g) << 8 | color.b;
            pixels_.resize(as<usize>(extent()->width) * extent()->height);
            stdr::fill(pixels_, value);
            return draw_bitmap();
        }

        auto fill_framebuffer(array_view<const ucolor_rgb> pixels) noexcept -> core::system_result<void> {
            if (not state_.open) return std::unexpected { core::error_code::from_stderrc(std::errc::bad_file_descriptor) };
            const auto& ext = extent();
            pixels_.resize(as<usize>(ext->width) * ext->height);
            const auto count = std::min(stdr::size(pixels), stdr::size(pixels_));
            stdr::copy(pixels | stdv::reverse | stdv::take(count) | stdv::transform([](const auto& col) static noexcept {
                           return as<u32>(col.r) << 16 | as<u32>(col.g) << 8 | col.b;
                       }),
                       stdr::begin(pixels_));
            return draw_bitmap();
        }

        auto set_title(string&& title) noexcept -> void {
            if (window_base::set_title(std::move(title))) { window_->setTitle(swift::String { state_.title }); }
        }

        auto set_icon([[maybe_unused]] const stdfs::path& path) noexcept -> core::system_result<void> { return {}; }

        auto set_icon([[maybe_unused]] u16 resource_id) noexcept -> core::system_result<void> { return {}; }

        auto set_extent([[maybe_unused]] const math::uextent2& extent) noexcept -> void {}

        auto set_fullscreen(bool) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        auto confine_mouse(bool, u8) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_mouse_confined(u8 mouse_id) const noexcept -> bool {
            expects(mouse_id == global_mouse_id, "StormKit WSI UIKit backend only support one mouse");
            auto& state = mouse_states_[mouse_id];
            return state.confined;
        }

        auto lock_mouse(bool, u8) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_mouse_locked(u8 mouse_id) const noexcept -> bool {
            expects(mouse_id == global_mouse_id, "StormKit WSI UIKit backend only support one mouse");
            auto& state = mouse_states_[mouse_id];
            return state.locked;
        }

        auto hide_mouse([[maybe_unused]] bool hidden, [[maybe_unused]] u8 mouse_id) noexcept -> void {}

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_mouse_hidden(u8 mouse_id) const noexcept -> bool {
            expects(mouse_id == global_mouse_id, "StormKit WSI UIKit backend only support one mouse");
            auto& state = mouse_states_[mouse_id];
            return state.hidden;
        }

        auto set_relative_mouse(bool, u8) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_mouse_relative(u8 mouse_id) const noexcept -> bool {
            expects(mouse_id == global_mouse_id, "StormKit WSI UIKit backend only support one mouse");
            auto& state = mouse_states_[mouse_id];
            return state.relative;
        }

        auto set_key_repeat([[maybe_unused]] bool enabled, [[maybe_unused]] u8 keyboard_id) noexcept -> void {}

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_key_repeat_enabled(u8 keyboard_id) const noexcept -> bool {
            expects(keyboard_id == global_keyboard_id, "StormKit WSI UIKit backend only support one keyboard");
            auto& state = keyboard_states_[keyboard_id];
            return state.key_repeat;
        }

        auto show_virtual_keyboard(bool) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        auto is_virtual_keyboard_visible() const noexcept -> core::system_result<bool> {
            return false;
        }

        auto set_mouse_position(const math::ivec2&, u8) noexcept -> core::system_result<void> {
            return std::unexpected { core::error_code::from_stderrc(std::errc::not_supported) };
        }

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        inline auto is_mouse_inside() const noexcept -> bool {
            return false;
        }

        STORMKIT_FORCE_INLINE
        inline auto set_mouse_inside([[maybe_unused]] bool inside) noexcept -> void {}

        [[nodiscard]]
        STORMKIT_FORCE_INLINE
        inline auto native_handle() const noexcept -> native_handle_type {
            auto f = const_cast<macOS::Window&>(window_.value()).getNativeHandle();

            return std::bit_cast<native_handle_type>(f);
        }

      private:
        auto                      draw_bitmap() noexcept -> core::system_result<void>;
        defer_init<macOS::Window> window_;

        dynarray<u32> pixels_;
    };
} // namespace stormkit::wsi::macos

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::wsi::macos {
    inline auto window::draw_bitmap() noexcept -> core::system_result<void> {
        if (pixels_.empty()) return {};
        if (not window_->drawBitmap(reinterpret_cast<uchar*>(pixels_.data()), extent()->width, extent()->height))
            return std::unexpected { core::error_code::from_stderrc(std::errc::io_error) };
        return {};
    }
} // namespace stormkit::wsi::macos
