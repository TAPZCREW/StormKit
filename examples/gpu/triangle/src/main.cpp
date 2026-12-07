// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit;
import gpu_app;

#include <stormkit/core/try_expected.hpp>
#include <stormkit/main/main_macro.hpp>

#ifndef SHADER_DIR
static constexpr auto SHADER_DIR = "../share/stormkit/shaders/";
#endif

namespace stdr  = std::ranges;
namespace stdfs = std::filesystem;

using namespace std::literals;
using namespace stormkit;
using namespace stormkit::literals;

struct SubmissionResource {
    gpu::fence          in_flight;
    gpu::semaphore      image_available;
    gpu::command_buffer render_cmb;
};

struct SwapchainImageResource {
    gpu::view::image image;
    gpu::image_view  view;
    gpu::semaphore   render_finished;
};

namespace {
    constexpr auto buffering_count = 2_u32;
    const auto     shader_path     = stdfs::path { SHADER_DIR } / "triangle.spv";
} // namespace

class Application: public base::Application {
  public:
    auto init_example() {
        // load shaders
        TryInAssert(m_vertex_shader,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::vertex),
                    std::format("Failed to load vertex shader {}!", shader_path.string()));

        TryInAssert(m_fragment_shader,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::fragment),
                    std::format("Failed to load fragment shader {}!", shader_path.string()));

        TryInAssert(m_pipeline_layout,
                    gpu::pipeline_layout::create(*m_device, gpu::raster_pipeline_layout {}),
                    "Failed to create pipeline layout!");

        const auto swapchain_extent = m_swapchain->extent();

        // initialize render pipeline
        const auto window_viewport = gpu::viewport {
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
            .color_blend_state
            = { .attachments = { { .blend_enable           = true,
                                   .src_color_blend_factor = gpu::blend_factor::src_alpha,
                                   .dst_color_blend_factor = gpu::blend_factor::one_minus_src_alpha,
                                   .src_alpha_blend_factor = gpu::blend_factor::src_alpha,
                                   .dst_alpha_blend_factor = gpu::blend_factor::one_minus_src_alpha,
                                   .alpha_blend_operation  = gpu::blend_operation::add, }, }, },
            .shader_state = dynarray<gpu::view::shader> { view_of(*m_vertex_shader), view_of(*m_fragment_shader) },
        };

        const auto rendering_info = gpu::raster_pipeline_rendering_info { .color_attachment_formats = { m_swapchain->format() } };

        TryInAssert(m_pipeline,
                    gpu::pipeline::create(*m_device,
                                          gpu::pipeline::rasterization_create_info { .state          = state,
                                                                                     .layout         = *m_pipeline_layout,
                                                                                     .rendering_info = rendering_info }),
                    "Failed to create raster pipeline!");

        // create present engine resources
        m_submission_resources = init_by<dynarray<SubmissionResource>>([&](auto& out) noexcept {
            out.reserve(buffering_count);
            for (auto _ : range(buffering_count)) {
                TryToAssert(in_flight,
                            gpu::fence::create_signaled(*m_device),
                            "Failed to create swapchain image in flight fence!");
                TryToAssert(image_available, gpu::semaphore::create(*m_device), "Failed to create present wait semaphore!");
                TryToAssert(render_cmb, m_command_pool->create_command_buffer(), "Failed to create transition command buffers!");
                out.push_back({
                  .in_flight       = std::move(in_flight),
                  .image_available = std::move(image_available),
                  .render_cmb      = std::move(render_cmb),
                });
            }
        });

        // transition swapchain image to present image
        const auto& images = m_swapchain->images();

        const auto image_count = stdr::size(images);
        TryToAssert(transition_cmbs,
                    m_command_pool->create_command_buffers(image_count),
                    "Failed to create transition command buffers!");
        m_image_resources.reserve(stdr::size(images));

        auto image_index = 0u;
        for (const auto& swap_image : images) {
            TryToAssert(view,
                        gpu::image_view::create(*m_device, { .image = swap_image }),
                        "Failed to create swapchain image view!");

            TryToAssert(render_finished, gpu::semaphore::create(*m_device), "Failed to create render signal semaphore!");
            m_image_resources.push_back({ .image           = swap_image,
                                          .view            = std::move(view),
                                          .render_finished = std::move(render_finished) });

            auto& transition_cmb = transition_cmbs[image_index];
            TryAssert(transition_cmb.record([&](auto cmb) noexcept {
                cmb.begin_debug_region(std::format("Transition image {}", image_index));
                cmb.transition_image_layout(swap_image, gpu::image_layout::undefined, gpu::image_layout::present_src);
                cmb.end_debug_region();
            }),
                      std::format("Failed to record transition cmb {}!", image_index));

            ++image_index;
        }

        TryToAssert(fence, gpu::fence::create(*m_device), "Failed to create transition fence!");

        auto cmbs = dynarray<gpu::view::command_buffer> {};
        cmbs.reserve(stdr::size(transition_cmbs));
        for (auto& cmb : transition_cmbs) cmbs.push_back(view_of(cmb));

        TryAssert(m_raster_queue->submit(gpu::submit_info { .command_buffers = cmbs }, fence),
                  "Failed to submit texture transition command buffers!");

        // wait for transition to be done
        TryAssert(fence.wait(), "Failed to wait for transition command buffers!");
    }

    auto run_example() {
        log_module.flush();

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

        static constexpr auto
          pipeline_flags = std::to_array<gpu::pipeline_stage_flag>({ gpu::pipeline_stage_flag::color_attachment_output });

        const auto swapchain_extent = as<math::iextent2>(m_swapchain->extent());
        const auto rendering_info   = gpu::rendering_info {
            .render_area       = math::irect { 0, 0, swapchain_extent->width, swapchain_extent->height },
            .color_attachments = { { .image_view  = swapchain_image_resource.view,
                                     .layout      = gpu::image_layout::attachment_optimal,
                                     .clear_value = gpu::clear_color { .color = colors::silver<f32> } } }
        };

        // render in it
        auto& render_cmb = submission_resource.render_cmb;
        TryAssert(render_cmb.reset(), std::format("Failed to reset render cmb {}!", image_index));
        TryAssert(render_cmb.record([&](auto cmb) noexcept {
            const auto image = swapchain_image_resource.image;

            cmb.transition_image_layout(image, gpu::image_layout::present_src, gpu::image_layout::attachment_optimal);
            cmb.begin_debug_region("Render triangle");
            cmb.begin_rendering(rendering_info);
            cmb.bind_pipeline(*m_pipeline);
            cmb.draw(3);
            cmb.end_rendering();
            cmb.end_debug_region();
            cmb.transition_image_layout(image, gpu::image_layout::attachment_optimal, gpu::image_layout::present_src);
        }),
                  std::format("Failed to record render cmb {}!", image_index));

        TryAssert(render_cmb.submit(*m_raster_queue,
                                    std::array<gpu::view::semaphore, 1> { view_of(wait) },
                                    pipeline_flags,
                                    std::array<gpu::view::semaphore, 1> { view_of(signal) },
                                    in_flight),
                  "Failed to submit render command buffer");

        // present it
        TryAssert(m_raster_queue->present(std::array<gpu::view::swapchain, 1> { view_of(*m_swapchain) },
                                          std::array<gpu::view::semaphore, 1> { view_of(signal) },
                                          std::array<u32, 1> { image_index }),
                  "Failed to present swapchain image!");

        if (++m_current_frame >= buffering_count) m_current_frame = 0;
    }

    constexpr auto example_name() const noexcept -> string_view { return "Triangle"; }

  private:
    defer_init<gpu::shader>          m_vertex_shader;
    defer_init<gpu::shader>          m_fragment_shader;
    defer_init<gpu::pipeline_layout> m_pipeline_layout;
    defer_init<gpu::pipeline>        m_pipeline;
    dynarray<SubmissionResource>     m_submission_resources;
    dynarray<SwapchainImageResource> m_image_resources;
    usize                            m_current_frame = usize { 0u };
};

auto main(array_view<const string_view> args) -> int {
    auto app = Application {};
    app.run(args);
    return 0;
}
