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

namespace {
    constexpr auto board_size      = 100_u32;
    constexpr auto buffering_count = 2_u32;
    const auto     shader_path     = stdfs::path { SHADER_DIR } / "gameoflife.spv";
} // namespace

struct cell_position {
    u32 x = 0;
    u32 y = 0;

    static constexpr auto type() noexcept -> ecs::component_id {
        return as<ecs::component_id>(hash_of<hash32>(string_view("cell_position")));
    }
};

struct simulation_context {
    image::image&                         board;
    f32                                   tick_delta  = 1.0f;
    std::chrono::steady_clock::time_point last_tick   = std::chrono::steady_clock::now();
    bool                                  edit_mode   = true;
    bool                                  board_dirty = true;
};

class simulation_system {
  public:
    explicit simulation_system(simulation_context& context) noexcept : context_(context) {}

    auto update(ecs::entity_manager& manager, fsecond delta, array_view<const ecs::entity> entities) noexcept -> void {
        (void)delta;

        if (context_.edit_mode) {
            context_.board_dirty = true;
            return;
        }

        const auto now     = std::chrono::steady_clock::now();
        const auto elapsed = std::chrono::duration<f32>(now - context_.last_tick).count();

        if (elapsed < context_.tick_delta) return;

        context_.last_tick   = now;
        context_.board_dirty = true;

        simulate(manager, entities);
    }

  private:
    auto simulate(ecs::entity_manager& manager, array_view<const ecs::entity> entities) noexcept -> void {
        constexpr auto cell_count = board_size * board_size;

        auto occupancy = dynarray<bool>(cell_count, false);
        auto index     = dynarray<ecs::entity>(cell_count, ecs::invalid_entity);

        for (const auto e : entities) {
            const auto& pos = manager.get_component<cell_position>(e);

            if (pos.x >= board_size or pos.y >= board_size) continue;

            const auto cell = pos.y * board_size + pos.x;
            occupancy[cell] = true;
            index[cell]     = e;
        }

        auto next = dynarray<bool>(cell_count, false);

        for (const auto y : range(board_size)) {
            for (const auto x : range(board_size)) {
                const auto cell = y * board_size + x;

                auto adjacent = 0_u32;
                for (const auto dy : { -1_i32, 0_i32, 1_i32 }) {
                    for (const auto dx : { -1_i32, 0_i32, 1_i32 }) {
                        if (dx == 0 and dy == 0) continue;

                        const auto nx = as<i32>(x) + dx;
                        const auto ny = as<i32>(y) + dy;

                        if (nx < 0 or ny < 0 or nx >= as<i32>(board_size) or ny >= as<i32>(board_size)) continue;

                        adjacent += occupancy[as<usize>(ny) * board_size + as<usize>(nx)] ? 1_u32 : 0_u32;
                    }
                }

                next[cell] = adjacent == 3_u32 or (occupancy[cell] and adjacent == 2_u32);
            }
        }

        for (const auto y : range(board_size)) {
            for (const auto x : range(board_size)) {
                const auto cell = y * board_size + x;
                const auto e    = index[cell];

                if (next[cell]) {
                    if (e == ecs::invalid_entity) {
                        const auto new_entity = manager.make_entity();
                        manager.add_component(new_entity, cell_position { x, y });
                    }
                } else if (e != ecs::invalid_entity) {
                    manager.destroy_entity(e);
                }
            }
        }
    }

    simulation_context& context_;
};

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

class Application: public base::Application {
  public:
    Application() noexcept
        : context_ { .board = board_, .tick_delta = 1.0f, .last_tick = std::chrono::steady_clock::now(), .edit_mode = true },
          simulation_ { context_ } {}

    auto init_example() {
        // load shaders
        TryInAssert(vertex_shader_,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::vertex),
                    std::format("Failed to load vertex shader {}!", shader_path.string()));

        TryInAssert(fragment_shader_,
                    gpu::shader::create_from_file(*m_device, shader_path, gpu::shader_stage_flag::fragment),
                    std::format("Failed to load fragment shader {}!", shader_path.string()));

        // descriptor set layout: one combined image sampler at binding 0
        const auto layout_bindings = std::to_array<gpu::descriptor_set_layout_binding>({
          gpu::descriptor_set_layout_binding {
                                              .binding          = 0,
                                              .type             = gpu::descriptor_type::combined_image_sampler,
                                              .stages           = gpu::shader_stage_flag::fragment,
                                              .descriptor_count = 1 }
        });

        TryInAssert(descriptor_set_layout_,
                    gpu::descriptor_set_layout::create(*m_device, layout_bindings),
                    "Failed to create descriptor set layout!");

        TryInAssert(pipeline_layout_,
                    gpu::pipeline_layout::create(*m_device,
                                                 gpu::raster_pipeline_layout {
                                                   .descriptor_set_layouts = dynarray<
                                                     gpu::view::descriptor_set_layout> { view_of(*descriptor_set_layout_) } }),
                    "Failed to create pipeline layout!");

        const auto pool_sizes = std::to_array<gpu::descriptor_pool_size>({
          gpu::descriptor_pool_size { .type = gpu::descriptor_type::combined_image_sampler, .descriptor_count = 1 }
        });

        TryInAssert(descriptor_pool_,
                    gpu::descriptor_pool::create(*m_device, pool_sizes, 1_u32),
                    "Failed to create descriptor pool!");

        // initialize render pipeline
        const auto swapchain_extent = m_swapchain->extent();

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
            .shader_state = dynarray<gpu::view::shader> { view_of(*vertex_shader_), view_of(*fragment_shader_) },
        };

        const auto rendering_info = gpu::raster_pipeline_rendering_info { .color_attachment_formats = { m_swapchain->format() } };

        TryInAssert(pipeline_,
                    gpu::pipeline::create(*m_device,
                                          gpu::pipeline::rasterization_create_info { .state          = state,
                                                                                     .layout         = *pipeline_layout_,
                                                                                     .rendering_info = rendering_info }),
                    "Failed to create raster pipeline!");

        // initialize the board image
        board_ = image::image {
            math::uextent3 { board_size, board_size, 1u },
            image::image_format::rgba8_unorm
        };
        paint_board_black();

        // initialize the board texture, sampler and staging buffer
        TryInAssert(texture_,
                    gpu::image::create(*m_device,
                                       {
                                         .extent     = math::uextent3 { board_size, board_size, 1u },
                                         .format     = gpu::pixel_format::rgba8_unorm,
                                         .usages     = gpu::image_usage_flag::sampled | gpu::image_usage_flag::transfer_dst,
                                         .properties = gpu::memory_property_flag::device_local
        }),
                    "Failed to allocate board texture!");

        TryInAssert(texture_view_,
                    gpu::image_view::create(*m_device, { .image = *texture_ }),
                    "Failed to create board texture view!");

        TryInAssert(sampler_,
                    gpu::sampler::create(*m_device,
                                         { .mag_filter     = gpu::filter::nearest,
                                           .min_filter     = gpu::filter::nearest,
                                           .address_mode_u = gpu::sampler_address_mode::clamp_to_edge,
                                           .address_mode_v = gpu::sampler_address_mode::clamp_to_edge,
                                           .address_mode_w = gpu::sampler_address_mode::clamp_to_edge }),
                    "Failed to create board sampler!");

        TryInAssert(staging_buffer_,
                    gpu::buffer::create(*m_device,
                                        { .usages = gpu::buffer_usage_flag::transfer_src,
                                          .size   = as<usize>(board_size) * as<usize>(board_size) * 4_u32 }),
                    "Failed to allocate board staging buffer!");

        upload_board();

        TryInAssert(descriptor_set_,
                    gpu::descriptor_set::create(*descriptor_pool_, *descriptor_set_layout_),
                    "Failed to create descriptor set!");

        const auto descriptors = std::array<gpu::descriptor, 1> {
            gpu::image_descriptor {
                                   .binding    = 0,
                                   .layout     = gpu::image_layout::shader_read_only_optimal,
                                   .image_view = view_of(*texture_view_),
                                   .sampler    = view_of(*sampler_) }
        };
        descriptor_set_->update(descriptors);

        // create present engine resources
        submission_resources_ = init_by<dynarray<SubmissionResource>>([&](auto& out) noexcept {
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
        image_resources_.reserve(stdr::size(images));

        auto image_index = 0u;
        for (const auto& swap_image : images) {
            TryToAssert(view,
                        gpu::image_view::create(*m_device, { .image = swap_image }),
                        "Failed to create swapchain image view!");

            TryToAssert(render_finished, gpu::semaphore::create(*m_device), "Failed to create render signal semaphore!");
            image_resources_.push_back({ .image           = swap_image,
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

        // initialize the simulation
        manager_.add_system("simulation", { cell_position::type() }, simulation_);

        // input: this replaces the base class escape handler, so escape is handled here as well
        m_window->on(wsi::key_down_event_cb_type { [this](u8 /*id*/, wsi::key k, char /*c*/) noexcept { on_key_down(k); } });
        m_window->on(wsi::mouse_button_down_event_cb_type {
          [this](u8 /*id*/, wsi::mouse_button button, const math::ivec2& position) noexcept {
              on_mouse_button_down(button, position);
          } });
    }

    auto run_example() {
        log_module.flush();

        manager_.step(fsecond { 0.f });
        manager_.flush();

        if (context_.board_dirty) {
            refresh_board();
            upload_board();
            context_.board_dirty = false;
        }

        // get next swapchain image
        auto& submission_resource = submission_resources_[current_frame_];

        const auto& wait      = submission_resource.image_available;
        auto&       in_flight = submission_resource.in_flight;

        TryAssert(in_flight.wait(), "Failed to wait in_flight fence!");
        TryAssert(in_flight.reset(), "Failed to reset in_flight fence!");

        TryToAssert(next_image, m_swapchain->acquire_next_image(100ms, wait), "Failed to acquire next swapchain image!");
        const auto image_index = next_image.id;

        const auto& swapchain_image_resource = image_resources_[image_index];
        const auto& signal                   = swapchain_image_resource.render_finished;

        static constexpr auto
          pipeline_flags = std::to_array<gpu::pipeline_stage_flag>({ gpu::pipeline_stage_flag::color_attachment_output });

        const auto swapchain_extent  = m_swapchain->extent();
        const auto swapchain_iextent = as<math::iextent2>(swapchain_extent);

        const auto frame_viewport = gpu::viewport {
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
                                     .clear_value = gpu::clear_color { .color = colors::black<f32> } } }
        };

        // render in it
        auto& render_cmb = submission_resource.render_cmb;
        TryAssert(render_cmb.reset(), std::format("Failed to reset render cmb {}!", image_index));
        TryAssert(render_cmb.record([&](auto cmb) noexcept {
            const auto image = swapchain_image_resource.image;

            cmb.transition_image_layout(image, gpu::image_layout::present_src, gpu::image_layout::attachment_optimal);
            cmb.begin_debug_region("Render board");
            cmb.begin_rendering(rendering_info);
            cmb.bind_pipeline(*pipeline_);
            cmb.set_viewport(0, std::array<gpu::viewport, 1> { frame_viewport });
            cmb.set_scissor(0, std::array<gpu::scissor, 1> { frame_scissor });
            cmb.bind_descriptor_sets(*pipeline_,
                                     *pipeline_layout_,
                                     std::array<gpu::view::descriptor_set, 1> { view_of(*descriptor_set_) },
                                     {});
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

        if (++current_frame_ >= buffering_count) current_frame_ = 0;
    }

    constexpr auto example_name() const noexcept -> string_view { return "Game of Life"; }

  private:
    auto on_key_down(wsi::key k) noexcept -> void {
        switch (k) {
            case wsi::key::escape: m_window->close(); break;
            case wsi::key::f11:
                if (auto res = m_window->toggle_fullscreen(); not res)
                    log::logger::elog("Failed to toggle fullscreen: {}", res.error());
                break;
            case wsi::key::space:
                context_.edit_mode   = not context_.edit_mode;
                context_.board_dirty = true;
                break;
            case wsi::key::r: reset_board(); break;
            case wsi::key::equal:
            case wsi::key::numpad_add: context_.tick_delta += 0.01f; break;
            case wsi::key::minus:
            case wsi::key::numpad_subtract: context_.tick_delta = std::max(context_.tick_delta - 0.01f, 0.01f); break;
            default: break;
        }
    }

    auto on_mouse_button_down(wsi::mouse_button button, const math::ivec2& position) noexcept -> void {
        if (button != wsi::mouse_button::left) return;
        if (not context_.edit_mode) return;

        const auto extent      = m_window->extent();
        const auto cell_width  = as<f32>(extent->width) / as<f32>(board_size);
        const auto cell_height = as<f32>(extent->height) / as<f32>(board_size);

        const auto x = std::floor(as<f32>(position->x) / cell_width);
        const auto y = std::floor(as<f32>(position->y) / cell_height);

        if (x < 0.f or y < 0.f or x >= as<f32>(board_size) or y >= as<f32>(board_size)) return;

        const auto cell_x = as<u32>(x);
        const auto cell_y = as<u32>(y);

        const auto cells = manager_.entities_with_component(cell_position::type());

        for (const auto e : cells) {
            const auto& pos = manager_.get_component<cell_position>(e);

            if (pos.x == cell_x and pos.y == cell_y) {
                manager_.destroy_entity(e);
                context_.board_dirty = true;
                return;
            }
        }

        const auto new_entity = manager_.make_entity();
        manager_.add_component(new_entity, cell_position { cell_x, cell_y });
        context_.board_dirty = true;
    }

    auto reset_board() noexcept -> void {
        paint_board_black();

        manager_.destroy_all_entities();
        manager_.flush();

        context_.last_tick   = std::chrono::steady_clock::now();
        context_.board_dirty = true;
    }

    auto paint_board_black() noexcept -> void {
        for (const auto i : range(board_size * board_size)) {
            const auto px = board_.pixel(i);

            px[0] = 0_b;
            px[1] = 0_b;
            px[2] = 0_b;
            px[3] = 255_b;
        }
    }

    auto refresh_board() noexcept -> void {
        paint_board_black();

        for (const auto e : manager_.entities_with_component(cell_position::type())) {
            const auto& pos = manager_.get_component<cell_position>(e);

            if (pos.x >= board_size or pos.y >= board_size) continue;

            const auto px = board_.pixel(pos.y * board_size + pos.x);

            px[0] = 255_b;
            px[1] = 255_b;
            px[2] = 255_b;
            px[3] = 255_b;
        }
    }

    auto upload_board() noexcept -> void {
        const auto board_data = board_.data();

        {
            TryToAssert(cpy_fence, gpu::fence::create(*m_device), "Failed to create copy board buffer fence!");
            TryAssert(staging_buffer_->upload(board_data), "Failed to upload board data to staging buffer!");

            TryToAssert(copy_cmb, m_command_pool->create_command_buffer(), "Failed to allocate copy board buffer");
            TryAssert(copy_cmb.record([&](auto cmb) noexcept {
                const auto copies = std::array<gpu::buffer_image_copy, 1> {
                    gpu::buffer_image_copy {
                                            .buffer_offset       = 0,
                                            .buffer_row_length   = 0,
                                            .buffer_image_height = 0,
                                            .subresource_layers  = {},
                                            .offset              = {},
                                            .extent              = math::uextent3 { board_size, board_size, 1u } }
                };

                const auto source_layout = board_on_gpu_ ? gpu::image_layout::shader_read_only_optimal
                                                         : gpu::image_layout::undefined;

                cmb.begin_debug_region("Upload board data");
                cmb.transition_image_layout(*texture_, source_layout, gpu::image_layout::transfer_dst_optimal);
                cmb.copy_buffer_to_image(view_of(*staging_buffer_), *texture_, copies);
                cmb.end_debug_region();
                cmb.begin_debug_region("Transition board data");
                cmb.transition_image_layout(*texture_,
                                            gpu::image_layout::transfer_dst_optimal,
                                            gpu::image_layout::shader_read_only_optimal);
                cmb.end_debug_region();
            }),
                      "Failed to record board upload and transition cmb!");

            TryAssert(copy_cmb.submit(*m_raster_queue, {}, {}, {}, cpy_fence), "Failed to submit board upload command buffer!");

            TryAssert(cpy_fence.wait(), "Failed to wait for the board upload!");
        }

        board_on_gpu_ = true;
    }

    defer_init<gpu::shader>                vertex_shader_;
    defer_init<gpu::shader>                fragment_shader_;
    defer_init<gpu::descriptor_set_layout> descriptor_set_layout_;
    defer_init<gpu::pipeline_layout>       pipeline_layout_;
    defer_init<gpu::descriptor_pool>       descriptor_pool_;
    defer_init<gpu::descriptor_set>        descriptor_set_;
    defer_init<gpu::pipeline>              pipeline_;
    defer_init<gpu::image>                 texture_;
    defer_init<gpu::image_view>            texture_view_;
    defer_init<gpu::sampler>               sampler_;
    defer_init<gpu::buffer>                staging_buffer_;

    image::image        board_;
    ecs::entity_manager manager_;
    simulation_context  context_;
    simulation_system   simulation_;
    bool                board_on_gpu_ = false;

    dynarray<SubmissionResource>     submission_resources_;
    dynarray<SwapchainImageResource> image_resources_;
    usize                            current_frame_ = usize { 0u };
};

auto main(array_view<const string_view> args) -> int {
    auto app = Application {};
    return app.run(args);
}