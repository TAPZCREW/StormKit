// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

#include <cstddef> // offsetof

import std;

import stormkit;
import gpu_app;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/try_expected.hpp>
#include <stormkit/main/main_macro.hpp>

#ifndef SHADER_DIR
static constexpr auto SHADER_DIR = "../share/stormkit/shaders/";
#endif

#ifndef RESOURCE_DIR
static constexpr auto RESOURCE_DIR = "../share/stormkit/";
#endif

namespace stdc  = std::chrono;
namespace stdr  = std::ranges;
namespace stdfs = std::filesystem;

using clock = stdc::high_resolution_clock;

using namespace std::literals;
using namespace stormkit;
using namespace stormkit::literals;

struct SubmissionResource {
    gpu::fence          in_flight;
    gpu::semaphore      image_available;
    gpu::command_buffer render_cmb;
    gpu::buffer         viewer_buffer;
    gpu::descriptor_set descriptor_set;
};

struct SwapchainImageResource {
    gpu::view::image image;
    gpu::image_view  view;
    gpu::image       depth_image;
    gpu::image_view  depth_view;
    gpu::semaphore   render_finished;
};

struct Vertex {
    math::fvec3 position;
    math::fvec2 uv;

    static constexpr auto attribute_descriptions() noexcept -> std::array<gpu::vertex_input_attribute_description, 2> {
        return std::to_array<gpu::vertex_input_attribute_description>({
          { .location = 0, .binding = 0, .format = gpu::pixel_format::rgb32f, .offset = offsetof(Vertex, position) },
          { .location = 1, .binding = 0, .format = gpu::pixel_format::rg32f,  .offset = offsetof(Vertex, uv)       }
        });
    }

    static constexpr auto binding_description() noexcept -> gpu::vertex_binding_description {
        return { .binding = 0, .stride = sizeof(Vertex), .input_rate = gpu::vertex_input_rate::vertex };
    }
};

struct ViewerData {
    math::fmat4 proj;
    math::fmat4 view;
    math::fmat4 model;

    static constexpr auto layout_binding() noexcept -> gpu::descriptor_set_layout_binding {
        return { .binding          = 0,
                 .type             = gpu::descriptor_type::uniform_buffer,
                 .stages           = gpu::shader_stage_flag::vertex,
                 .descriptor_count = 1 };
    }
};

namespace {
    const auto shader_path  = stdfs::path { SHADER_DIR } / "textured_cube.spv";
    const auto texture_path = stdfs::path { RESOURCE_DIR } / "textures/cube.png";

    constexpr auto vertices = std::array<Vertex, 36> {
        Vertex { { -1.f, -1.f, -1.f }, { 2.f / 3.f, 3.f / 4.f } }, // -X side
        { { -1.f, -1.f, 1.f },  { 1.f / 3.f, 3.f / 4.f } },
        { { -1.f, 1.f, 1.f },   { 1.f / 3.f, 1.f }       },
        { { -1.f, 1.f, 1.f },   { 1.f / 3.f, 1.f }       },
        { { -1.f, 1.f, -1.f },  { 2.f / 3.f, 1.f }       },
        { { -1.f, -1.f, -1.f }, { 2.f / 3.f, 3.f / 4.f } },

        { { -1.f, -1.f, -1.f }, { 1.f / 3.f, 2.f / 4.f } }, // -Z side
        { { 1.f, 1.f, -1.f },   { 0.f, 1.f / 4.f }       },
        { { 1.f, -1.f, -1.f },  { 0.f, 2.f / 4.f }       },
        { { -1.f, -1.f, -1.f }, { 1.f / 3.f, 2.f / 4.f } },
        { { -1.f, 1.f, -1.f },  { 1.f / 3.f, 1.f / 4.f } },
        { { 1.f, 1.f, -1.f },   { 0.f, 1.f / 4.f }       },

        { { -1.f, -1.f, -1.f }, { 2.f / 3.f, 2.f / 4.f } }, // -Y side
        { { 1.f, -1.f, -1.f },  { 2.f / 3.f, 3.f / 4.f } },
        { { 1.f, -1.f, 1.f },   { 1.f / 3.f, 3.f / 4.f } },
        { { -1.f, -1.f, -1.f }, { 2.f / 3.f, 2.f / 4.f } },
        { { 1.f, -1.f, 1.f },   { 1.f / 3.f, 3.f / 4.f } },
        { { -1.f, -1.f, 1.f },  { 1.f / 3.f, 2.f / 4.f } },

        { { -1.f, 1.f, -1.f },  { 2.f / 3.f, 0.f }       }, // +Y side
        { { -1.f, 1.f, 1.f },   { 1.f / 3.f, 0.f }       },
        { { 1.f, 1.f, 1.f },    { 1.f / 3.f, 1.f / 4.f } },
        { { -1.f, 1.f, -1.f },  { 2.f / 3.f, 0.f }       },
        { { 1.f, 1.f, 1.f },    { 1.f / 3.f, 1.f / 4.f } },
        { { 1.f, 1.f, -1.f },   { 2.f / 3.f, 1.f / 4.f } },

        { { 1.f, 1.f, -1.f },   { 2.f / 3.f, 1.f / 4.f } }, // +X side
        { { 1.f, 1.f, 1.f },    { 1.f / 3.f, 1.f / 4.f } },
        { { 1.f, -1.f, 1.f },   { 1.f / 3.f, 2.f / 4.f } },
        { { 1.f, -1.f, 1.f },   { 1.f / 3.f, 2.f / 4.f } },
        { { 1.f, -1.f, -1.f },  { 2.f / 3.f, 2.f / 4.f } },
        { { 1.f, 1.f, -1.f },   { 2.f / 3.f, 1.f / 4.f } },

        { { -1.f, 1.f, 1.f },   { 2.f / 3.f, 1.f / 4.f } }, // +Z side
        { { -1.f, -1.f, 1.f },  { 2.f / 3.f, 2.f / 4.f } },
        { { 1.f, 1.f, 1.f },    { 1.f, 1.f / 4.f }       },
        { { -1.f, -1.f, 1.f },  { 2.f / 3.f, 2.f / 4.f } },
        { { 1.f, -1.f, 1.f },   { 1.f, 2.f / 4.f }       },
        { { 1.f, 1.f, 1.f },    { 1.f, 1.f / 4.f }       },
    };

    constexpr auto vertices_size   = sizeof(Vertex) * vertices.size();
    constexpr auto buffering_count = 2_u32;

    constexpr auto pool_sizes = std::to_array<gpu::descriptor_pool_size>({
      gpu::descriptor_pool_size { .type = gpu::descriptor_type::uniform_buffer,         .descriptor_count = buffering_count },
      gpu::descriptor_pool_size { .type = gpu::descriptor_type::combined_image_sampler, .descriptor_count = buffering_count },
    });

    constexpr auto layout_bindings = std::to_array<gpu::descriptor_set_layout_binding>({
      ViewerData::layout_binding(),
      gpu::descriptor_set_layout_binding {
                                          .binding          = 1,
                                          .type             = gpu::descriptor_type::combined_image_sampler,
                                          .stages           = gpu::shader_stage_flag::fragment,
                                          .descriptor_count = 1 },
    });

    constexpr auto offsets = std::array<u64, 1> { 0_u64 };
    constexpr auto
      PIPELINE_FLAGS = std::to_array<gpu::pipeline_stage_flag>({ gpu::pipeline_stage_flag::color_attachment_output });
} // namespace

class Application: public base::Application {
  public:
    auto init_example() {
        TryInAssert(m_descriptor_pool,
                    gpu::descriptor_pool::create(*m_device, pool_sizes, buffering_count * 2),
                    "Failed to create descriptor pool!");

        // load shaders
        TryInAssert(m_vertex_shader,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::vertex),
                    std::format("Failed to load vertex shader {}!", shader_path.string()));

        TryInAssert(m_fragment_shader,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::fragment),
                    std::format("Failed to load fragment shader {}!", shader_path.string()));

        TryInAssert(m_descriptor_set_layout,
                    gpu::descriptor_set_layout::create(*m_device, layout_bindings),
                    "Failed to create descriptor set layout!");

        TryInAssert(m_pipeline_layout,
                    gpu::pipeline_layout::create(*m_device,
                                                 gpu::raster_pipeline_layout {
                                                   .descriptor_set_layouts = dynarray<
                                                     gpu::view::descriptor_set_layout> { view_of(*m_descriptor_set_layout) } }),
                    "Failed to create pipeline layout!");

        // pick a supported depth format
        const auto depth_format = [this] {
            const auto candidates = std::to_array<gpu::pixel_format>({ gpu::pixel_format::depth32f,
                                                                       gpu::pixel_format::depth32f_stencil8u,
                                                                       gpu::pixel_format::depth24_unorm_stencil8u });

            for (const auto& format : candidates) {
                const auto properties = m_physical_device->format_properties(format);

                if (has_flag_bit(properties.optimal_tiling_features, gpu::format_feature_flag::depth_stencil_attachment))
                    return format;
            }

            ensures(false, "No supported depth format found!");
            std::unreachable();
        }();

        auto depth_aspect_flag = gpu::image_aspect_flag::depth;
        if (gpu::is_depth_stencil_format(depth_format)) depth_aspect_flag |= gpu::image_aspect_flag::stencil;

        // initialize render pipeline
        const auto swapchain_extent = m_swapchain->extent();
        const auto window_viewport  = gpu::viewport {
            .position = { 0.f, 0.f },
            .extent   = as<math::fextent2>(swapchain_extent),
            .depth    = { 0.f, 1.f },
        };
        const auto scissor = gpu::scissor {
            .offset = { 0, 0 },
            .extent = swapchain_extent,
        };

        const auto state = gpu::raster_pipeline_state {
            .input_assembly_state = { .topology = gpu::primitive_topology::triangle_list, },
            .viewport_state       = { .viewports = { window_viewport },
                                      .scissors  = { scissor }, },
            .rasterization_state  = { .cull_mode    = gpu::cull_mode_flag::back,
                                      .front_face   = gpu::front_face::counter_clockwise, },
            .color_blend_state
            = { .attachments = { { .blend_enable           = true,
                                   .src_color_blend_factor = gpu::blend_factor::src_alpha,
                                   .dst_color_blend_factor = gpu::blend_factor::one_minus_src_alpha,
                                   .src_alpha_blend_factor = gpu::blend_factor::src_alpha,
                                   .dst_alpha_blend_factor = gpu::blend_factor::one_minus_src_alpha,
                                   .alpha_blend_operation  = gpu::blend_operation::add, }, }, },
            .dynamic_state
            = dynarray<gpu::dynamic_state> { gpu::dynamic_state::viewport, gpu::dynamic_state::scissor },
            .shader_state = dynarray<gpu::view::shader> { view_of(*m_vertex_shader), view_of(*m_fragment_shader) },
            .vertex_input_state = {
                .binding_descriptions = dynarray<gpu::vertex_binding_description> { Vertex::binding_description() },
                .input_attribute_descriptions
                = dynarray<gpu::vertex_input_attribute_description> { std::from_range, Vertex::attribute_descriptions() },
            },
            .depth_stencil_state = { .depth_test_enable  = true,
                                      .depth_write_enable = true },
        };

        const auto pipeline_rendering_info = gpu::raster_pipeline_rendering_info {
            .color_attachment_formats = { m_swapchain->format() },
            .depth_attachment_format  = depth_format,
        };

        TryInAssert(m_pipeline,
                    gpu::pipeline::create(*m_device,
                                          gpu::pipeline::rasterization_create_info { .state          = state,
                                                                                     .layout         = *m_pipeline_layout,
                                                                                     .rendering_info = pipeline_rendering_info }),
                    "Failed to create raster pipeline!");

        // load texture
        auto texture_data = image::image {};
        TryAssert(texture_data.load_from_file(texture_path),
                  std::format("Failed to load texture file {}!", texture_path.string()));

        TryInAssert(m_texture,
                    gpu::image::create(*m_device,
                                       { .extent     = texture_data.extent(),
                                         .format     = gpu::pixel_format::rgba8_unorm,
                                         .usages     = gpu::image_usage_flag::sampled | gpu::image_usage_flag::transfer_dst,
                                         .properties = gpu::memory_property_flag::device_local }),
                    "Failed to allocate texture!");

        {
            TryToAssert(cpy_fence, gpu::fence::create(*m_device), "Failed to create copy texture buffer fence!");
            TryToAssert(staging_buffer,
                        gpu::buffer::create(*m_device,
                                            { .usages = gpu::buffer_usage_flag::transfer_src, .size = texture_data.size() }),
                        "Failed to allocate gpu texture staging buffer!");
            TryAssert(staging_buffer.upload(texture_data.data()), "Failed to upload texture data to staging buffer!");

            TryToAssert(copy_cmb, m_command_pool->create_command_buffer(), "Failed to allocate copy texture buffer");
            TryAssert(copy_cmb.record([&](auto cmb) noexcept {
                const auto copies = std::array<gpu::buffer_image_copy, 1> {
                    gpu::buffer_image_copy {
                                            .buffer_offset       = 0,
                                            .buffer_row_length   = 0,
                                            .buffer_image_height = 0,
                                            .subresource_layers  = {},
                                            .offset              = {},
                                            .extent              = texture_data.extent() }
                };

                cmb.begin_debug_region("Upload texture data");
                cmb.transition_image_layout(*m_texture, gpu::image_layout::undefined, gpu::image_layout::transfer_dst_optimal);
                cmb.copy_buffer_to_image(staging_buffer, *m_texture, copies);
                cmb.end_debug_region();
                cmb.begin_debug_region("Transition texture data");
                cmb.transition_image_layout(*m_texture,
                                            gpu::image_layout::transfer_dst_optimal,
                                            gpu::image_layout::shader_read_only_optimal);
                cmb.end_debug_region();
            }),
                      "Failed to record texture upload and transition cmb!");

            TryAssert(copy_cmb.submit(*m_raster_queue, {}, {}, {}, cpy_fence), "Failed to submit texture upload command buffer!");

            TryAssert(cpy_fence.wait(), "Failed to wait for the texture upload!");
        }

        TryInAssert(m_texture_view,
                    gpu::image_view::create(*m_device, { .image = *m_texture }),
                    "Failed to create texture view!");
        TryInAssert(m_sampler, gpu::sampler::create(*m_device, {}), "Failed to create sampler!");

        m_submission_resources = dynarray<SubmissionResource> {};
        m_submission_resources.reserve(buffering_count);

        for (auto _ : range(buffering_count)) {
            TryToAssert(in_flight, gpu::fence::create_signaled(*m_device), "Failed to create swapchain image!");
            TryToAssert(image_available, gpu::semaphore::create(*m_device), "Failed to create present image!");
            TryToAssert(render_cmb, m_command_pool->create_command_buffer(), "Failed to create buffers!");
            TryToAssert(viewer_buffer,
                        gpu::buffer::create(*m_device,
                                            {
                                              .usages              = gpu::buffer_usage_flag::uniform,
                                              .size                = sizeof(ViewerData),
                                              .persistently_mapped = true,
                                            }),
                        "Failed to allocate gpu viewer buffer!");
            TryToAssert(descriptor_set,
                        gpu::descriptor_set::create(*m_descriptor_pool, *m_descriptor_set_layout),
                        "Failed to create descriptor set!");
            m_submission_resources.push_back({ .in_flight       = std::move(in_flight),
                                               .image_available = std::move(image_available),
                                               .render_cmb      = std::move(render_cmb),
                                               .viewer_buffer   = std::move(viewer_buffer),
                                               .descriptor_set  = std::move(descriptor_set) });

            auto&      res  = m_submission_resources.back();
            const auto sets = std::array<gpu::descriptor, 2> {
                gpu::buffer_descriptor {
                                        .binding = 0,
                                        .buffer  = view_of(res.viewer_buffer),
                                        .range   = as<u32>(sizeof(ViewerData)),
                                        .offset  = 0                      },
                gpu::image_descriptor {
                                        .binding    = 1,
                                        .layout     = gpu::image_layout::shader_read_only_optimal,
                                        .image_view = view_of(*m_texture_view),
                                        .sampler    = view_of(*m_sampler) },
            };
            res.descriptor_set.update(sets);
        }

        const auto& images = m_swapchain->images();

        const auto image_count = stdr::size(images);
        TryToAssert(transition_cmbs,
                    m_command_pool->create_command_buffers(image_count),
                    "Failed to create transition command buffers!");

        m_image_resources = dynarray<SwapchainImageResource> {};
        m_image_resources.reserve(image_count);

        auto image_index = 0u;
        for (const auto& swap_image : images) {
            TryToAssert(view,
                        gpu::image_view::create(*m_device, { .image = swap_image }),
                        "Failed to create swapchain image view!");
            TryToAssert(depth_image,
                        gpu::image::create(*m_device,
                                           { .extent     = swap_image.extent(),
                                             .format     = depth_format,
                                             .usages     = gpu::image_usage_flag::depth_stencil_attachment,
                                             .properties = gpu::memory_property_flag::device_local }),
                        "Failed to create depth image!");

            TryToAssert(depth_view,
                        gpu::image_view::
                          create(*m_device,
                                 { .image             = depth_image,
                                   .subresource_range = gpu::image_subresource_range { .aspect_mask = depth_aspect_flag } }),
                        "Failed to create depth image view!");

            TryToAssert(render_finished, gpu::semaphore::create(*m_device), "Failed to create render semaphore!");
            m_image_resources.push_back({ .image           = swap_image,
                                          .view            = std::move(view),
                                          .depth_image     = std::move(depth_image),
                                          .depth_view      = std::move(depth_view),
                                          .render_finished = std::move(render_finished) });

            const auto& resources = m_image_resources.back();

            auto& transition_cmb = transition_cmbs[image_index];
            TryAssert(transition_cmb.record([&](auto cmb) noexcept {
                cmb.begin_debug_region(std::format("Transition image {}", image_index));
                cmb.transition_image_layout(swap_image, gpu::image_layout::undefined, gpu::image_layout::present_src);
                cmb.end_debug_region();
                cmb.begin_debug_region(std::format("Transition depth image {}", image_index));
                cmb.transition_image_layout(resources.depth_image,
                                            gpu::image_layout::undefined,
                                            gpu::image_layout::attachment_optimal,
                                            gpu::image_subresource_range { .aspect_mask = depth_aspect_flag });
                cmb.end_debug_region();
            }),
                      std::format("Failed to record transition cmb {}!", image_index));

            ++image_index;
        }

        TryToAssert(fence, gpu::fence::create(*m_device), "Failed to create transition fence!");

        auto cmbs = dynarray<gpu::view::command_buffer> {};
        cmbs.reserve(image_count);
        for (auto& cmb : transition_cmbs) cmbs.push_back(view_of(cmb));

        TryAssert(m_raster_queue->submit(gpu::submit_info { .command_buffers = cmbs }, fence),
                  "Failed to submit texture transition command buffers!");

        // setup vertex buffer
        TryInAssert(m_vertex_buffer,
                    gpu::buffer::create(*m_device,
                                        { .usages     = gpu::buffer_usage_flag::vertex | gpu::buffer_usage_flag::transfer_dst,
                                          .size       = vertices_size,
                                          .properties = gpu::memory_property_flag::device_local }),
                    "Failed to allocate gpu vertex buffer!");

        {
            TryToAssert(staging_buffer,
                        gpu::buffer::create(*m_device, { .usages = gpu::buffer_usage_flag::transfer_src, .size = vertices_size }),
                        "Failed to allocate gpu vertex staging buffer!");

            const auto vertex_bytes = std::as_bytes(std::span<const Vertex> { vertices.data(), vertices.size() });
            TryAssert(staging_buffer.upload(vertex_bytes), "Failed to upload vertex data to staging buffer!");

            TryToAssert(cpy_fence, gpu::fence::create(*m_device), "Failed to create copy vertex buffer fence!");

            TryToAssert(copy_cmb, m_command_pool->create_command_buffer(), "Failed to allocate copy vertex buffer");
            TryAssert(copy_cmb.begin(), "Failed to begin vertices upload command buffer");

            copy_cmb.begin_debug_region("Upload vertex data to vertex buffer");
            copy_cmb.copy_buffer(staging_buffer, *m_vertex_buffer, vertices_size);
            copy_cmb.end_debug_region();

            TryAssert(copy_cmb.end(), "Failed to end vertices upload command buffer");
            TryAssert(copy_cmb.submit(*m_raster_queue, {}, {}, {}, cpy_fence),
                      "Failed to submit vertices upload command buffer!");
            TryAssert(cpy_fence.wait(), "Failed to wait for the vertex upload!");
        }

        TryAssert(fence.wait(), "Failed to wait for the transition command buffers!");
    }

    auto run_example() {
        log_module.flush();

        const auto current_time = clock::now();

        const auto swapchain_extent = m_swapchain->extent();
        const auto aspect_ratio     = as<f32>(swapchain_extent->width) / as<f32>(swapchain_extent->height);

        auto viewer_data = ViewerData {
            .proj  = math::perspective(math::radians(45.f), aspect_ratio, 0.1f, 100.f),
            .view  = math::look_at(math::fvec3 { 0.f, 3.f, 5.f }, { 0.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }),
            .model = math::fmat4::identity(),
        };

        // get next swapchain image
        auto& submission_resource = m_submission_resources[m_current_frame];

        const auto& wait      = submission_resource.image_available;
        auto&       in_flight = submission_resource.in_flight;

        TryAssert(in_flight.wait(), "Failed to wait in_flight fence!");
        TryAssert(in_flight.reset(), "Failed to reset in_flight fence!");

        TryToAssert(next_image, m_swapchain->acquire_next_image(100ms, wait), "Failed to acquire next swapchain image!");
        const auto image_index = next_image.id;

        const auto& swapchain_image_resource = m_image_resources[image_index];
        const auto& signal                   = swapchain_image_resource.render_finished;

        // update viewer data and upload
        const auto time   = stdc::duration_cast<fsecond>(current_time - m_start_time).count();
        viewer_data.model = math::transpose(math::rotate(math::fmat4::identity(),
                                                         math::radians(90.f) * time,
                                                         math::fvec3 { 0.f, 1.f, 0.f }));

        auto& viewer_buffer = submission_resource.viewer_buffer;
        TryAssert(viewer_buffer.upload(viewer_data), "Failed to upload viewer data to gpu!");

        const auto swapchain_iextent = as<math::iextent2>(swapchain_extent);
        const auto frame_viewport    = gpu::viewport {
            .position = { 0.f, 0.f },
            .extent   = as<math::fextent2>(swapchain_extent),
            .depth    = { 0.f, 1.f },
        };
        const auto frame_scissor = gpu::scissor {
            .offset = { 0, 0 },
            .extent = swapchain_extent,
        };
        const auto rendering_info = gpu::rendering_info {
            .render_area       = math::irect { 0, 0, swapchain_iextent->width, swapchain_iextent->height },
            .color_attachments = { { .image_view  = swapchain_image_resource.view,
                                     .layout      = gpu::image_layout::attachment_optimal,
                                     .clear_value = gpu::clear_color { .color = colors::silver<f32> } } },
            .depth_attachment  = gpu::rendering_info::attachment { .image_view  = swapchain_image_resource.depth_view,
                                              .layout      = gpu::image_layout::attachment_optimal,
                                              .clear_value = gpu::clear_depth_stencil {} }
        };

        // render in it
        auto&       render_cmb     = submission_resource.render_cmb;
        const auto& descriptor_set = submission_resource.descriptor_set;

        TryAssert(render_cmb.reset(), std::format("Failed to reset render cmb {}!", image_index));
        TryAssert(render_cmb.record([&](auto cmb) noexcept {
            const auto image = swapchain_image_resource.image;

            cmb.transition_image_layout(image, gpu::image_layout::present_src, gpu::image_layout::attachment_optimal);
            cmb.begin_debug_region("Render cube");
            cmb.begin_rendering(rendering_info);
            cmb.bind_pipeline(*m_pipeline);
            cmb.set_viewport(0, std::array<gpu::viewport, 1> { frame_viewport });
            cmb.set_scissor(0, std::array<gpu::scissor, 1> { frame_scissor });
            cmb.bind_vertex_buffers(std::array<gpu::view::buffer, 1> { view_of(*m_vertex_buffer) }, offsets);
            cmb.bind_descriptor_sets(*m_pipeline,
                                     *m_pipeline_layout,
                                     std::array<gpu::view::descriptor_set, 1> { view_of(descriptor_set) },
                                     {});
            cmb.draw(as<u32>(vertices.size()));
            cmb.end_rendering();
            cmb.end_debug_region();
            cmb.transition_image_layout(image, gpu::image_layout::attachment_optimal, gpu::image_layout::present_src);
        }),
                  std::format("Failed to record render cmb {}!", image_index));

        TryAssert(render_cmb.submit(*m_raster_queue,
                                    std::array<gpu::view::semaphore, 1> { view_of(wait) },
                                    PIPELINE_FLAGS,
                                    std::array<gpu::view::semaphore, 1> { view_of(signal) },
                                    in_flight),
                  "Failed to submit render command buffer!");

        // present it
        TryAssert(m_raster_queue->present(std::array<gpu::view::swapchain, 1> { view_of(*m_swapchain) },
                                          std::array<gpu::view::semaphore, 1> { view_of(signal) },
                                          std::array<u32, 1> { image_index }),
                  "Failed to present swapchain image!");

        if (++m_current_frame >= buffering_count) m_current_frame = 0;
    }

    constexpr auto example_name() const noexcept -> string_view { return "Textured Cube"; }

  private:
    defer_init<gpu::descriptor_pool> m_descriptor_pool;

    defer_init<gpu::shader>                m_vertex_shader;
    defer_init<gpu::shader>                m_fragment_shader;
    defer_init<gpu::descriptor_set_layout> m_descriptor_set_layout;
    defer_init<gpu::pipeline_layout>       m_pipeline_layout;
    defer_init<gpu::pipeline>              m_pipeline;
    defer_init<gpu::image>                 m_texture;
    defer_init<gpu::image_view>            m_texture_view;
    defer_init<gpu::sampler>               m_sampler;
    dynarray<SubmissionResource>           m_submission_resources;
    dynarray<SwapchainImageResource>       m_image_resources;
    defer_init<gpu::buffer>                m_vertex_buffer;
    usize                                  m_current_frame = usize { 0u };
    decltype(clock::now())                 m_start_time    = clock::now();
};

auto main(array_view<const string_view> args) -> int {
    auto app = Application {};
    app.run(args);
    return 0;
}
