// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/vulkan.hpp>

export module gpu_app;

import std;
import stormkit;

export import :logger;

using namespace stormkit;
using namespace stormkit::literals;

constexpr auto vulkan_logger = log::module { "vulkan" };

extern "C" auto debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                               VkDebugUtilsMessageTypeFlagsEXT,
                               const VkDebugUtilsMessengerCallbackDataEXT* callback_data,
                               void*) noexcept -> u32 {
    EXPECTS(callback_data);
    auto message = std::format("{}", callback_data->pMessage);

    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) vulkan_logger.ilog("{}", message);
    else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT)
        vulkan_logger.dlog("{}", message);
    else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        vulkan_logger.elog("{}", message);
    else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        vulkan_logger.wlog("{}", message);

    return 0;
}

export namespace base {
    class Application {
      public:
        auto run(this auto& self, array_view<const string_view> args) {
            wsi::parse_args(args);
            log::parse_args(args);

            const auto example_name = self.example_name();

            auto logger_singleton = log::logger::create_logger_instance<log::console_logger>();

            if (auto result = self.init_window(example_name); not result) {
                log::logger::elog("Failed to open window: {}", result.error());
                return 1;
            }
            self.init_gpu(example_name);

            self.init_example();

            self.m_title_timer = std::chrono::steady_clock::now();

            const auto result = self.m_window->event_loop([&self] noexcept {
                self.run_example();
                self.update_title();
            });
            if (not result) log::logger::elog("Window event loop failed: {}", result.error());

            TryAssert(self.m_raster_queue->wait_idle(), "Failed to wait for raster queue");
            TryAssert(self.m_device->wait_idle(), "Failed to wait for device");

            if constexpr (requires { self.deinit(); }) self.deinit();
            return result ? 0 : 1;
        }

      protected:
        defer_init<wsi::window>                m_window;
        defer_init<gpu::instance>              m_instance;
        defer_init<gpu::debug_callback>        m_debug_callback;
        defer_init<gpu::surface>               m_surface;
        defer_init<gpu::view::physical_device> m_physical_device;
        defer_init<gpu::device>                m_device;
        defer_init<gpu::swapchain>             m_swapchain;
        defer_init<gpu::queue>                 m_raster_queue;
        defer_init<gpu::command_pool>          m_command_pool;

      private:
        auto init_window(string_view example_name) noexcept -> core::system_result<void>;

        auto init_gpu(string_view example_name) noexcept -> void;

        auto update_title() noexcept -> void;

        string                                m_title;
        u32                                   m_frame_count = 0_u32;
        std::chrono::steady_clock::time_point m_title_timer {};
    };
} // namespace base
