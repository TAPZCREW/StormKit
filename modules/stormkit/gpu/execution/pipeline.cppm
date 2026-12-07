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

export module stormkit.gpu.execution:pipeline;

import std;

import stormkit.core;
import stormkit.gpu.core;
import stormkit.gpu.resource;

import :descriptors;

namespace stdr = std::ranges;

namespace cmeta    = stormkit::core::meta;
namespace cmonadic = stormkit::core::monadic;

namespace stormkit::gpu {
    export {
        struct vertex_binding_description {
            u32               binding    = 0u;
            u32               stride     = 0u;
            vertex_input_rate input_rate = vertex_input_rate::vertex;
        };

        struct vertex_input_attribute_description {
            u32          location = 0u;
            u32          binding  = 0u;
            pixel_format format   = pixel_format::undefined;
            u32          offset   = 0u;
        };

        struct raster_pipeline_vertex_input_state {
            dynarray<vertex_binding_description>         binding_descriptions {};
            dynarray<vertex_input_attribute_description> input_attribute_descriptions {};
        };

        struct raster_pipeline_input_assembly_state {
            primitive_topology topology                 = primitive_topology::triangle_list;
            bool               primitive_restart_enable = false;
        };

        struct raster_pipeline_viewport_state {
            dynarray<viewport> viewports {};
            dynarray<scissor>  scissors {};
        };

        struct raster_pipeline_rasterization_state {
            bool           depth_clamp_enable         = false;
            bool           rasterizer_discard_enable  = false;
            polygon_mode   polygon_mode               = polygon_mode::fill;
            f32            line_width                 = 1.f;
            cull_mode_flag cull_mode                  = cull_mode_flag::back;
            front_face     front_face                 = front_face::counter_clockwise;
            bool           depth_bias_enable          = false;
            f32            depth_bias_constant_factor = 0.f;
            f32            depth_bias_clamp           = 0.f;
            f32            depth_bias_slope_factor    = 0.f;
        };

        struct raster_pipeline_multisample_state {
            bool              sample_shading_enable = false;
            sample_count_flag rasterization_samples = sample_count_flag::c1;
            f32               min_sample_shading    = 0.f;
        };

        struct raster_pipeline_color_blend_attachment_state {
            color_component_flag color_write_mask = color_component_flag::rgba;
            bool                 blend_enable     = false;

            blend_factor    src_color_blend_factor = blend_factor::one;
            blend_factor    dst_color_blend_factor = blend_factor::zero;
            blend_operation color_blend_operation  = blend_operation::add;

            blend_factor    src_alpha_blend_factor = blend_factor::one;
            blend_factor    dst_alpha_blend_factor = blend_factor::zero;
            blend_operation alpha_blend_operation  = blend_operation::subtract;
        };

        struct raster_pipeline_color_blend_state {
            bool                                                   logic_operation_enable = false;
            logic_operation                                        logic_operation        = logic_operation::copy;
            dynarray<raster_pipeline_color_blend_attachment_state> attachments {};
            array<f32, 4>                                          blend_constants = { 0.f, 0.f, 0.f, 0.f };
        };

        using raster_pipeline_dynamic_state = dynarray<dynamic_state>;
        using raster_pipeline_shader_state  = dynarray<view::shader>;

        struct raster_pipeline_depth_stencil_state {
            bool              depth_test_enable        = false;
            bool              depth_write_enable       = false;
            compare_operation depth_compare_op         = compare_operation::less;
            bool              depth_bounds_test_enable = false;
            f32               min_depth_bounds         = 0.f;
            f32               max_depth_bounds         = 1.f;
        };

        struct raster_pipeline_rendering_info {
            u32                         view_mask = 0u;
            dynarray<pixel_format>      color_attachment_formats {};
            std::optional<pixel_format> depth_attachment_format   = std::nullopt;
            std::optional<pixel_format> stencil_attachment_format = std::nullopt;
        };

        struct raster_pipeline_layout {
            dynarray<view::descriptor_set_layout> descriptor_set_layouts {};
            dynarray<push_constant_range>         push_constant_ranges {};
        };

        struct raster_pipeline_state {
            raster_pipeline_input_assembly_state input_assembly_state = {};
            raster_pipeline_viewport_state       viewport_state       = {};
            raster_pipeline_rasterization_state  rasterization_state  = {};
            raster_pipeline_multisample_state    multisample_state    = {};
            raster_pipeline_color_blend_state    color_blend_state    = {};
            raster_pipeline_dynamic_state        dynamic_state        = {};
            raster_pipeline_shader_state         shader_state         = {};
            raster_pipeline_vertex_input_state   vertex_input_state   = {};
            raster_pipeline_depth_stencil_state  depth_stencil_state  = {};
        };

        enum class pipeline_type {
            raster,
            compute,
            raytracing,
        };

        struct pipeline_payload final {
            pipeline_type                type  = pipeline_type::raster;
            const raster_pipeline_state* state = nullptr;
        };

        struct pipeline_layout_payload final {
            const raster_pipeline_layout* layout = nullptr;
        };

        using pipeline_handle        = payload_device_handle<VkPipeline, pipeline_payload>;
        using pipeline_layout_handle = payload_device_handle<VkPipelineLayout, pipeline_layout_payload>;
        using pipeline_cache_handle  = device_handle<VkPipelineCache>;

        struct pipeline_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto type(this const auto& self) noexcept -> pipeline_type;

            [[nodiscard]]
            auto raster_state(this const auto& self) noexcept -> raster_pipeline_state;
        };

        struct pipeline_layout_interface: gpu_object_interface {
            [[nodiscard]]
            auto raster_layout(this const auto& self) noexcept -> raster_pipeline_layout;
        };

        struct pipeline_cache_interface: gpu_object_interface {};

        inline constexpr auto destroy_pipeline = +[](const pipeline_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyPipeline(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_pipeline_layout = +[](const pipeline_layout_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyPipelineLayout(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_pipeline_cache = +[](const pipeline_cache_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyPipelineCache(handle.device, handle.handle, nullptr);
        };

        using pipeline_trait = gpu_object_trait<pipeline_handle, destroy_pipeline, pipeline_interface>;

        using pipeline_layout_trait = gpu_object_trait<pipeline_layout_handle,
                                                       destroy_pipeline_layout,
                                                       pipeline_layout_interface>;

        using pipeline_cache_trait = gpu_object_trait<pipeline_cache_handle, destroy_pipeline_cache, pipeline_cache_interface>;

        namespace view {
            using pipeline        = core::view<pipeline_trait>;
            using pipeline_layout = core::view<pipeline_layout_trait>;
            using pipeline_cache  = core::view<pipeline_cache_trait>;
        } // namespace view

        class STORMKIT_GPU_API pipeline: public owned<pipeline_trait> {
          public:
            struct rasterization_create_info {
                const raster_pipeline_state&        state;
                view::pipeline_layout               layout;
                raster_pipeline_rendering_info      rendering_info = {};
                std::optional<view::pipeline_cache> cache          = std::nullopt;
            };

            [[nodiscard]]
            static auto create(view::device device, const rasterization_create_info& info) noexcept -> expected<pipeline>;

            [[nodiscard]]
            static auto allocate(view::device device, const rasterization_create_info& info) noexcept
              -> expected<heap_ptr<pipeline>>;

          private:
            struct creation_result {
                pipeline_handle                 handle;
                heap_ptr<raster_pipeline_state> state;
            };

            static auto do_create(view::device device, const rasterization_create_info& info) noexcept
              -> expected<creation_result>;

            pipeline(pipeline_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<raster_pipeline_state> m_state;
        };

        class STORMKIT_GPU_API pipeline_layout: public owned<pipeline_layout_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, const raster_pipeline_layout& layout) noexcept -> expected<pipeline_layout>;

            [[nodiscard]]
            static auto allocate(view::device device, const raster_pipeline_layout& layout) noexcept
              -> expected<heap_ptr<pipeline_layout>>;

          private:
            struct creation_result {
                pipeline_layout_handle           handle;
                heap_ptr<raster_pipeline_layout> layout;
            };

            static auto do_create(view::device device, const raster_pipeline_layout& layout) noexcept
              -> expected<creation_result>;

            pipeline_layout(pipeline_layout_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<raster_pipeline_layout> m_layout;
        };

        class STORMKIT_GPU_API pipeline_cache: public owned<pipeline_cache_trait> {
          public:
            [[nodiscard]]
            static auto create_from_file(view::device                 device,
                                         view::physical_device        physical_device,
                                         const std::filesystem::path& filepath) noexcept -> expected<pipeline_cache>;

            [[nodiscard]]
            static auto allocate_from_file(view::device                 device,
                                           view::physical_device        physical_device,
                                           const std::filesystem::path& filepath) noexcept -> expected<heap_ptr<pipeline_cache>>;

            auto save_cache() noexcept -> expected<void>;

            [[nodiscard]]
            auto path() const noexcept -> const std::filesystem::path&;

          private:
            static auto do_create(view::device                 device,
                                  view::physical_device        physical_device,
                                  const std::filesystem::path& filepath) noexcept -> expected<pipeline_cache_handle>;

            pipeline_cache(pipeline_cache_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            std::filesystem::path m_path;
            physical_device_info  m_device_info;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline& value) noexcept -> view::pipeline;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline& value) noexcept -> view::pipeline;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline_layout& value) noexcept -> view::pipeline_layout;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline_layout& value) noexcept -> view::pipeline_layout;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline_cache& value) noexcept -> view::pipeline_cache;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline_cache& value) noexcept -> view::pipeline_cache;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto pipeline_interface::type(this const auto& self) noexcept -> pipeline_type {
        return self.handle().payload.type;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto pipeline_interface::raster_state(this const auto& self) noexcept -> raster_pipeline_state {
        return *self.handle().payload.state;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto pipeline_layout_interface::raster_layout(this const auto& self) noexcept -> raster_pipeline_layout {
        return *self.handle().payload.layout;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline& value) noexcept -> view::pipeline {
        return view::pipeline { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline& value) noexcept -> view::pipeline {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline_layout& value) noexcept -> view::pipeline_layout {
        return view::pipeline_layout { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline_layout& value) noexcept -> view::pipeline_layout {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const pipeline_cache& value) noexcept -> view::pipeline_cache {
        return view::pipeline_cache { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::pipeline_cache& value) noexcept -> view::pipeline_cache {
        return value;
    }
} // namespace stormkit::gpu
