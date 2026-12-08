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
        struct pipeline_data {
            dynarray<VkVertexInputBindingDescription>     binding_descriptions {};
            dynarray<VkVertexInputAttributeDescription>   attribute_descriptions {};
            VkPipelineVertexInputStateCreateInfo          vertex_input {};
            VkPipelineInputAssemblyStateCreateInfo        input_assembly {};
            dynarray<VkViewport>                          viewports {};
            dynarray<VkRect2D>                            scissors {};
            VkPipelineViewportStateCreateInfo             viewport_state {};
            VkPipelineRasterizationStateCreateInfo        rasterizer {};
            VkPipelineMultisampleStateCreateInfo          multisample {};
            dynarray<VkPipelineColorBlendAttachmentState> blend_attachments {};
            VkPipelineColorBlendStateCreateInfo           color_blending {};
            dynarray<VkDynamicState>                      dynamic_states {};
            VkPipelineDynamicStateCreateInfo              dynamic_state {};
            dynarray<VkPipelineShaderStageCreateInfo>     shaders {};
            VkPipelineDepthStencilStateCreateInfo         depth_stencil {};
        };

        /////////////////////////////////////
        /////////////////////////////////////
        auto build_pipeline_data(const raster_pipeline_state& state) noexcept -> pipeline_data {
            auto out = pipeline_data {};

            out.binding_descriptions = transform(state.vertex_input_state.binding_descriptions,
                                                 [](const auto& binding) static noexcept {
                                                     return VkVertexInputBindingDescription {
                                                         .binding   = binding.binding,
                                                         .stride    = binding.stride,
                                                         .inputRate = vk::to_vk<VkVertexInputRate>(binding.input_rate),
                                                     };
                                                 });

            out.attribute_descriptions = transform(state.vertex_input_state.input_attribute_descriptions,
                                                   [](const auto& attribute) static noexcept {
                                                       return VkVertexInputAttributeDescription {
                                                           .location = attribute.location,
                                                           .binding  = attribute.binding,
                                                           .format   = vk::to_vk<VkFormat>(attribute.format),
                                                           .offset   = attribute.offset,
                                                       };
                                                   });

            out.vertex_input = VkPipelineVertexInputStateCreateInfo {
                .sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                .pNext                           = nullptr,
                .flags                           = 0,
                .vertexBindingDescriptionCount   = as<u32>(out.binding_descriptions.size()),
                .pVertexBindingDescriptions      = stdr::data(out.binding_descriptions),
                .vertexAttributeDescriptionCount = as<u32>(out.attribute_descriptions.size()),
                .pVertexAttributeDescriptions    = stdr::data(out.attribute_descriptions),
            };

            out.input_assembly = VkPipelineInputAssemblyStateCreateInfo {
                .sType                  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                .pNext                  = nullptr,
                .flags                  = 0,
                .topology               = vk::to_vk<VkPrimitiveTopology>(state.input_assembly_state.topology),
                .primitiveRestartEnable = state.input_assembly_state.primitive_restart_enable,
            };

            out.viewports = transform(state.viewport_state.viewports, [](const auto& viewport) static noexcept {
                return as<VkViewport>(viewport);
            });

            out.scissors = transform(state.viewport_state.scissors, [](const auto& scissor) static noexcept {
                return as<VkRect2D>(scissor);
            });

            out.viewport_state = VkPipelineViewportStateCreateInfo {
                .sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
                .pNext         = nullptr,
                .flags         = 0,
                .viewportCount = as<u32>(out.viewports.size()),
                .pViewports    = stdr::data(out.viewports),
                .scissorCount  = as<u32>(out.scissors.size()),
                .pScissors     = stdr::data(out.scissors),
            };

            out.rasterizer = VkPipelineRasterizationStateCreateInfo {
                .sType                   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                .pNext                   = nullptr,
                .flags                   = 0,
                .depthClampEnable        = state.rasterization_state.depth_clamp_enable,
                .rasterizerDiscardEnable = state.rasterization_state.rasterizer_discard_enable,
                .polygonMode             = vk::to_vk<VkPolygonMode>(state.rasterization_state.polygon_mode),
                .cullMode                = vk::to_vk<VkCullModeFlags>(state.rasterization_state.cull_mode),
                .frontFace               = vk::to_vk<VkFrontFace>(state.rasterization_state.front_face),
                .depthBiasEnable         = state.rasterization_state.depth_bias_enable,
                .depthBiasConstantFactor = state.rasterization_state.depth_bias_constant_factor,
                .depthBiasClamp          = state.rasterization_state.depth_bias_clamp,
                .depthBiasSlopeFactor    = state.rasterization_state.depth_bias_slope_factor,
                .lineWidth               = state.rasterization_state.line_width,
            };

            out.multisample = VkPipelineMultisampleStateCreateInfo {
                .sType                 = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                .pNext                 = nullptr,
                .flags                 = 0,
                .rasterizationSamples  = vk::to_vk<VkSampleCountFlagBits>(state.multisample_state.rasterization_samples),
                .sampleShadingEnable   = state.multisample_state.sample_shading_enable,
                .minSampleShading      = state.multisample_state.min_sample_shading,
                .pSampleMask           = nullptr,
                .alphaToCoverageEnable = false,
                .alphaToOneEnable      = false,
            };

            out.blend_attachments = transform(state.color_blend_state.attachments, [](const auto& attachment) static noexcept {
                return VkPipelineColorBlendAttachmentState {
                    .blendEnable         = attachment.blend_enable,
                    .srcColorBlendFactor = vk::to_vk<VkBlendFactor>(attachment.src_color_blend_factor),
                    .dstColorBlendFactor = vk::to_vk<VkBlendFactor>(attachment.dst_color_blend_factor),
                    .colorBlendOp        = vk::to_vk<VkBlendOp>(attachment.color_blend_operation),
                    .srcAlphaBlendFactor = vk::to_vk<VkBlendFactor>(attachment.src_alpha_blend_factor),
                    .dstAlphaBlendFactor = vk::to_vk<VkBlendFactor>(attachment.dst_alpha_blend_factor),
                    .alphaBlendOp        = vk::to_vk<VkBlendOp>(attachment.alpha_blend_operation),
                    .colorWriteMask      = vk::to_vk<VkColorComponentFlags>(attachment.color_write_mask),
                };
            });

            out.color_blending = VkPipelineColorBlendStateCreateInfo {
                .sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                .pNext           = nullptr,
                .flags           = 0,
                .logicOpEnable   = state.color_blend_state.logic_operation_enable,
                .logicOp         = vk::to_vk<VkLogicOp>(state.color_blend_state.logic_operation),
                .attachmentCount = as<u32>(out.blend_attachments.size()),
                .pAttachments    = stdr::data(out.blend_attachments),
                .blendConstants  = { state.color_blend_state.blend_constants[0],
                                    state.color_blend_state.blend_constants[1],
                                    state.color_blend_state.blend_constants[2],
                                    state.color_blend_state.blend_constants[3] },
            };

            out.dynamic_states = transform(state.dynamic_state, [](const auto& value) static noexcept {
                return vk::to_vk<VkDynamicState>(value);
            });

            out.dynamic_state = VkPipelineDynamicStateCreateInfo {
                .sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
                .pNext             = nullptr,
                .flags             = 0,
                .dynamicStateCount = as<u32>(out.dynamic_states.size()),
                .pDynamicStates    = stdr::data(out.dynamic_states),
            };

            out.shaders = transform(state.shader_state, [](const auto& shader) noexcept {
                const auto type = shader.type();

                const auto* name = [&type] noexcept -> const char* {
                    if (type == shader_stage_flag::vertex) return "vert_main";
                    if (type == shader_stage_flag::fragment) return "frag_main";
                    return "main";
                }();

                return VkPipelineShaderStageCreateInfo {
                    .sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                    .pNext               = nullptr,
                    .flags               = 0,
                    .stage               = vk::to_vk<VkShaderStageFlagBits>(type),
                    .module              = shader.native_handle(),
                    .pName               = name,
                    .pSpecializationInfo = nullptr,
                };
            });

            out.depth_stencil = VkPipelineDepthStencilStateCreateInfo {
                .sType                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                .pNext                 = nullptr,
                .flags                 = 0,
                .depthTestEnable       = state.depth_stencil_state.depth_test_enable,
                .depthWriteEnable      = state.depth_stencil_state.depth_write_enable,
                .depthCompareOp        = vk::to_vk<VkCompareOp>(state.depth_stencil_state.depth_compare_op),
                .depthBoundsTestEnable = state.depth_stencil_state.depth_bounds_test_enable,
                .stencilTestEnable     = false,
                .front                 = {},
                .back                  = {},
                .minDepthBounds        = state.depth_stencil_state.min_depth_bounds,
                .maxDepthBounds        = state.depth_stencil_state.max_depth_bounds,
            };

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    pipeline::pipeline(pipeline_handle handle) noexcept : owned<pipeline_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline::do_create(view::device device, const rasterization_create_info& info) noexcept -> expected<creation_result> {
        const auto element = device.handle();

        auto data = build_pipeline_data(info.state);

        const auto formats = transform(info.rendering_info.color_attachment_formats, [](const auto& format) static noexcept {
            return vk::to_vk<VkFormat>(format);
        });

        const auto rendering_info = [&] noexcept {
            auto out = VkPipelineRenderingCreateInfo {
                .sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
                .pNext                   = nullptr,
                .viewMask                = info.rendering_info.view_mask,
                .colorAttachmentCount    = as<u32>(formats.size()),
                .pColorAttachmentFormats = stdr::data(formats),
                .depthAttachmentFormat   = {},
                .stencilAttachmentFormat = {},
            };

            if (info.rendering_info.depth_attachment_format)
                out.depthAttachmentFormat = vk::to_vk<VkFormat>(*info.rendering_info.depth_attachment_format);

            if (info.rendering_info.stencil_attachment_format)
                out.stencilAttachmentFormat = vk::to_vk<VkFormat>(*info.rendering_info.stencil_attachment_format);

            return out;
        }();

        const auto vk_create_info = VkGraphicsPipelineCreateInfo {
            .sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext               = &rendering_info,
            .flags               = 0,
            .stageCount          = as<u32>(data.shaders.size()),
            .pStages             = stdr::data(data.shaders),
            .pVertexInputState   = &data.vertex_input,
            .pInputAssemblyState = &data.input_assembly,
            .pTessellationState  = nullptr,
            .pViewportState      = &data.viewport_state,
            .pRasterizationState = &data.rasterizer,
            .pMultisampleState   = &data.multisample,
            .pDepthStencilState  = &data.depth_stencil,
            .pColorBlendState    = &data.color_blending,
            .pDynamicState       = &data.dynamic_state,
            .layout              = info.layout.native_handle(),
            .renderPass          = VK_NULL_HANDLE,
            .subpass             = 0u,
            .basePipelineHandle  = VK_NULL_HANDLE,
            .basePipelineIndex   = -1,
        };

        const auto cache = info.cache ? info.cache->native_handle() : VkPipelineCache { VK_NULL_HANDLE };

        auto out = creation_result {};

        TryTo(handle,
              vk::call_checked<
                VkPipeline>(element.table->vkCreateGraphicsPipelines, element.device, cache, 1u, &vk_create_info, nullptr));
        out.handle.handle = handle;

        out.handle.device       = element.device;
        out.handle.table        = element.table;
        out.handle.payload.type = pipeline_type::raster;

        out.state                = allocate_unsafe<raster_pipeline_state>(info.state);
        out.handle.payload.state = out.state.get();

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline::create(view::device device, const rasterization_create_info& info) noexcept -> expected<pipeline> {
        TryTo(result, do_create(device, info));

        auto out    = pipeline { std::move(result.handle) };
        out.m_state = std::move(result.state);

        return expected<pipeline> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline::allocate(view::device device, const rasterization_create_info& info) noexcept -> expected<heap_ptr<pipeline>> {
        TryTo(result, do_create(device, info));

        auto out     = allocate_unsafe<pipeline>(std::move(result.handle));
        out->m_state = std::move(result.state);

        return { std::move(out) };
    }
} // namespace stormkit::gpu
