// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/vulkan.hpp>

#include "icon_id.hpp"

module gpu_app;

import std;
import stormkit;

using namespace stormkit;
using namespace stormkit::literals;

namespace stdr = std::ranges;

static constexpr auto enable_validation_layers = false;

namespace base {
    ////////////////////////////////////////
    ////////////////////////////////////////
    auto Application::init_window(string_view example_name) noexcept -> void {
        m_title = std::format("Stormkit GPU {} example", example_name);

        m_window = wsi::window::open(m_title,
                                     { 800_u32, 600_u32 },
                                     wsi::window_flag::standard | wsi::window_flag::external_context);
        m_window->on(wsi::key_down_event_cb_type { [this](u8 /*id*/, wsi::key key, char /*c*/) noexcept {
            if (key == wsi::key::escape) m_window->close();
        } });
        if (auto res = m_window->set_icon(STORMKIT_EXAMPLE_WINDOW_ICON_ID); not res)
            log::logger::elog("Failed to set window icon: {}", res.error());
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto Application::init_gpu(string_view example_name) noexcept -> void {
        // initialize gpu backend (vulkan or webgpu depending the platform)
        TryAssert(gpu::initialize_backend(), "Failed to initialize gpu backend");
        volkInitialize();

        // create gpu instance and attach surface to window
        TryInAssert(m_instance,
                    gpu::instance::create({ .application_name         = example_name,
                                            .enable_validation_layers = enable_validation_layers }),
                    "Failed to initialize gpu instance");

        volkLoadInstanceOnly(gpu::native_handle_of(m_instance->handle()));

        if (enable_validation_layers) {
            TryInAssert(m_debug_callback,
                        gpu::debug_callback::create_from_instance(*m_instance, { .messenger_closure = debug_callback }),
                        "Failed to initialize gpu debug callback");
        }

        TryInAssert(m_surface,
                    gpu::surface::create_from_window(*m_instance, *m_window),
                    "Failed to initialize window gpu surface");

        // pick the best physical device
        TryToAssert(physical_devices, m_instance->physical_devices(), "Failed to enumerate the physical devices");
        if (stdr::empty(physical_devices)) {
            log::logger::elog("No render physical device found!");
            return;
        }

        for (const auto& device : physical_devices) log::logger::ilog("Physical device: {}", device);

        auto best  = physical_devices.front();
        auto score = best.score();

        for (auto it = std::next(physical_devices.begin()); it != physical_devices.end(); ++it) {
            const auto current_score = it->score();
            if (current_score > score) {
                best  = *it;
                score = current_score;
            }
        }

        m_physical_device = std::move(best);

        log::logger::ilog("Picked gpu: {}", *m_physical_device);

        // create gpu device
        TryInAssert(m_device, gpu::device::create(*m_physical_device), "Failed to initialize gpu device");

        volkLoadDevice(gpu::native_handle_of(m_device->handle()));

        // create swapchain
        TryInAssert(m_swapchain,
                    gpu::swapchain::create(*m_device,
                                           { .physical_device = *m_physical_device,
                                             .surface         = *m_surface,
                                             .extent          = m_window->extent() }),
                    "Failed to create swapchain");

        const auto queue_entries = m_device->queue_entries();
        const auto it            = stdr::find_if(queue_entries, [](const gpu::queue_entry& entry) noexcept {
            return has_flag_bit(entry.flags, gpu::queue_flag::graphics);
        });
        ensures(it != stdr::cend(queue_entries), "No raster queue found!");

        TryInAssert(m_raster_queue, gpu::queue::create(*m_device, *it), "Failed to create raster queue");

        TryInAssert(m_command_pool,
                    gpu::command_pool::create(*m_device, { .queue = *m_raster_queue }),
                    "Failed to create command pool");
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    auto Application::update_title() noexcept -> void {
        ++m_frame_count;

        const auto now = std::chrono::steady_clock::now();
        if (now - m_title_timer < std::chrono::seconds { 1 }) return;

        const auto seconds = std::chrono::duration<f64> { now - m_title_timer }.count();
        const auto fps     = m_frame_count / seconds;

        m_frame_count = 0_u32;
        m_title_timer = now;

        m_window->set_title(std::format("{} ({:.0f} fps)", m_title, fps));
    }
} // namespace base
