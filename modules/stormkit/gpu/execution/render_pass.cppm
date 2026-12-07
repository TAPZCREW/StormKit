// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>
#include <stormkit/core/private_tag_macro.hpp>
#include <stormkit/core/try_expected.hpp>

#include <stormkit/gpu/api.hpp>
#include <stormkit/gpu/vulkan.hpp>

export module stormkit.gpu.execution:render_pass;

import std;

import stormkit.core;
import stormkit.math;
import stormkit.gpu.core;
import stormkit.gpu.resource;

import :descriptors;

namespace stdr = std::ranges;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct attachment_description {
            pixel_format      format  = pixel_format::undefined;
            sample_count_flag samples = sample_count_flag::c1;

            attachment_load_operation  load_op  = attachment_load_operation::clear;
            attachment_store_operation store_op = attachment_store_operation::store;

            attachment_load_operation  stencil_load_op  = attachment_load_operation::dont_care;
            attachment_store_operation stencil_store_op = attachment_store_operation::dont_care;

            image_layout source_layout      = image_layout::undefined;
            image_layout destination_layout = image_layout::present_src;

            bool resolve = false;
        };

        struct subpass {
            struct ref {
                u32          attachment_id = 0u;
                image_layout layout        = image_layout::attachment_optimal;
            };

            pipeline_bind_point bind_point = pipeline_bind_point::graphics;
            dynarray<ref>       color_attachment_refs {};
            dynarray<ref>       resolve_attachment_refs {};
            std::optional<ref>  depth_attachment_ref = std::nullopt;
        };

        struct render_pass_description {
            dynarray<attachment_description> attachments {};
            dynarray<subpass>                subpasses {};

            auto is_compatible(const render_pass_description& other) const noexcept -> bool;
        };

        struct render_pass_payload final {
            const render_pass_description* description = nullptr;
        };

        struct frame_buffer_payload final {
            math::uextent2                    extent {};
            const dynarray<view::image_view>* attachments      = nullptr;
            usize                             attachment_count = 0;
        };

        using render_pass_handle  = payload_device_handle<VkRenderPass, render_pass_payload>;
        using frame_buffer_handle = payload_device_handle<VkFramebuffer, frame_buffer_payload>;

        struct render_pass_interface: gpu_object_interface {
            [[nodiscard]]
            auto description(this const auto& self) noexcept -> render_pass_description;

            [[nodiscard]]
            auto is_compatible(this const auto& self, const render_pass_description& description) noexcept -> bool;
        };

        struct frame_buffer_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto extent(this const auto& self) noexcept -> math::uextent2;

            [[nodiscard]]
            constexpr auto attachments(this const auto& self) noexcept -> array_view<const view::image_view>;
        };

        inline constexpr auto destroy_render_pass = +[](const render_pass_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyRenderPass(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_frame_buffer = +[](const frame_buffer_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyFramebuffer(handle.device, handle.handle, nullptr);
        };

        using render_pass_trait = gpu_object_trait<render_pass_handle, destroy_render_pass, render_pass_interface>;

        using frame_buffer_trait = gpu_object_trait<frame_buffer_handle, destroy_frame_buffer, frame_buffer_interface>;

        namespace view {
            using render_pass  = core::view<render_pass_trait>;
            using frame_buffer = core::view<frame_buffer_trait>;
        } // namespace view

        class STORMKIT_GPU_API render_pass: public owned<render_pass_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, const render_pass_description& description) noexcept -> expected<render_pass>;

            [[nodiscard]]
            static auto allocate(view::device device, const render_pass_description& description) noexcept
              -> expected<heap_ptr<render_pass>>;

          private:
            struct creation_result {
                render_pass_handle                handle;
                heap_ptr<render_pass_description> description;
            };

            static auto do_create(view::device device, const render_pass_description& description) noexcept
              -> expected<creation_result>;

            render_pass(render_pass_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<render_pass_description> m_description;
        };

        class STORMKIT_GPU_API frame_buffer: public owned<frame_buffer_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device                       device,
                               view::render_pass                  render_pass,
                               const math::uextent2&              extent,
                               array_view<const view::image_view> attachments) noexcept -> expected<frame_buffer>;

            [[nodiscard]]
            static auto allocate(view::device                       device,
                                 view::render_pass                  render_pass,
                                 const math::uextent2&              extent,
                                 array_view<const view::image_view> attachments) noexcept -> expected<heap_ptr<frame_buffer>>;

          private:
            struct creation_result {
                frame_buffer_handle                  handle;
                heap_ptr<dynarray<view::image_view>> attachments;
            };

            static auto do_create(view::device                       device,
                                  view::render_pass                  render_pass,
                                  const math::uextent2&              extent,
                                  array_view<const view::image_view> attachments) noexcept -> expected<creation_result>;

            frame_buffer(frame_buffer_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<dynarray<view::image_view>> m_attachments;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const render_pass& value) noexcept -> view::render_pass;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::render_pass& value) noexcept -> view::render_pass;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const frame_buffer& value) noexcept -> view::frame_buffer;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::frame_buffer& value) noexcept -> view::frame_buffer;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto render_pass_description::is_compatible(const render_pass_description& other) const noexcept -> bool {
        if (stdr::size(subpasses) != stdr::size(other.subpasses)) return false;

        const auto compatible_ref = [this, &other](const subpass::ref& ref_1, const subpass::ref& ref_2) noexcept -> bool {
            if (ref_1.attachment_id >= stdr::size(attachments) or ref_2.attachment_id >= stdr::size(other.attachments))
                return false;

            if (ref_1.layout != ref_2.layout) return false;

            const auto& attachment_1 = attachments[ref_1.attachment_id];
            const auto& attachment_2 = other.attachments[ref_2.attachment_id];

            return attachment_1.format == attachment_2.format and attachment_1.samples == attachment_2.samples;
        };

        for (auto i = usize { 0u }; i < stdr::size(subpasses); ++i) {
            const auto& subpass_1 = subpasses[i];
            const auto& subpass_2 = other.subpasses[i];

            if (subpass_1.bind_point != subpass_2.bind_point) return false;

            if (stdr::size(subpass_1.color_attachment_refs) != stdr::size(subpass_2.color_attachment_refs)) return false;
            if (stdr::size(subpass_1.resolve_attachment_refs) != stdr::size(subpass_2.resolve_attachment_refs)) return false;

            for (auto j = 0u; j < stdr::size(subpass_1.color_attachment_refs); ++j)
                if (not compatible_ref(subpass_1.color_attachment_refs[j], subpass_2.color_attachment_refs[j])) return false;

            for (auto j = 0u; j < stdr::size(subpass_1.resolve_attachment_refs); ++j)
                if (not compatible_ref(subpass_1.resolve_attachment_refs[j], subpass_2.resolve_attachment_refs[j])) return false;

            if (subpass_1.depth_attachment_ref.has_value() != subpass_2.depth_attachment_ref.has_value()) return false;

            if (subpass_1.depth_attachment_ref
                and not compatible_ref(*subpass_1.depth_attachment_ref, *subpass_2.depth_attachment_ref))
                return false;
        }

        return true;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto render_pass_interface::description(this const auto& self) noexcept -> render_pass_description {
        return *self.handle().payload.description;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto render_pass_interface::is_compatible(this const auto& self, const render_pass_description& description) noexcept
      -> bool {
        return self.description().is_compatible(description);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto frame_buffer_interface::extent(this const auto& self) noexcept -> math::uextent2 {
        return self.handle().payload.extent;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto frame_buffer_interface::attachments(this const auto& self) noexcept -> array_view<const view::image_view> {
        const auto payload = self.handle().payload;

        EXPECTS(payload.attachments != nullptr);
        return array_view<const view::image_view> { payload.attachments->data(), payload.attachment_count };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const render_pass& value) noexcept -> view::render_pass {
        return view::render_pass { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::render_pass& value) noexcept -> view::render_pass {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const frame_buffer& value) noexcept -> view::frame_buffer {
        return view::frame_buffer { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::frame_buffer& value) noexcept -> view::frame_buffer {
        return value;
    }
} // namespace stormkit::gpu
