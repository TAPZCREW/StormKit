// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.gpu;
import stormkit.math;
import stormkit.test;

#include <stormkit/gpu/vulkan.hpp>
#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace {
    auto _ = test::test_suite {
        "gpu.gpu",
        {
          { "gpu.enums.to_string.access_flag",
            [] static noexcept {
                EXPECTS(as<string_view>(gpu::access_flag::host_read) == "access_flag::host_read");
                EXPECTS(as<string_view>(gpu::access_flag::host_write) == "access_flag::host_write");
                EXPECTS(as<string_view>(gpu::access_flag::none) == "access_flag::none");
                EXPECTS(as<string_view>(gpu::access_flag::transfer_read) == "access_flag::transfer_read");
            } },

          { "gpu.enums.to_string.physical_device_type",
            [] static noexcept {
                EXPECTS(as<string_view>(gpu::physical_device_type::cpu) == "physical_device_type::cpu");
                EXPECTS(as<string_view>(gpu::physical_device_type::discrete_gpu) == "physical_device_type::discrete_gpu");
                EXPECTS(as<string_view>(gpu::physical_device_type::integrated_gpu) == "physical_device_type::integrated_gpu");
                EXPECTS(as<string_view>(gpu::physical_device_type::virtual_gpu) == "physical_device_type::virtual_gpu");
            } },

          { "gpu.enums.to_string.result",
            [] static noexcept {
                EXPECTS(as<string_view>(gpu::result::success) == "result::success");
                EXPECTS(as<string_view>(gpu::result::error_device_lost) == "result::error_device_lost");
                EXPECTS(as<string_view>(gpu::result::error_extension_not_present) == "result::error_extension_not_present");
                EXPECTS(as<string_view>(gpu::result::error_out_of_date) == "result::error_out_of_date");
            } },

          { "gpu.enums.to_string.image_layout",
            [] static noexcept {
                EXPECTS(as<string_view>(gpu::image_layout::general) == "image_layout::general");
                EXPECTS(as<string_view>(gpu::image_layout::undefined) == "image_layout::undefined");
                EXPECTS(as<string_view>(gpu::image_layout::attachment_optimal) == "image_layout::attachment_optimal");
            } },

          { "gpu.enums.to_string.pixel_format",
            [] static noexcept {
                EXPECTS(as<string_view>(gpu::pixel_format::rgba8_unorm) == "pixel_format::rgba8_unorm");
                EXPECTS(as<string_view>(gpu::pixel_format::rgb8_unorm) == "pixel_format::rgb8_unorm");
                EXPECTS(as<string_view>(gpu::pixel_format::undefined) == "pixel_format::undefined");
            } },

          { "gpu.enums.queue_family_ignored",
            [] static noexcept { EXPECTS(gpu::queue_family_ignored == std::numeric_limits<u32>::max()); } },

          { "gpu.enums.to_vk",
            [] static noexcept {
                EXPECTS(gpu::vk::to_vk<VkFlags>(gpu::access_flag::host_read) == VK_ACCESS_HOST_READ_BIT);
                EXPECTS(gpu::vk::to_vk<VkFlags>(gpu::access_flag::none) == 0u);
                EXPECTS(gpu::vk::to_vk<VkFormatFeatureFlagBits>(gpu::format_feature_flag::blit_dst)
                        == VK_FORMAT_FEATURE_BLIT_DST_BIT);
                EXPECTS(gpu::vk::to_vk<VkImageLayout>(gpu::image_layout::general) == VK_IMAGE_LAYOUT_GENERAL);
                EXPECTS(gpu::vk::to_vk<VkFormat>(gpu::pixel_format::rgba8_unorm) == VK_FORMAT_R8G8B8A8_UNORM);
            } },

          { "gpu.version.make_and_extract",
            [] static noexcept {
                constexpr auto version = gpu::vk::make_version(1u, 2u, 3u);
                EXPECTS(version == ((1u << 22u) | (2u << 12u) | 3u));
                EXPECTS(gpu::vk::version_major(version) == 1u);
                EXPECTS(gpu::vk::version_minor(version) == 2u);
                EXPECTS(gpu::vk::version_patch(version) == 3u);

                EXPECTS(gpu::vk::make_version(1u, 2u, 0u) == VK_API_VERSION_1_2);
                EXPECTS(gpu::vk::version_major(VK_API_VERSION_1_2) == 1u);
                EXPECTS(gpu::vk::version_minor(VK_API_VERSION_1_2) == 2u);
                EXPECTS(gpu::vk::version_patch(VK_API_VERSION_1_2) == 0u);

                constexpr auto large = gpu::vk::make_version(30u, 400u, 1000u);
                EXPECTS(gpu::vk::version_major(large) == 30u);
                EXPECTS(gpu::vk::version_minor(large) == 400u);
                EXPECTS(gpu::vk::version_patch(large) == 1000u);
            } },

          { "gpu.to_vk.rect",
            [] static noexcept {
                const auto rect = gpu::vk::to_vk(math::irect { 1, 2, 3, 4 });
                EXPECTS(rect.offset.x == 1);
                EXPECTS(rect.offset.y == 2);
                EXPECTS(rect.extent.width == 3u);
                EXPECTS(rect.extent.height == 4u);
            } },

          { "gpu.to_vk.offset",
            [] static noexcept {
                const auto offset = gpu::vk::to_vk(math::ivec3 { -1, 2, -3 });
                EXPECTS(offset.x == -1);
                EXPECTS(offset.y == 2);
                EXPECTS(offset.z == -3);
            } },

          { "gpu.to_vk.extent",
            [] static noexcept {
                const auto extent_3d = gpu::vk::to_vk(math::uextent3 { 2u, 3u, 4u });
                EXPECTS(extent_3d.width == 2u);
                EXPECTS(extent_3d.height == 3u);
                EXPECTS(extent_3d.depth == 4u);

                const auto signed_extent_3d = gpu::vk::to_vk(math::iextent3 { 5, 6, 7 });
                EXPECTS(signed_extent_3d.width == 5u);
                EXPECTS(signed_extent_3d.height == 6u);
                EXPECTS(signed_extent_3d.depth == 7u);

                const auto extent_2d = gpu::vk::to_vk(math::uextent2 { 1920u, 1080u });
                EXPECTS(extent_2d.width == 1920u);
                EXPECTS(extent_2d.height == 1080u);
            } },

          { "gpu.handles.instance",
            [] static noexcept {
                const gpu::instance_handle<VkInstance> null_handle {};
                EXPECTS(null_handle.instance == VK_NULL_HANDLE);
                EXPECTS(null_handle.handle == VK_NULL_HANDLE);
                EXPECTS(null_handle == gpu::instance_handle<VkInstance> {});
                EXPECTS(gpu::native_handle_of(null_handle) == VK_NULL_HANDLE);

                const auto first  = reinterpret_cast<VkInstance>(1);
                const auto second = reinterpret_cast<VkInstance>(2);

                const gpu::instance_handle<VkInstance> a { .instance = first, .handle = second };
                const gpu::instance_handle<VkInstance> b { .instance = first, .handle = first };

                EXPECTS(a != b);
                EXPECTS(b < a);
                EXPECTS(gpu::native_handle_of(a) == second);
                EXPECTS(static_cast<VkInstance>(a) == second);
            } },

          { "gpu.handles.device",
            [] static noexcept {
                const gpu::device_handle<VkQueue> null_handle {};
                EXPECTS(null_handle.device == VK_NULL_HANDLE);
                EXPECTS(null_handle.table == nullptr);
                EXPECTS(null_handle.handle == VK_NULL_HANDLE);
                EXPECTS(null_handle == gpu::device_handle<VkQueue> {});
                EXPECTS(gpu::native_handle_of(null_handle) == VK_NULL_HANDLE);

                const auto                        queue = reinterpret_cast<VkQueue>(42);
                const gpu::device_handle<VkQueue> handle { .handle = queue };
                EXPECTS(gpu::native_handle_of(handle) == queue);
                EXPECTS(static_cast<VkQueue>(handle) == queue);

                EXPECTS(gpu::native_handle_of(42u) == 42u);
            } },

          { "gpu.handles.payload",
            [] static noexcept {
                const gpu::payload_device_handle<VkQueue, u32> a {};
                const gpu::payload_device_handle<VkQueue, u32> b { .payload = 42u };
                EXPECTS(a == b); // Equality comparison ignores the payload

                const auto                                     queue = reinterpret_cast<VkQueue>(42);
                const gpu::payload_device_handle<VkQueue, u32> c { .handle = queue, .payload = 7u };
                const gpu::payload_device_handle<VkQueue, u32> d { .handle = queue, .payload = 8u };
                EXPECTS(c == d);
                EXPECTS(gpu::native_handle_of(c) == queue);
            } },

          { "gpu.structs.clear_color",
            [] static noexcept {
                const gpu::clear_color a {
                    .color = { .r = 1.f, .g = 0.5f, .b = 0.f, .a = 1.f }
                };
                const gpu::clear_color b {
                    .color = { .r = 1.f, .g = 0.5f, .b = 0.f, .a = 1.f }
                };
                const gpu::clear_color c {
                    .color = { .r = 0.f, .g = 0.5f, .b = 0.f, .a = 1.f }
                };

                EXPECTS(a == b);
                EXPECTS(!(a == c));

                const gpu::clear_color default_color {};
                EXPECTS(default_color == gpu::clear_color {});
                EXPECTS(default_color.color.r == 0.75f);
                EXPECTS(default_color.color.a == 1.f);
            } },

          { "gpu.structs.clear_depth_stencil",
            [] static noexcept {
                gpu::clear_depth_stencil       a {};
                const gpu::clear_depth_stencil default_a {};
                EXPECTS(a == default_a);

                a.stencil = 3u;
                EXPECTS(!(a == default_a));

                a.depth = 0.5f;
                EXPECTS(!(a == default_a));

                a.stencil = 0u;
                a.depth   = 1.f;
                EXPECTS(a == default_a);
            } },

          { "gpu.structs.compute_mip_level",
            [] static noexcept {
                EXPECTS(gpu::compute_mip_level(math::uextent2 { 1u, 1u }) == 1u);
                EXPECTS(gpu::compute_mip_level(math::uextent2 { 256u, 256u }) == 9u);
                EXPECTS(gpu::compute_mip_level(math::uextent2 { 1024u, 512u }) == 11u);
            } },

          { "gpu.structs.compute_uniform_buffer_offset_align",
            [] static noexcept {
                gpu::render_capabilities caps {};
                caps.limits.min_uniform_buffer_offset_alignment = 64u;
                EXPECTS(gpu::compute_uniform_buffer_offset_align(0u, caps) == 0u);
                EXPECTS(gpu::compute_uniform_buffer_offset_align(1u, caps) == 64u);
                EXPECTS(gpu::compute_uniform_buffer_offset_align(64u, caps) == 64u);
                EXPECTS(gpu::compute_uniform_buffer_offset_align(100u, caps) == 128u);

                gpu::render_capabilities unaligned_caps {};
                EXPECTS(gpu::compute_uniform_buffer_offset_align(100u, unaligned_caps) == 100u);
            } },
          }
    };
} // namespace