// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#define STORMKIT_DEFINE_VK_PLATFORM
#include <stormkit/gpu/vulkan.hpp>

module stormkit.gpu.execution;

import std;

import stormkit.core;

namespace stdr = std::ranges;

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    frame_buffer::frame_buffer(frame_buffer_handle handle) noexcept : owned<frame_buffer_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto frame_buffer::do_create(view::device                       device,
                                 view::render_pass                  render_pass,
                                 const math::uextent2&              extent,
                                 array_view<const view::image_view> attachments) noexcept -> expected<creation_result> {
        const auto element = device.handle();

        const auto vk_attachments = transform(attachments, [](const auto& attachment) noexcept {
            return attachment.native_handle();
        });

        const auto vk_create_info = VkFramebufferCreateInfo {
            .sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .pNext           = nullptr,
            .flags           = 0,
            .renderPass      = render_pass.native_handle(),
            .attachmentCount = as<u32>(vk_attachments.size()),
            .pAttachments    = stdr::data(vk_attachments),
            .width           = extent->width,
            .height          = extent->height,
            .layers          = 1u,
        };

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<VkFramebuffer>(element.table->vkCreateFramebuffer, element.device, &vk_create_info, nullptr));
        out.handle.handle = handle;

        out.handle.device         = element.device;
        out.handle.table          = element.table;
        out.handle.payload.extent = extent;

        out.attachments                     = allocate_unsafe<dynarray<view::image_view>>(std::from_range, attachments);
        out.handle.payload.attachments      = out.attachments.get();
        out.handle.payload.attachment_count = out.attachments->size();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto frame_buffer::create(view::device                       device,
                              view::render_pass                  render_pass,
                              const math::uextent2&              extent,
                              array_view<const view::image_view> attachments) noexcept -> expected<frame_buffer> {
        TryTo(result, do_create(device, render_pass, extent, attachments));

        auto out          = frame_buffer { std::move(result.handle) };
        out.m_attachments = std::move(result.attachments);

        return expected<frame_buffer> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto frame_buffer::allocate(view::device                       device,
                                view::render_pass                  render_pass,
                                const math::uextent2&              extent,
                                array_view<const view::image_view> attachments) noexcept -> expected<heap_ptr<frame_buffer>> {
        TryTo(result, do_create(device, render_pass, extent, attachments));

        auto out           = allocate_unsafe<frame_buffer>(std::move(result.handle));
        out->m_attachments = std::move(result.attachments);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
