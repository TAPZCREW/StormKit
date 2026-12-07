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

export module stormkit.gpu.execution:command_buffer;

import std;

import stormkit.core;
import stormkit.gpu.core;
import stormkit.gpu.resource;

import :descriptors;
import :pipeline;
import :render_pass;
import :swapchain;

namespace stdr = std::ranges;

namespace cmeta    = stormkit::core::meta;
namespace cmonadic = stormkit::core::monadic;

namespace stormkit::gpu {
    export {
        struct render_pass_inheritance_info {
            std::optional<view::render_pass>  render_pass = std::nullopt;
            u32                               subpass     = 0u;
            std::optional<view::frame_buffer> framebuffer = std::nullopt;
        };

        struct rendering_inheritance_info {
            u32                         view_mask = 0u;
            dynarray<pixel_format>      color_attachments {};
            std::optional<pixel_format> depth_attachment   = std::nullopt;
            std::optional<pixel_format> stencil_attachment = std::nullopt;

            sample_count_flag rasterization_samples = sample_count_flag::c1;
        };

        using inheritance_info = std::variant<std::monostate, render_pass_inheritance_info, rendering_inheritance_info>;

        struct rendering_info {
            struct resolve {
                view::image_view  image_view;
                resolve_mode_flag mode   = resolve_mode_flag::none;
                image_layout      layout = image_layout::attachment_optimal;
            };

            struct attachment {
                view::image_view image_view;
                image_layout     layout = image_layout::attachment_optimal;

                std::optional<resolve> resolve = std::nullopt;

                attachment_load_operation  load_op  = attachment_load_operation::clear;
                attachment_store_operation store_op = attachment_store_operation::store;

                std::optional<clear_value> clear_value = std::nullopt;
            };

            math::irect render_area {};
            u32         layer_count = 1u;
            u32         view_mask   = 0u;

            dynarray<attachment>      color_attachments {};
            std::optional<attachment> depth_attachment   = std::nullopt;
            std::optional<attachment> stencil_attachment = std::nullopt;
        };

        enum class command_buffer_status {
            initial,
            recording,
            executable,
        };

        struct command_buffer_state final {
            command_buffer_status status = command_buffer_status::initial;
        };

        struct command_buffer_payload final {
            command_buffer_state* state = nullptr;
            command_buffer_level  level = command_buffer_level::primary;
        };

        struct queue_payload final {
            queue_entry entry {};
        };

        using command_buffer_handle = payload_device_handle<VkCommandBuffer, command_buffer_payload>;
        using command_pool_handle   = device_handle<VkCommandPool>;
        using queue_handle          = payload_device_handle<VkQueue, queue_payload>;

        struct command_buffer_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto status(this const auto& self) noexcept -> command_buffer_status;

            [[nodiscard]]
            constexpr auto level(this const auto& self) noexcept -> command_buffer_level;

            template<typename Closure>
            auto record(this auto&       self,
                        const Closure&   closure,
                        bool             one_time_submit = false,
                        inheritance_info info            = std::monostate {}) noexcept -> expected<void>;

            auto reset(this auto& self) noexcept -> expected<void>;
            auto begin(this auto& self, bool one_time_submit = false, inheritance_info info = std::monostate {}) noexcept
              -> expected<void>;
            auto end(this auto& self) noexcept -> expected<void>;

            auto begin_debug_region(this const auto&  self,
                                    string_view       name,
                                    const fcolor_rgb& color = colors::white<f32>) noexcept -> void;
            auto insert_debug_label(this const auto&  self,
                                    string_view       name,
                                    const fcolor_rgb& color = colors::white<f32>) noexcept -> void;
            auto end_debug_region(this const auto& self) noexcept -> void;

            auto begin_rendering(this const auto&      self,
                                 const rendering_info& info,
                                 bool                  secondary_commandbuffers = false) noexcept -> void;
            auto begin_render_pass(this const auto&              self,
                                   view::render_pass             render_pass,
                                   view::frame_buffer            framebuffer,
                                   array_view<const clear_value> clear_values             = {},
                                   bool                          secondary_commandbuffers = false) noexcept -> void;
            auto next_subpass(this const auto& self) noexcept -> void;
            auto end_render_pass(this const auto& self) noexcept -> void;
            auto end_rendering(this const auto& self) noexcept -> void;

            auto bind_pipeline(this const auto& self, view::pipeline pipeline) noexcept -> void;
            auto set_viewport(this const auto& self, u32 first_viewport, array_view<const viewport> viewports) noexcept -> void;
            auto set_scissor(this const auto& self, u32 first_scissor, array_view<const scissor> scissors) noexcept -> void;
            auto set_line_width(this const auto& self, f32 width) noexcept -> void;
            auto set_depth_bias(this const auto& self, f32 constant_factor, f32 clamp, f32 slope_factor) noexcept -> void;
            auto set_blend_constants(this const auto& self, array_view<const f32> constants) noexcept -> void;
            auto set_depth_bounds(this const auto& self, f32 min, f32 max) noexcept -> void;
            auto set_stencil_compare_mask(this const auto& self, stencil_face_flag face, u32 mask) noexcept -> void;
            auto set_stencil_write_mask(this const auto& self, stencil_face_flag face, u32 mask) noexcept -> void;
            auto set_stencil_reference(this const auto& self, stencil_face_flag face, u32 reference) noexcept -> void;

            auto dispatch(this const auto& self, u32 group_count_x, u32 group_count_y, u32 group_count_z) noexcept -> void;

            auto draw(this const auto& self,
                      u32              vertex_count,
                      u32              instance_count = 1u,
                      u32              first_vertex   = 0u,
                      u32              first_instance = 0u) noexcept -> void;
            auto draw_indexed(this const auto& self,
                              u32              index_count,
                              u32              instance_count = 1u,
                              u32              first_index    = 0u,
                              i32              vertex_offset  = 0,
                              u32              first_instance = 0u) noexcept -> void;
            auto draw_indirect(this const auto& self, view::buffer buffer, usize offset, u32 draw_count, u32 stride) noexcept
              -> void;
            auto draw_indexed_indirect(this const auto& self,
                                       view::buffer     buffer,
                                       usize            offset,
                                       u32              draw_count,
                                       u32              stride) noexcept -> void;

            auto bind_vertex_buffers(this const auto&               self,
                                     array_view<const view::buffer> buffers,
                                     array_view<const u64>          offsets) noexcept -> void;
            auto bind_index_buffer(this const auto& self,
                                   view::buffer     buffer,
                                   u64              offset        = 0,
                                   bool             large_indices = false) noexcept -> void;
            auto bind_descriptor_sets(this const auto&                       self,
                                      view::pipeline                         pipeline,
                                      view::pipeline_layout                  layout,
                                      array_view<const view::descriptor_set> descriptor_sets,
                                      array_view<const u32>                  dynamic_offsets = {}) noexcept -> void;

            auto copy_buffer(this const auto& self,
                             view::buffer     src,
                             view::buffer     dst,
                             usize            size,
                             u64              src_offset = 0u,
                             u64              dst_offset = 0u) noexcept -> void;
            auto copy_buffer_to_image(this const auto&                    self,
                                      view::buffer                        src,
                                      view::image                         dst,
                                      array_view<const buffer_image_copy> buffer_image_copies = {}) noexcept -> void;
            auto copy_image_to_buffer(this const auto&                    self,
                                      view::image                         src,
                                      view::buffer                        dst,
                                      array_view<const buffer_image_copy> buffer_image_copies = {}) noexcept -> void;
            auto copy_image(this const auto&                self,
                            view::image                     src,
                            view::image                     dst,
                            image_layout                    src_layout,
                            image_layout                    dst_layout,
                            const image_subresource_layers& src_subresource_layers,
                            const image_subresource_layers& dst_subresource_layers,
                            const math::uextent3&           extent) noexcept -> void;
            auto resolve_image(this const auto&                self,
                               view::image                     src,
                               view::image                     dst,
                               image_layout                    src_layout,
                               image_layout                    dst_layout,
                               const image_subresource_layers& src_subresource_layers = {},
                               const image_subresource_layers& dst_subresource_layers = {}) noexcept -> void;
            auto blit_image(this const auto&              self,
                            view::image                   src,
                            view::image                   dst,
                            image_layout                  src_layout,
                            image_layout                  dst_layout,
                            array_view<const blit_region> regions,
                            filter                        filter) noexcept -> void;
            auto transition_image_layout(this const auto&               self,
                                         view::image                    image,
                                         image_layout                   src_layout,
                                         image_layout                   dst_layout,
                                         const image_subresource_range& subresource_range = {}) noexcept -> void;

            template<typename Command_buffer_range>
            auto execute_sub_command_buffers(this const auto& self, const Command_buffer_range& command_buffers) noexcept -> void;

            auto pipeline_barrier(this const auto&                       self,
                                  pipeline_stage_flag                    src_mask,
                                  pipeline_stage_flag                    dst_mask,
                                  dependency_flag                        dependency,
                                  array_view<const memory_barrier>       memory_barriers        = {},
                                  array_view<const buffermemory_barrier> buffer_memory_barriers = {},
                                  array_view<const imagememory_barrier>  image_memory_barriers  = {}) noexcept -> void;

            auto push_constants(this const auto&            self,
                                view::pipeline_layout       pipeline_layout,
                                shader_stage_flag           stage,
                                array_view<const std::byte> data,
                                u32                         offset = 0u) noexcept -> void;
        };

        struct command_pool_interface: gpu_object_interface {};

        inline constexpr auto destroy_command_pool = +[](const command_pool_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyCommandPool(handle.device, handle.handle, nullptr);
        };

        using command_buffer_trait = gpu_object_trait<command_buffer_handle,
                                                      noop_deleter<command_buffer_handle>,
                                                      command_buffer_interface>;

        using command_pool_trait = gpu_object_trait<command_pool_handle, destroy_command_pool, command_pool_interface>;

        namespace view {
            using command_buffer = core::view<command_buffer_trait>;
            using command_pool   = core::view<command_pool_trait>;
        } // namespace view

        struct submit_info {
            array_view<const view::semaphore>      wait_semaphores {};
            array_view<const pipeline_stage_flag>  wait_dst_stages {};
            array_view<const view::command_buffer> command_buffers {};
            array_view<const view::semaphore>      signal_semaphores {};
        };

        struct queue_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto entry(this const auto& self) noexcept -> queue_entry;

            auto wait_idle(this const auto& self) noexcept -> expected<void>;

            auto submit(this const auto&              self,
                        array_view<const submit_info> submit_infos,
                        std::optional<view::fence>    fence = std::nullopt) noexcept -> expected<void>;

            auto submit(this const auto& self, const submit_info& info, std::optional<view::fence> fence = std::nullopt) noexcept
              -> expected<void>;

            [[nodiscard]]
            auto present(this const auto&                  self,
                         array_view<const view::swapchain> swapchains,
                         array_view<const view::semaphore> wait_semaphores,
                         array_view<const u32>             image_indices) noexcept -> expected<result>;
        };

        using queue_trait = gpu_object_trait<queue_handle, noop_deleter<queue_handle>, queue_interface>;

        namespace view {
            using queue = core::view<queue_trait>;
        } // namespace view

        class STORMKIT_GPU_API command_buffer: public owned<command_buffer_trait> {
          public:
            using status_type = command_buffer_status;

            [[nodiscard]]
            static auto create(view::command_pool pool, command_buffer_level level = command_buffer_level::primary) noexcept
              -> expected<command_buffer>;

            [[nodiscard]]
            static auto allocate(view::command_pool pool, command_buffer_level level = command_buffer_level::primary) noexcept
              -> expected<heap_ptr<command_buffer>>;

            // Hides core::owned::reset: this resets the recorded commands, not the handle.
            using command_buffer_interface::reset;

            auto submit(view::queue                           queue,
                        array_view<const view::semaphore>     wait_semaphores   = {},
                        array_view<const pipeline_stage_flag> wait_dst_stages   = {},
                        array_view<const view::semaphore>     signal_semaphores = {},
                        std::optional<view::fence>            fence             = std::nullopt) noexcept -> expected<void>;

          private:
            struct creation_result {
                command_buffer_handle          handle;
                heap_ptr<command_buffer_state> state;
            };

            static auto do_create(view::command_pool pool, command_buffer_level level) noexcept -> expected<creation_result>;

            command_buffer(command_buffer_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<command_buffer_state> m_state;

            friend class command_pool;
        };

        class STORMKIT_GPU_API command_pool: public owned<command_pool_trait> {
          public:
            struct create_info {
                view::queue queue;
                bool        reset     = true;
                bool        transient = false;
            };

            [[nodiscard]]
            static auto create(view::device device, const create_info& info) noexcept -> expected<command_pool>;

            [[nodiscard]]
            static auto allocate(view::device device, const create_info& info) noexcept -> expected<heap_ptr<command_pool>>;

            [[nodiscard]]
            auto create_command_buffer(command_buffer_level level = command_buffer_level::primary) const noexcept
              -> expected<command_buffer>;

            [[nodiscard]]
            auto create_command_buffers(usize count, command_buffer_level level = command_buffer_level::primary) const noexcept
              -> expected<dynarray<command_buffer>>;

            [[nodiscard]]
            auto allocate_command_buffer(command_buffer_level level = command_buffer_level::primary) const noexcept
              -> expected<heap_ptr<command_buffer>>;

            [[nodiscard]]
            auto allocate_command_buffers(usize count, command_buffer_level level = command_buffer_level::primary) const noexcept
              -> expected<dynarray<heap_ptr<command_buffer>>>;

          private:
            static auto do_create(view::device device, const create_info& info) noexcept -> expected<command_pool_handle>;

            command_pool(command_pool_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        class STORMKIT_GPU_API queue: public owned<queue_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, const queue_entry& entry) noexcept -> expected<queue>;

            [[nodiscard]]
            static auto allocate(view::device device, const queue_entry& entry) noexcept -> expected<heap_ptr<queue>>;

          private:
            queue(queue_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const command_buffer& value) noexcept -> view::command_buffer;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::command_buffer& value) noexcept -> view::command_buffer;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const command_pool& value) noexcept -> view::command_pool;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::command_pool& value) noexcept -> view::command_pool;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const queue& value) noexcept -> view::queue;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::queue& value) noexcept -> view::queue;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    namespace {
        constexpr auto
          OLD_LAYOUT_ACCESS_MAP = make_static_hash_map<VkImageLayout, std::pair<VkAccessFlags, VkPipelineStageFlags>>({
            { VK_IMAGE_LAYOUT_UNDEFINED,                                  { VK_ACCESS_NONE, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT }            },
            { VK_IMAGE_LAYOUT_PREINITIALIZED,                             { VK_ACCESS_NONE, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT }            },
            { VK_IMAGE_LAYOUT_GENERAL,
             { VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT }                                                                            },
            { VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
             { VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT }                                                                            },
            { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
             { VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT }                                                                            },
            { VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL,
             { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT }                                                                                },
            { VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL,
             { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT }                                                                                },
            { VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
             { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT }                                                                                },
            { VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
             { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT }                                    },
            { VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             { VK_ACCESS_INPUT_ATTACHMENT_READ_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT }                                                },
            { VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,                       { VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }  },
            { VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,                       { VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT } },
            { VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,                         { VK_ACCESS_MEMORY_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }    },
            { VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,                            { VK_ACCESS_MEMORY_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }    },
        });

        constexpr auto NEW_LAYOUT_ACCESS_MAP = make_static_hash_map<VkImageLayout,
                                                                    std::pair<VkAccessFlags, VkPipelineStageFlags>>({
          { VK_IMAGE_LAYOUT_UNDEFINED,                                  { VK_ACCESS_NONE, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT }                },
          { VK_IMAGE_LAYOUT_PREINITIALIZED,                             { VK_ACCESS_NONE, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT }                },
          { VK_IMAGE_LAYOUT_GENERAL,
           { VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT }                                   },
          { VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL,
           { VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
              VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT }                                                                                },
          { VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
           { VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
              VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT }                                                                                },
          { VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_STENCIL_READ_ONLY_OPTIMAL,
           { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT }                                                                                   },
          { VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_STENCIL_ATTACHMENT_OPTIMAL,
           { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT }                                                                                   },
          { VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
           { VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT }                                                                                   },
          { VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,            { VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT }    },
          { VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,                   { VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT } },
          { VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,                       { VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }      },
          { VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,                       { VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }     },
          { VK_IMAGE_LAYOUT_SHARED_PRESENT_KHR,                         { VK_ACCESS_MEMORY_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }        },
          { VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,                            { VK_ACCESS_MEMORY_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT }        },
        });
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    export STORMKIT_FORCE_INLINE
    constexpr auto to_vk_clear_value(const clear_value& value) noexcept -> VkClearValue {
        return cmonadic::either(
          [](const clear_color& color) noexcept -> VkClearValue {
              return VkClearValue {
                  .color = VkClearColorValue { .float32 = { color.color.r, color.color.g, color.color.b, color.color.a } },
              };
          },
          [](const clear_depth_stencil& value) noexcept -> VkClearValue {
              return VkClearValue {
                  .depthStencil = VkClearDepthStencilValue { .depth = value.depth, .stencil = value.stencil },
              };
          })(value);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    export STORMKIT_FORCE_INLINE
    constexpr auto to_vk_subresource_layers(const image_subresource_layers& layers) noexcept -> VkImageSubresourceLayers {
        return VkImageSubresourceLayers {
            .aspectMask     = vk::to_vk<VkImageAspectFlags>(layers.aspect_mask),
            .mipLevel       = layers.mip_level,
            .baseArrayLayer = layers.base_array_layer,
            .layerCount     = layers.layer_count,
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    export STORMKIT_FORCE_INLINE
    constexpr auto to_vk_subresource_range(const image_subresource_range& range) noexcept -> VkImageSubresourceRange {
        return VkImageSubresourceRange {
            .aspectMask     = vk::to_vk<VkImageAspectFlags>(range.aspect_mask),
            .baseMipLevel   = range.base_mip_level,
            .levelCount     = range.level_count,
            .baseArrayLayer = range.base_array_layer,
            .layerCount     = range.layer_count,
        };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto command_buffer_interface::status(this const auto& self) noexcept -> command_buffer_status {
        return self.handle().payload.state->status;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto command_buffer_interface::level(this const auto& self) noexcept -> command_buffer_level {
        return self.handle().payload.level;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::begin(this auto& self, bool one_time_submit, inheritance_info info) noexcept
      -> expected<void> {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::initial);

        auto rendering_color_attachments = dynarray<VkFormat> {};

        auto vk_rendering_inheritance_info = VkCommandBufferInheritanceRenderingInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO,
            .pNext = nullptr,
        };

        const auto vk_inheritance_info = [&] noexcept {
            auto vk_info = VkCommandBufferInheritanceInfo {
                .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO,
                .pNext = nullptr,
            };

            if (is<render_pass_inheritance_info>(info)) {
                const auto& inheritance = as<render_pass_inheritance_info>(info);

                if (inheritance.render_pass) vk_info.renderPass = inheritance.render_pass->native_handle();
                vk_info.subpass = inheritance.subpass;
                if (inheritance.framebuffer) vk_info.framebuffer = inheritance.framebuffer->native_handle();
            } else if (is<rendering_inheritance_info>(info)) {
                const auto& inheritance = as<rendering_inheritance_info>(info);

                rendering_color_attachments = transform(inheritance.color_attachments, [](const auto& format) static noexcept {
                    return vk::to_vk<VkFormat>(format);
                });

                vk_rendering_inheritance_info.viewMask                = inheritance.view_mask;
                vk_rendering_inheritance_info.colorAttachmentCount    = as<u32>(inheritance.color_attachments.size());
                vk_rendering_inheritance_info.pColorAttachmentFormats = stdr::data(rendering_color_attachments);

                if (inheritance.depth_attachment)
                    vk_rendering_inheritance_info.depthAttachmentFormat = vk::to_vk<VkFormat>(*inheritance.depth_attachment);

                if (inheritance.stencil_attachment)
                    vk_rendering_inheritance_info.stencilAttachmentFormat = vk::to_vk<VkFormat>(*inheritance.stencil_attachment);

                vk_rendering_inheritance_info.rasterizationSamples = vk::to_vk<
                  VkSampleCountFlagBits>(inheritance.rasterization_samples);

                vk_info.pNext = &vk_rendering_inheritance_info;
            }

            return vk_info;
        }();

        const auto flags = [&] noexcept {
            auto vk_flags = as<VkCommandBufferUsageFlags>(one_time_submit ? VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
                                                                          : VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT);

            if (handle.payload.level == command_buffer_level::secondary and not std::holds_alternative<std::monostate>(info))
                vk_flags |= as<VkCommandBufferUsageFlags>(VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT);

            return vk_flags;
        }();

        const auto begin_info = VkCommandBufferBeginInfo {
            .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .pNext            = nullptr,
            .flags            = flags,
            .pInheritanceInfo = &vk_inheritance_info,
        };

        Try(vk::call_checked(handle.table->vkBeginCommandBuffer, handle.handle, &begin_info));
        handle.payload.state->status = command_buffer_status::recording;

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::end(this auto& self) noexcept -> expected<void> {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        Try(vk::call_checked(handle.table->vkEndCommandBuffer, handle.handle));
        handle.payload.state->status = command_buffer_status::executable;

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::reset(this auto& self) noexcept -> expected<void> {
        const auto handle = self.handle();

        Try(vk::call_checked(handle.table->vkResetCommandBuffer, handle.handle, 0));
        handle.payload.state->status = command_buffer_status::initial;

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Closure>
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::record(this auto&       self,
                                                 const Closure&   closure,
                                                 bool             one_time_submit,
                                                 inheritance_info info) noexcept -> expected<void> {
        Try(self.begin(one_time_submit, info));
        closure(view_of(self));
        return { self.end() };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::begin_debug_region(this const auto& self, string_view name, const fcolor_rgb& color) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        if (not vkCmdBeginDebugUtilsLabelEXT) return;

        const auto label = string { name };

        const auto info = VkDebugUtilsLabelEXT {
            .sType      = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT,
            .pNext      = nullptr,
            .pLabelName = label.c_str(),
            .color      = { color.r, color.g, color.b, 1.f },
        };

        vk::call(vkCmdBeginDebugUtilsLabelEXT, handle.handle, &info);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::insert_debug_label(this const auto& self, string_view name, const fcolor_rgb& color) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        if (not vkCmdInsertDebugUtilsLabelEXT) return;

        const auto label = string { name };

        const auto info = VkDebugUtilsLabelEXT {
            .sType      = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT,
            .pNext      = nullptr,
            .pLabelName = label.c_str(),
            .color      = { color.r, color.g, color.b, 1.f },
        };

        vk::call(vkCmdInsertDebugUtilsLabelEXT, handle.handle, &info);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::end_debug_region(this const auto& self) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        if (not vkCmdEndDebugUtilsLabelEXT) return;

        vk::call(vkCmdEndDebugUtilsLabelEXT, handle.handle);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::begin_rendering(this const auto&      self,
                                                   const rendering_info& info,
                                                   bool                  secondary_commandbuffers) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto to_attachment = [](const rendering_info::attachment& attachment) noexcept {
            auto attachment_info = VkRenderingAttachmentInfo {
                .sType              = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .pNext              = nullptr,
                .imageView          = attachment.image_view.native_handle(),
                .imageLayout        = vk::to_vk<VkImageLayout>(attachment.layout),
                .resolveMode        = {},
                .resolveImageView   = VK_NULL_HANDLE,
                .resolveImageLayout = {},
                .loadOp             = vk::to_vk<VkAttachmentLoadOp>(attachment.load_op),
                .storeOp            = vk::to_vk<VkAttachmentStoreOp>(attachment.store_op),
                .clearValue         = {},
            };

            if (attachment.resolve) {
                const auto& resolve = *attachment.resolve;

                attachment_info.resolveMode        = vk::to_vk<VkResolveModeFlagBits>(resolve.mode);
                attachment_info.resolveImageView   = resolve.image_view.native_handle();
                attachment_info.resolveImageLayout = vk::to_vk<VkImageLayout>(resolve.layout);
            }

            if (attachment.clear_value) attachment_info.clearValue = to_vk_clear_value(*attachment.clear_value);

            return attachment_info;
        };

        const auto color_attachments = transform(info.color_attachments, to_attachment);

        auto depth_attachment   = std::optional<VkRenderingAttachmentInfo> {};
        auto stencil_attachment = std::optional<VkRenderingAttachmentInfo> {};

        if (info.depth_attachment) depth_attachment = to_attachment(*info.depth_attachment);
        if (info.stencil_attachment) stencil_attachment = to_attachment(*info.stencil_attachment);

        const auto rendering_info_vk = VkRenderingInfo {
            .sType                = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .pNext                = nullptr,
            .flags                = secondary_commandbuffers ? VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT : 0u,
            .renderArea           = vk::to_vk(info.render_area),
            .layerCount           = info.layer_count,
            .viewMask             = info.view_mask,
            .colorAttachmentCount = as<u32>(color_attachments.size()),
            .pColorAttachments    = stdr::data(color_attachments),
            .pDepthAttachment     = depth_attachment ? &*depth_attachment : nullptr,
            .pStencilAttachment   = stencil_attachment ? &*stencil_attachment : nullptr,
        };

        vk::call(handle.table->vkCmdBeginRendering, handle.handle, &rendering_info_vk);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::begin_render_pass(this const auto&              self,
                                                     view::render_pass             render_pass,
                                                     view::frame_buffer            framebuffer,
                                                     array_view<const clear_value> clear_values,
                                                     bool                          secondary_commandbuffers) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_clear_values = transform(clear_values, to_vk_clear_value);

        const auto framebuffer_extent = framebuffer.extent();

        const auto begin_info = VkRenderPassBeginInfo {
            .sType       = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .pNext       = nullptr,
            .renderPass  = render_pass.native_handle(),
            .framebuffer = framebuffer.native_handle(),
            .renderArea  = VkRect2D { .offset = { 0, 0 }, .extent = { framebuffer_extent->width, framebuffer_extent->height } },
            .clearValueCount = as<u32>(vk_clear_values.size()),
            .pClearValues    = stdr::data(vk_clear_values),
        };

        const auto contents = secondary_commandbuffers ? VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS
                                                       : VK_SUBPASS_CONTENTS_INLINE;

        vk::call(handle.table->vkCmdBeginRenderPass, handle.handle, &begin_info, contents);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::next_subpass(this const auto& self) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdNextSubpass, handle.handle, VK_SUBPASS_CONTENTS_INLINE);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::end_render_pass(this const auto& self) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdEndRenderPass, handle.handle);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::end_rendering(this const auto& self) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdEndRendering, handle.handle);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::bind_pipeline(this const auto& self, view::pipeline pipeline) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto bind_point = pipeline.type() == pipeline_type::raster
                                  ? VK_PIPELINE_BIND_POINT_GRAPHICS
                                  : VK_PIPELINE_BIND_POINT_COMPUTE;

        vk::call(handle.table->vkCmdBindPipeline, handle.handle, bind_point, pipeline.native_handle());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::set_viewport(this const auto&           self,
                                                u32                        first_viewport,
                                                array_view<const viewport> viewports) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_viewports = transform(viewports, [](const auto& value) static noexcept { return as<VkViewport>(value); });

        vk::call(handle.table->vkCmdSetViewport,
                 handle.handle,
                 first_viewport,
                 as<u32>(vk_viewports.size()),
                 stdr::data(vk_viewports));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::set_scissor(this const auto&          self,
                                               u32                       first_scissor,
                                               array_view<const scissor> scissors) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_scissors = transform(scissors, [](const auto& value) static noexcept { return as<VkRect2D>(value); });

        vk::call(handle.table->vkCmdSetScissor,
                 handle.handle,
                 first_scissor,
                 as<u32>(vk_scissors.size()),
                 stdr::data(vk_scissors));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_line_width(this const auto& self, f32 width) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetLineWidth, handle.handle, width);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_depth_bias(this const auto& self,
                                                         f32              constant_factor,
                                                         f32              clamp,
                                                         f32              slope_factor) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetDepthBias, handle.handle, constant_factor, clamp, slope_factor);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_blend_constants(this const auto& self, array_view<const f32> constants) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        EXPECTS(stdr::size(constants) >= 4);

        const auto data = array<f32, 4> { constants[0], constants[1], constants[2], constants[3] };

        vk::call(handle.table->vkCmdSetBlendConstants, handle.handle, stdr::data(data));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_depth_bounds(this const auto& self, f32 min, f32 max) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetDepthBounds, handle.handle, min, max);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_stencil_compare_mask(this const auto&  self,
                                                                   stencil_face_flag face,
                                                                   u32               mask) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetStencilCompareMask, handle.handle, vk::to_vk<VkStencilFaceFlags>(face), mask);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_stencil_write_mask(this const auto& self, stencil_face_flag face, u32 mask) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetStencilWriteMask, handle.handle, vk::to_vk<VkStencilFaceFlags>(face), mask);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::set_stencil_reference(this const auto&  self,
                                                                stencil_face_flag face,
                                                                u32               reference) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdSetStencilReference, handle.handle, vk::to_vk<VkStencilFaceFlags>(face), reference);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::dispatch(this const auto& self,
                                                   u32              group_count_x,
                                                   u32              group_count_y,
                                                   u32              group_count_z) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdDispatch, handle.handle, group_count_x, group_count_y, group_count_z);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::draw(this const auto& self,
                                               u32              vertex_count,
                                               u32              instance_count,
                                               u32              first_vertex,
                                               u32              first_instance) noexcept -> void {
        EXPECTS(vertex_count > 0u);

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdDraw, handle.handle, vertex_count, instance_count, first_vertex, first_instance);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::draw_indexed(this const auto& self,
                                                       u32              index_count,
                                                       u32              instance_count,
                                                       u32              first_index,
                                                       i32              vertex_offset,
                                                       u32              first_instance) noexcept -> void {
        EXPECTS(index_count > 0u);

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdDrawIndexed,
                 handle.handle,
                 index_count,
                 instance_count,
                 first_index,
                 vertex_offset,
                 first_instance);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::
      draw_indirect(this const auto& self, view::buffer buffer, usize offset, u32 draw_count, u32 stride) noexcept -> void {
        EXPECTS(draw_count > 0u);

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdDrawIndirect, handle.handle, buffer.native_handle(), offset, draw_count, stride);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto command_buffer_interface::
      draw_indexed_indirect(this const auto& self, view::buffer buffer, usize offset, u32 draw_count, u32 stride) noexcept
      -> void {
        EXPECTS(draw_count > 0u);

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);
        vk::call(handle.table->vkCmdDrawIndexedIndirect, handle.handle, buffer.native_handle(), offset, draw_count, stride);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::bind_vertex_buffers(this const auto&               self,
                                                       array_view<const view::buffer> buffers,
                                                       array_view<const u64>          offsets) noexcept -> void {
        EXPECTS(not stdr::empty(buffers));
        EXPECTS(stdr::size(buffers) == stdr::size(offsets));

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_buffers = transform(buffers, [](const auto& buffer) noexcept { return buffer.native_handle(); });

        vk::call(handle.table->vkCmdBindVertexBuffers,
                 handle.handle,
                 0u,
                 as<u32>(vk_buffers.size()),
                 stdr::data(vk_buffers),
                 stdr::data(offsets));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::bind_index_buffer(this const auto& self,
                                                     view::buffer     buffer,
                                                     u64              offset,
                                                     bool             large_indices) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        vk::call(handle.table->vkCmdBindIndexBuffer,
                 handle.handle,
                 buffer.native_handle(),
                 offset,
                 large_indices ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::bind_descriptor_sets(this const auto&                       self,
                                                        view::pipeline                         pipeline,
                                                        view::pipeline_layout                  layout,
                                                        array_view<const view::descriptor_set> descriptor_sets,
                                                        array_view<const u32>                  dynamic_offsets) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto bind_point = pipeline.type() == pipeline_type::raster
                                  ? VK_PIPELINE_BIND_POINT_GRAPHICS
                                  : VK_PIPELINE_BIND_POINT_COMPUTE;

        const auto vk_descriptor_sets = transform(descriptor_sets, [](const auto& set) noexcept { return set.native_handle(); });

        vk::call(handle.table->vkCmdBindDescriptorSets,
                 handle.handle,
                 bind_point,
                 layout.native_handle(),
                 0u,
                 as<u32>(vk_descriptor_sets.size()),
                 stdr::data(vk_descriptor_sets),
                 as<u32>(dynamic_offsets.size()),
                 stdr::data(dynamic_offsets));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::
      copy_buffer(this const auto& self, view::buffer src, view::buffer dst, usize size, u64 src_offset, u64 dst_offset) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto regions = array<VkBufferCopy, 1> {
            VkBufferCopy { .srcOffset = src_offset, .dstOffset = dst_offset, .size = size }
        };

        vk::call(handle.table->vkCmdCopyBuffer,
                 handle.handle,
                 src.native_handle(),
                 dst.native_handle(),
                 as<u32>(regions.size()),
                 stdr::data(regions));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::copy_buffer_to_image(this const auto&                    self,
                                                        view::buffer                        src,
                                                        view::image                         dst,
                                                        array_view<const buffer_image_copy> buffer_image_copies) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        auto default_copy = array<buffer_image_copy, 1> {};
        default_copy[0]   = buffer_image_copy {
            .buffer_offset       = 0u,
            .buffer_row_length   = 0u,
            .buffer_image_height = 0u,
            .subresource_layers  = {},
            .offset              = {},
            .extent              = dst.extent()
        };

        if (stdr::empty(buffer_image_copies)) buffer_image_copies = default_copy;

        const auto regions = transform(buffer_image_copies, [](const buffer_image_copy& copy) noexcept {
            return VkBufferImageCopy {
                .bufferOffset      = copy.buffer_offset,
                .bufferRowLength   = copy.buffer_row_length,
                .bufferImageHeight = copy.buffer_image_height,
                .imageSubresource  = to_vk_subresource_layers(copy.subresource_layers),
                .imageOffset       = vk::to_vk(copy.offset),
                .imageExtent       = vk::to_vk(copy.extent),
            };
        });

        vk::call(handle.table->vkCmdCopyBufferToImage,
                 handle.handle,
                 src.native_handle(),
                 dst.native_handle(),
                 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                 as<u32>(regions.size()),
                 stdr::data(regions));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::copy_image_to_buffer(this const auto&                    self,
                                                        view::image                         src,
                                                        view::buffer                        dst,
                                                        array_view<const buffer_image_copy> buffer_image_copies) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        auto default_copy = array<buffer_image_copy, 1> {};
        default_copy[0]   = buffer_image_copy {
            .buffer_offset       = 0u,
            .buffer_row_length   = 0u,
            .buffer_image_height = 0u,
            .subresource_layers  = {},
            .offset              = {},
            .extent              = src.extent()
        };

        if (stdr::empty(buffer_image_copies)) buffer_image_copies = default_copy;

        const auto regions = transform(buffer_image_copies, [](const buffer_image_copy& copy) noexcept {
            return VkBufferImageCopy {
                .bufferOffset      = copy.buffer_offset,
                .bufferRowLength   = copy.buffer_row_length,
                .bufferImageHeight = copy.buffer_image_height,
                .imageSubresource  = to_vk_subresource_layers(copy.subresource_layers),
                .imageOffset       = vk::to_vk(copy.offset),
                .imageExtent       = vk::to_vk(copy.extent),
            };
        });

        vk::call(handle.table->vkCmdCopyImageToBuffer,
                 handle.handle,
                 src.native_handle(),
                 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                 dst.native_handle(),
                 as<u32>(regions.size()),
                 stdr::data(regions));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::copy_image(this const auto&                self,
                                              view::image                     src,
                                              view::image                     dst,
                                              image_layout                    src_layout,
                                              image_layout                    dst_layout,
                                              const image_subresource_layers& src_subresource_layers,
                                              const image_subresource_layers& dst_subresource_layers,
                                              const math::uextent3&           extent) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto regions = array<VkImageCopy, 1> {
            VkImageCopy {
                         .srcSubresource = to_vk_subresource_layers(src_subresource_layers),
                         .srcOffset      = { 0, 0, 0 },
                         .dstSubresource = to_vk_subresource_layers(dst_subresource_layers),
                         .dstOffset      = { 0, 0, 0 },
                         .extent         = vk::to_vk(extent),
                         }
        };

        vk::call(handle.table->vkCmdCopyImage,
                 handle.handle,
                 src.native_handle(),
                 vk::to_vk<VkImageLayout>(src_layout),
                 dst.native_handle(),
                 vk::to_vk<VkImageLayout>(dst_layout),
                 as<u32>(regions.size()),
                 stdr::data(regions));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::resolve_image(this const auto&                self,
                                                 view::image                     src,
                                                 view::image                     dst,
                                                 image_layout                    src_layout,
                                                 image_layout                    dst_layout,
                                                 const image_subresource_layers& src_subresource_layers,
                                                 const image_subresource_layers& dst_subresource_layers) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto regions = array<VkImageResolve, 1> {
            VkImageResolve {
                            .srcSubresource = to_vk_subresource_layers(src_subresource_layers),
                            .srcOffset      = { 0, 0, 0 },
                            .dstSubresource = to_vk_subresource_layers(dst_subresource_layers),
                            .dstOffset      = { 0, 0, 0 },
                            .extent         = vk::to_vk(dst.extent()),
                            }
        };

        vk::call(handle.table->vkCmdResolveImage,
                 handle.handle,
                 src.native_handle(),
                 vk::to_vk<VkImageLayout>(src_layout),
                 dst.native_handle(),
                 vk::to_vk<VkImageLayout>(dst_layout),
                 as<u32>(regions.size()),
                 stdr::data(regions));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::blit_image(this const auto&              self,
                                              view::image                   src,
                                              view::image                   dst,
                                              image_layout                  src_layout,
                                              image_layout                  dst_layout,
                                              array_view<const blit_region> regions,
                                              filter                        filter) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto to_offset = [](const math::iextent3& extent) noexcept -> VkOffset3D {
            return VkOffset3D { .x = extent->width, .y = extent->height, .z = extent->depth };
        };

        const auto vk_regions = transform(regions, [&](const blit_region& region) noexcept {
            return VkImageBlit {
                .srcSubresource = to_vk_subresource_layers(region.src),
                .srcOffsets     = { vk::to_vk(region.src_offset.position), to_offset(region.src_offset.extent) },
                .dstSubresource = to_vk_subresource_layers(region.dst),
                .dstOffsets     = { vk::to_vk(region.dst_offset.position), to_offset(region.dst_offset.extent) },
            };
        });

        vk::call(handle.table->vkCmdBlitImage,
                 handle.handle,
                 src.native_handle(),
                 vk::to_vk<VkImageLayout>(src_layout),
                 dst.native_handle(),
                 vk::to_vk<VkImageLayout>(dst_layout),
                 as<u32>(vk_regions.size()),
                 stdr::data(vk_regions),
                 vk::to_vk<VkFilter>(filter));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::transition_image_layout(this const auto&               self,
                                                           view::image                    image,
                                                           image_layout                   src_layout,
                                                           image_layout                   dst_layout,
                                                           const image_subresource_range& subresource_range) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_src_layout = vk::to_vk<VkImageLayout>(src_layout);
        const auto vk_dst_layout = vk::to_vk<VkImageLayout>(dst_layout);

        const auto src_access = OLD_LAYOUT_ACCESS_MAP.find(vk_src_layout);
        EXPECTS(src_access != OLD_LAYOUT_ACCESS_MAP.end());

        const auto dst_access = NEW_LAYOUT_ACCESS_MAP.find(vk_dst_layout);
        EXPECTS(dst_access != NEW_LAYOUT_ACCESS_MAP.end());

        const auto barriers = array<VkImageMemoryBarrier, 1> {
            VkImageMemoryBarrier {
                                  .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                                  .pNext               = nullptr,
                                  .srcAccessMask       = src_access->second.first,
                                  .dstAccessMask       = dst_access->second.first,
                                  .oldLayout           = vk_src_layout,
                                  .newLayout           = vk_dst_layout,
                                  .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                  .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                  .image               = image.native_handle(),
                                  .subresourceRange    = to_vk_subresource_range(subresource_range),
                                  }
        };

        vk::call(handle.table->vkCmdPipelineBarrier,
                 handle.handle,
                 src_access->second.second,
                 dst_access->second.second,
                 0u,
                 0u,
                 nullptr,
                 0u,
                 nullptr,
                 as<u32>(barriers.size()),
                 stdr::data(barriers));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename Command_buffer_range>
    auto command_buffer_interface::execute_sub_command_buffers(this const auto&            self,
                                                               const Command_buffer_range& command_buffers) noexcept -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_command_buffers = transform(command_buffers, [](const auto& cmb) noexcept {
            EXPECTS(cmb.level() == command_buffer_level::secondary);
            return cmb.native_handle();
        });

        vk::call(handle.table->vkCmdExecuteCommands,
                 handle.handle,
                 as<u32>(vk_command_buffers.size()),
                 stdr::data(vk_command_buffers));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::pipeline_barrier(this const auto&                       self,
                                                    pipeline_stage_flag                    src_mask,
                                                    pipeline_stage_flag                    dst_mask,
                                                    dependency_flag                        dependency,
                                                    array_view<const memory_barrier>       memory_barriers,
                                                    array_view<const buffermemory_barrier> buffer_memory_barriers,
                                                    array_view<const imagememory_barrier>  image_memory_barriers) noexcept
      -> void {
        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        const auto vk_memory_barriers = transform(memory_barriers, [](const memory_barrier& barrier) noexcept {
            return VkMemoryBarrier {
                .sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER,
                .pNext         = nullptr,
                .srcAccessMask = vk::to_vk<VkAccessFlags>(barrier.src),
                .dstAccessMask = vk::to_vk<VkAccessFlags>(barrier.dst),
            };
        });

        const auto vk_buffer_barriers = transform(buffer_memory_barriers, [](const buffermemory_barrier& barrier) noexcept {
            return VkBufferMemoryBarrier {
                .sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
                .pNext               = nullptr,
                .srcAccessMask       = vk::to_vk<VkAccessFlags>(barrier.src),
                .dstAccessMask       = vk::to_vk<VkAccessFlags>(barrier.dst),
                .srcQueueFamilyIndex = barrier.src_queue_family_index,
                .dstQueueFamilyIndex = barrier.dst_queue_family_index,
                .buffer              = barrier.buffer.native_handle(),
                .offset              = barrier.offset,
                .size                = barrier.size,
            };
        });

        const auto vk_image_barriers = transform(image_memory_barriers, [](const imagememory_barrier& barrier) noexcept {
            return VkImageMemoryBarrier {
                .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
                .pNext               = nullptr,
                .srcAccessMask       = vk::to_vk<VkAccessFlags>(barrier.src),
                .dstAccessMask       = vk::to_vk<VkAccessFlags>(barrier.dst),
                .oldLayout           = vk::to_vk<VkImageLayout>(barrier.old_layout),
                .newLayout           = vk::to_vk<VkImageLayout>(barrier.new_layout),
                .srcQueueFamilyIndex = barrier.src_queue_family_index,
                .dstQueueFamilyIndex = barrier.dst_queue_family_index,
                .image               = barrier.image.native_handle(),
                .subresourceRange    = to_vk_subresource_range(barrier.range),
            };
        });

        vk::call(handle.table->vkCmdPipelineBarrier,
                 handle.handle,
                 vk::to_vk<VkPipelineStageFlags>(src_mask),
                 vk::to_vk<VkPipelineStageFlags>(dst_mask),
                 vk::to_vk<VkDependencyFlags>(dependency),
                 as<u32>(vk_memory_barriers.size()),
                 stdr::data(vk_memory_barriers),
                 as<u32>(vk_buffer_barriers.size()),
                 stdr::data(vk_buffer_barriers),
                 as<u32>(vk_image_barriers.size()),
                 stdr::data(vk_image_barriers));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer_interface::push_constants(this const auto&            self,
                                                  view::pipeline_layout       pipeline_layout,
                                                  shader_stage_flag           stage,
                                                  array_view<const std::byte> data,
                                                  u32                         offset) noexcept -> void {
        EXPECTS(not stdr::empty(data));

        const auto handle = self.handle();

        EXPECTS(handle.payload.state->status == command_buffer_status::recording);

        vk::call(handle.table->vkCmdPushConstants,
                 handle.handle,
                 pipeline_layout.native_handle(),
                 vk::to_vk<VkShaderStageFlags>(stage),
                 offset,
                 as<u32>(data.size()),
                 stdr::data(data));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto command_buffer::submit(view::queue                           queue,
                                array_view<const view::semaphore>     wait_semaphores,
                                array_view<const pipeline_stage_flag> wait_dst_stages,
                                array_view<const view::semaphore>     signal_semaphores,
                                std::optional<view::fence>            fence) noexcept -> expected<void> {
        const auto handle       = this->handle();
        const auto queue_handle = queue.handle();

        const auto vk_wait_semaphores = transform(wait_semaphores, [](const auto& semaphore) noexcept {
            return semaphore.native_handle();
        });

        const auto vk_wait_dst_stages = transform(wait_dst_stages, [](const auto& stage) static noexcept {
            return vk::to_vk<VkPipelineStageFlags>(stage);
        });

        const auto vk_signal_semaphores = transform(signal_semaphores, [](const auto& semaphore) noexcept {
            return semaphore.native_handle();
        });

        EXPECTS(stdr::size(vk_wait_semaphores) == stdr::size(vk_wait_dst_stages));

        const auto vk_submit_info = VkSubmitInfo {
            .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .pNext                = nullptr,
            .waitSemaphoreCount   = as<u32>(vk_wait_semaphores.size()),
            .pWaitSemaphores      = stdr::data(vk_wait_semaphores),
            .pWaitDstStageMask    = stdr::data(vk_wait_dst_stages),
            .commandBufferCount   = 1u,
            .pCommandBuffers      = &handle.handle,
            .signalSemaphoreCount = as<u32>(vk_signal_semaphores.size()),
            .pSignalSemaphores    = stdr::data(vk_signal_semaphores),
        };

        const auto vk_fence = fence ? fence->native_handle() : VkFence { VK_NULL_HANDLE };

        Try(vk::call_checked(queue_handle.table->vkQueueSubmit, queue_handle.handle, 1u, &vk_submit_info, vk_fence));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto queue_interface::entry(this const auto& self) noexcept -> queue_entry {
        return self.handle().payload.entry;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto queue_interface::wait_idle(this const auto& self) noexcept -> expected<void> {
        const auto handle = self.handle();

        Try(vk::call_checked(handle.table->vkQueueWaitIdle, handle.handle));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto queue_interface::submit(this const auto&              self,
                                 array_view<const submit_info> submit_infos,
                                 std::optional<view::fence>    fence) noexcept -> expected<void> {
        const auto handle = self.handle();

        auto vk_submit_infos = dynarray<VkSubmitInfo> {};
        vk_submit_infos.reserve(submit_infos.size());

        auto vk_wait_semaphores   = dynarray<dynarray<VkSemaphore>> {};
        auto vk_wait_dst_stages   = dynarray<dynarray<VkPipelineStageFlags>> {};
        auto vk_command_buffers   = dynarray<dynarray<VkCommandBuffer>> {};
        auto vk_signal_semaphores = dynarray<dynarray<VkSemaphore>> {};

        vk_wait_semaphores.reserve(submit_infos.size());
        vk_wait_dst_stages.reserve(submit_infos.size());
        vk_command_buffers.reserve(submit_infos.size());
        vk_signal_semaphores.reserve(submit_infos.size());

        for (const auto& info : submit_infos) {
            vk_wait_semaphores.push_back(transform(info.wait_semaphores, [](const auto& semaphore) noexcept {
                return semaphore.native_handle();
            }));

            vk_wait_dst_stages.push_back(transform(info.wait_dst_stages, [](const auto& stage) static noexcept {
                return vk::to_vk<VkPipelineStageFlags>(stage);
            }));

            vk_command_buffers.push_back(transform(info.command_buffers, [](const auto& cmb) noexcept {
                return cmb.native_handle();
            }));

            vk_signal_semaphores.push_back(transform(info.signal_semaphores, [](const auto& semaphore) noexcept {
                return semaphore.native_handle();
            }));

            EXPECTS(stdr::size(vk_wait_semaphores.back()) == stdr::size(vk_wait_dst_stages.back()));

            vk_submit_infos.emplace_back(VkSubmitInfo {
              .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
              .pNext                = nullptr,
              .waitSemaphoreCount   = as<u32>(stdr::size(vk_wait_semaphores.back())),
              .pWaitSemaphores      = stdr::data(vk_wait_semaphores.back()),
              .pWaitDstStageMask    = stdr::data(vk_wait_dst_stages.back()),
              .commandBufferCount   = as<u32>(stdr::size(vk_command_buffers.back())),
              .pCommandBuffers      = stdr::data(vk_command_buffers.back()),
              .signalSemaphoreCount = as<u32>(stdr::size(vk_signal_semaphores.back())),
              .pSignalSemaphores    = stdr::data(vk_signal_semaphores.back()),
            });
        }

        const auto vk_fence = fence ? fence->native_handle() : VkFence { VK_NULL_HANDLE };

        Try(vk::call_checked(handle.table->vkQueueSubmit,
                             handle.handle,
                             as<u32>(vk_submit_infos.size()),
                             stdr::data(vk_submit_infos),
                             vk_fence));
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto queue_interface::submit(this const auto& self, const submit_info& info, std::optional<view::fence> fence) noexcept
      -> expected<void> {
        return self.submit(array_view<const submit_info> { &info, 1u }, fence);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto queue_interface::present(this const auto&                  self,
                                  array_view<const view::swapchain> swapchains,
                                  array_view<const view::semaphore> wait_semaphores,
                                  array_view<const u32>             image_indices) noexcept -> expected<result> {
        EXPECTS(stdr::size(wait_semaphores) >= 1 and stdr::size(image_indices) >= 1);
        EXPECTS(stdr::size(swapchains) == stdr::size(image_indices));

        const auto handle = self.handle();

        const auto vk_swapchains = transform(swapchains, [](const auto& swapchain) noexcept {
            return swapchain.native_handle();
        });
        const auto vk_semaphores = transform(wait_semaphores, [](const auto& semaphore) noexcept {
            return semaphore.native_handle();
        });

        const auto present_info = VkPresentInfoKHR {
            .sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .pNext              = nullptr,
            .waitSemaphoreCount = as<u32>(vk_semaphores.size()),
            .pWaitSemaphores    = stdr::data(vk_semaphores),
            .swapchainCount     = as<u32>(vk_swapchains.size()),
            .pSwapchains        = stdr::data(vk_swapchains),
            .pImageIndices      = stdr::data(image_indices),
            .pResults           = nullptr,
        };

        TryTo(out,
              (vk::call_checked<VkResult, VK_ERROR_OUT_OF_DATE_KHR, VK_SUBOPTIMAL_KHR>(handle.table->vkQueuePresentKHR,
                                                                                       handle.handle,
                                                                                       &present_info)));

        return { as<result>(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const command_buffer& value) noexcept -> view::command_buffer {
        return view::command_buffer { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::command_buffer& value) noexcept -> view::command_buffer {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const command_pool& value) noexcept -> view::command_pool {
        return view::command_pool { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::command_pool& value) noexcept -> view::command_pool {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const queue& value) noexcept -> view::queue {
        return view::queue { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::queue& value) noexcept -> view::queue {
        return value;
    }
} // namespace stormkit::gpu
