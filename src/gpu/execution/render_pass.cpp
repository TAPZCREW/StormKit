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
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto to_vk_attachment_ref(const subpass::ref& attachment_ref) noexcept -> VkAttachmentReference {
            return VkAttachmentReference {
                .attachment = attachment_ref.attachment_id,
                .layout     = vk::to_vk<VkImageLayout>(attachment_ref.layout),
            };
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    render_pass::render_pass(render_pass_handle handle) noexcept : owned<render_pass_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto render_pass::do_create(view::device device, const render_pass_description& description) noexcept
      -> expected<creation_result> {
        const auto element = device.handle();

        const auto attachments = transform(description.attachments, [](const attachment_description& attachment) noexcept {
            return VkAttachmentDescription {
                .flags          = 0,
                .format         = vk::to_vk<VkFormat>(attachment.format),
                .samples        = vk::to_vk<VkSampleCountFlagBits>(attachment.samples),
                .loadOp         = vk::to_vk<VkAttachmentLoadOp>(attachment.load_op),
                .storeOp        = vk::to_vk<VkAttachmentStoreOp>(attachment.store_op),
                .stencilLoadOp  = vk::to_vk<VkAttachmentLoadOp>(attachment.stencil_load_op),
                .stencilStoreOp = vk::to_vk<VkAttachmentStoreOp>(attachment.stencil_store_op),
                .initialLayout  = vk::to_vk<VkImageLayout>(attachment.source_layout),
                .finalLayout    = vk::to_vk<VkImageLayout>(attachment.destination_layout),
            };
        });

        auto color_attachment_refs   = dynarray<dynarray<VkAttachmentReference>> {};
        auto resolve_attachment_refs = dynarray<dynarray<VkAttachmentReference>> {};
        auto depth_attachment_refs   = dynarray<std::optional<VkAttachmentReference>> {};
        auto subpasses               = dynarray<VkSubpassDescription> {};
        auto subpasses_deps          = dynarray<VkSubpassDependency> {};

        color_attachment_refs.reserve(description.subpasses.size());
        resolve_attachment_refs.reserve(description.subpasses.size());
        depth_attachment_refs.reserve(description.subpasses.size());
        subpasses.reserve(description.subpasses.size());
        subpasses_deps.reserve(description.subpasses.size() + 1);

        for (const auto& current : description.subpasses) {
            auto& color_attachment_ref = color_attachment_refs.emplace_back(transform(current.color_attachment_refs,
                                                                                      [](const subpass::ref& ref) noexcept {
                                                                                          return to_vk_attachment_ref(ref);
                                                                                      }));

            auto& resolve_attachment_ref = resolve_attachment_refs.emplace_back(transform(current.resolve_attachment_refs,
                                                                                          [](const subpass::ref& ref) noexcept {
                                                                                              return to_vk_attachment_ref(ref);
                                                                                          }));

            depth_attachment_refs.emplace_back(
              current.depth_attachment_ref
                ? std::optional<VkAttachmentReference> { to_vk_attachment_ref(*current.depth_attachment_ref) }
                : std::nullopt);

            const auto& depth_attachment_ref = depth_attachment_refs.back();

            subpasses.emplace_back(VkSubpassDescription {
              .flags                   = 0,
              .pipelineBindPoint       = vk::to_vk<VkPipelineBindPoint>(current.bind_point),
              .inputAttachmentCount    = 0u,
              .pInputAttachments       = nullptr,
              .colorAttachmentCount    = as<u32>(color_attachment_ref.size()),
              .pColorAttachments       = stdr::data(color_attachment_ref),
              .pResolveAttachments     = stdr::data(resolve_attachment_ref),
              .pDepthStencilAttachment = depth_attachment_ref.has_value() ? &*depth_attachment_ref : nullptr,
              .preserveAttachmentCount = 0u,
              .pPreserveAttachments    = nullptr,
            });
        }

        if (not description.subpasses.empty()) {
            subpasses_deps.emplace_back(VkSubpassDependency {
              .srcSubpass      = VK_SUBPASS_EXTERNAL,
              .dstSubpass      = 0u,
              .srcStageMask    = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
              .dstStageMask    = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
              .srcAccessMask   = 0,
              .dstAccessMask   = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
              .dependencyFlags = 0,
            });

            for (auto i = usize { 1u }; i < description.subpasses.size(); ++i)
                subpasses_deps.emplace_back(VkSubpassDependency {
                  .srcSubpass      = as<u32>(i - 1),
                  .dstSubpass      = as<u32>(i),
                  .srcStageMask    = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                  .dstStageMask    = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                  .srcAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                  .dstAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                  .dependencyFlags = 0,
                });

            if (description.subpasses.size() > 1)
                subpasses_deps.emplace_back(VkSubpassDependency {
                  .srcSubpass      = as<u32>(description.subpasses.size() - 1),
                  .dstSubpass      = VK_SUBPASS_EXTERNAL,
                  .srcStageMask    = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                  .dstStageMask    = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                  .srcAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                  .dstAccessMask   = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                  .dependencyFlags = 0,
                });
        }

        const auto vk_create_info = VkRenderPassCreateInfo {
            .sType           = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
            .pNext           = nullptr,
            .flags           = 0,
            .attachmentCount = as<u32>(attachments.size()),
            .pAttachments    = stdr::data(attachments),
            .subpassCount    = as<u32>(subpasses.size()),
            .pSubpasses      = stdr::data(subpasses),
            .dependencyCount = as<u32>(subpasses_deps.size()),
            .pDependencies   = stdr::data(subpasses_deps),
        };

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<VkRenderPass>(element.table->vkCreateRenderPass, element.device, &vk_create_info, nullptr));
        out.handle.handle = handle;

        out.handle.device = element.device;
        out.handle.table  = element.table;

        out.description                = allocate_unsafe<render_pass_description>(description);
        out.handle.payload.description = out.description.get();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto render_pass::create(view::device device, const render_pass_description& description) noexcept -> expected<render_pass> {
        TryTo(result, do_create(device, description));

        auto out          = render_pass { std::move(result.handle) };
        out.m_description = std::move(result.description);

        return expected<render_pass> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto render_pass::allocate(view::device device, const render_pass_description& description) noexcept
      -> expected<heap_ptr<render_pass>> {
        TryTo(result, do_create(device, description));

        auto out           = allocate_unsafe<render_pass>(std::move(result.handle));
        out->m_description = std::move(result.description);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
