// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit;
import gpu_app;

#include <stormkit/core/try_expected.hpp>
#include <stormkit/gpu/vulkan.hpp>
#include <stormkit/main/main_macro.hpp>

#define IMGUI_IMPL_VULKAN_NO_PROTOTYPES
#include <imgui.h>
#include <imgui_impl_vulkan.h>
#undef assert

namespace stdr = std::ranges;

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
    constexpr auto buffering_count      = 2_u32;
    constexpr auto descriptor_set_count = 16_u32;
    constexpr auto pool_sizes           = std::to_array<gpu::descriptor_pool_size>({
      gpu::descriptor_pool_size { .type             = gpu::descriptor_type::combined_image_sampler,
                                 .descriptor_count = descriptor_set_count }
    });
} // namespace

class Application: public base::Application {
  public:
    auto init_example() {
        init_resources();
        init_imgui();
    }

    auto init_resources() -> void {
        // initialize descriptor pool
        TryInAssert(m_descriptor_pool,
                    gpu::descriptor_pool::create(*m_device, pool_sizes, descriptor_set_count),
                    "Failed to create descriptor pool!");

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

    auto init_imgui() -> void {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO&   io                = ImGui::GetIO();
        const auto swapchain_fextent = as<math::fextent2>(m_swapchain->extent());
        io.DisplaySize.x             = as<f32>(swapchain_fextent->width);
        io.DisplaySize.y             = as<f32>(swapchain_fextent->height);

        const auto format = gpu::vk::to_vk<VkFormat>(m_swapchain->format());
        /*const*/ auto init_info = ImGui_ImplVulkan_InitInfo {
            .ApiVersion                  = VK_API_VERSION_1_3,
            .Instance                    = m_instance->native_handle(),
            .PhysicalDevice              = m_physical_device->native_handle(),
            .Device                      = m_device->native_handle(),
            .QueueFamily                 = 0,
            .Queue                       = m_raster_queue->native_handle(),
            .DescriptorPool              = m_descriptor_pool->native_handle(),
            .DescriptorPoolSize          = 0,
            .MinImageCount               = buffering_count,
            .ImageCount                  = buffering_count,
            .PipelineCache               = nullptr,
            .PipelineInfoMain = {
                .RenderPass                  = nullptr,
                .Subpass                     = {},
                .MSAASamples                 = {},
                .PipelineRenderingCreateInfo = {
                    .sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
                    .pNext                   = nullptr,
                    .viewMask                = 0,
                    .colorAttachmentCount    = 1,
                    .pColorAttachmentFormats = &format,
                    .depthAttachmentFormat   = {},
                    .stencilAttachmentFormat = {},
                },
            },
            .UseDynamicRendering         = true,
            .Allocator                   = nullptr,
            .CheckVkResultFn =
              [](auto result) static noexcept {
                  if (result != VK_SUCCESS) log::logger::elog("{}", as<gpu::result>(result));
              },
            .MinAllocationSize = 1024 * 1024,
            .CustomShaderVertCreateInfo = {},
            .CustomShaderFragCreateInfo = {},
        };
        ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_1, gpu::vk::imgui_vk_loader, &*m_device);
        ImGui_ImplVulkan_Init(&init_info);

        m_window->on(wsi::key_down_event_cb_type { [this, &io](u8 /*id*/, wsi::key key, char c) mutable noexcept {
                         if (key == wsi::key::escape) m_window->close();
                         io.AddInputCharactersUTF8(&c);
                     } },
                     wsi::mouse_moved_event_cb_type { [&io](u8 /*id*/, const math::ivec2& position) mutable noexcept {
                         io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
                         io.AddMousePosEvent(as<f32>(position->x), as<f32>(position->y));
                     } },
                     wsi::mouse_button_down_event_cb_type {
                       [&io](u8 /*id*/, wsi::mouse_button button, const math::ivec2&) mutable noexcept {
                           auto mouse_button = -1;
                           if (button == wsi::mouse_button::left) mouse_button = 0;
                           if (button == wsi::mouse_button::right) mouse_button = 1;
                           if (button == wsi::mouse_button::middle) mouse_button = 2;
                           if (button == wsi::mouse_button::button_1) mouse_button = 3;
                           if (button == wsi::mouse_button::button_2) mouse_button = 4;
                           if (mouse_button == -1) return;
                           io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
                           io.AddMouseButtonEvent(mouse_button, true);
                       } },
                     wsi::mouse_button_up_event_cb_type {
                       [&io](u8 /*id*/, wsi::mouse_button button, const math::ivec2&) mutable noexcept {
                           auto mouse_button = -1;
                           if (button == wsi::mouse_button::left) mouse_button = 0;
                           if (button == wsi::mouse_button::right) mouse_button = 1;
                           if (button == wsi::mouse_button::middle) mouse_button = 2;
                           if (button == wsi::mouse_button::button_1) mouse_button = 3;
                           if (button == wsi::mouse_button::button_2) mouse_button = 4;
                           if (mouse_button == -1) return;
                           io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
                           io.AddMouseButtonEvent(mouse_button, false);
                       } });
    }

    auto run_example() {
        log_module.flush();

        ImGui_ImplVulkan_NewFrame();
        ImGui::NewFrame();
        ImGui::ShowDemoWindow();
        ImGui::Render();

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
            cmb.begin_debug_region("Render imgui");
            cmb.begin_rendering(rendering_info);

            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmb.native_handle());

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
                  "Failed to present swapchain image");

        if (++m_current_frame >= buffering_count) m_current_frame = 0;
    }

    auto deinit() {
        ImGui_ImplVulkan_Shutdown();
        ImGui::DestroyContext();
    }

    constexpr auto example_name() const noexcept -> string_view { return "Imgui"; }

  private:
    defer_init<gpu::descriptor_pool> m_descriptor_pool;
    dynarray<SubmissionResource>     m_submission_resources;
    dynarray<SwapchainImageResource> m_image_resources;
    usize                            m_current_frame = usize { 0u };
};

auto main(array_view<const string_view> args) -> int {
    auto app = Application {};
    app.run(args);
    return 0;
}
