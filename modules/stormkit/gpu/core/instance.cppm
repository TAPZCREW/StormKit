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

export module stormkit.gpu.core:instance;

import std;

import stormkit.core;

import :vulkan;
import :base;
import :structs;

namespace stdr = std::ranges;

namespace cmeta    = stormkit::core::meta;
namespace cmonadic = stormkit::core::monadic;

export namespace stormkit::gpu {
    struct physical_device_interface: gpu_object_interface {
        [[nodiscard]]
        auto check_extension_support(this const auto& self, string_view extension) noexcept -> bool;

        [[nodiscard]]
        auto check_extension_support(this const auto& self, array_view<const string_view> extensions) noexcept
          -> std::optional<hash_set<string_view>>;

        [[nodiscard]]
        auto check_extension_support(this const auto& self, array_view<const czstring> extensions) noexcept
          -> std::optional<hash_set<string_view>>;

        [[nodiscard]]
        auto score(this const auto& self) noexcept -> u64;

        [[nodiscard]]
        auto info(this const auto& self) noexcept -> physical_device_info;

        [[nodiscard]]
        auto capabilities(this const auto& self) noexcept -> render_capabilities;

        [[nodiscard]]
        auto format_properties(this const auto& self, pixel_format format) noexcept -> stormkit::gpu::format_properties;

        [[nodiscard]]
        auto memory_properties(this const auto& self) noexcept -> dynarray<memory_property_flag>;

        [[nodiscard]]
        auto queue_families(this const auto& self) noexcept -> dynarray<queue_family>;

        [[nodiscard]]
        auto extensions(this const auto& self) noexcept -> dynarray<string>;

        [[nodiscard]]
        constexpr auto instance(this const auto& self) noexcept -> VkInstance;
    };

    using physical_device_trait = gpu_object_trait<instance_handle<VkPhysicalDevice>,
                                                   noop_deleter<instance_handle<VkPhysicalDevice>>,
                                                   physical_device_interface>;

    namespace view {
        using physical_device = core::view<physical_device_trait>;
    } // namespace view

    struct instance_interface: gpu_object_interface {
        [[nodiscard]]
        auto supported_extensions(this const auto& self) noexcept -> dynarray<string>;

        [[nodiscard]]
        auto supported_layers(this const auto& self) noexcept -> dynarray<string>;

        [[nodiscard]]
        auto physical_devices(this const auto& self) noexcept -> dynarray<view::physical_device>;
    };

    inline constexpr auto destroy_instance = +[](VkInstance handle) noexcept {
        if (handle != VK_NULL_HANDLE) vkDestroyInstance(handle, nullptr);
    };

    using instance_trait = gpu_object_trait<VkInstance, destroy_instance, instance_interface>;

    class STORMKIT_GPU_API instance: public owned<instance_trait> {
      public:
        struct create_info {
            string_view application_name         = "";
            u32         application_version      = vk::make_version(0, 0, 0);
            bool        enable_validation_layers = (config::build_type == "DEBUG");
        };

        [[nodiscard]]
        static auto create() noexcept -> expected<instance>;

        [[nodiscard]]
        static auto create(const create_info& info) noexcept -> expected<instance>;

        [[nodiscard]]
        static auto allocate() noexcept -> expected<heap_ptr<instance>>;

        [[nodiscard]]
        static auto allocate(const create_info& info) noexcept -> expected<heap_ptr<instance>>;

      private:
        instance(VkInstance handle) noexcept;

        STORMKIT_PRIVATE_ALLOCATABLE;
    };

    namespace view {
        using instance = core::view<instance_trait>;
    } // namespace view

    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const instance& value) noexcept -> view::instance;

    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::instance& value) noexcept -> view::instance;

    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::physical_device& value) noexcept -> view::physical_device;

    template<typename CharT, cmeta::format_context FormatContext>
    [[nodiscard]]
    constexpr auto tag_invoke(format_as_fn<CharT>, const view::physical_device& physical_device, FormatContext& ctx) noexcept
      -> decltype(ctx.out());
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::check_extension_support(this const auto& self, string_view extension) noexcept
      -> bool {
        return stdr::any_of(self.extensions(), [&extension](const auto& e) noexcept { return e == extension; });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::check_extension_support(this const auto&              self,
                                                                   array_view<const string_view> extensions) noexcept
      -> std::optional<hash_set<string_view>> {
        auto required_extensions = hash_set<string_view> { stdr::begin(extensions), stdr::end(extensions) };

        for (const auto& extension : self.extensions()) required_extensions.erase(extension);

        if (not required_extensions.empty()) return required_extensions;

        return std::nullopt;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::check_extension_support(this const auto&           self,
                                                                   array_view<const czstring> extensions) noexcept
      -> std::optional<hash_set<string_view>> {
        const auto exts = transform(extensions, cmonadic::init<string_view>());
        return self.check_extension_support(exts);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::score(this const auto& self) noexcept -> u64 {
        constexpr auto raytracing_extensions = std::to_array<
          czstring>({ VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
                      VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
                      VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME,
                      VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
                      VK_KHR_SPIRV_1_4_EXTENSION_NAME,
                      VK_KHR_SHADER_FLOAT_CONTROLS_EXTENSION_NAME,
                      VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME });

        const auto device_info = self.info();

        auto score = u64 { 0u };
        if (device_info.type == physical_device_type::discrete_gpu) score += 10'000'000u;
        else if (device_info.type == physical_device_type::virtual_gpu)
            score += 5'000'000u;
        else if (device_info.type == physical_device_type::integrated_gpu)
            score += 250'000u;

        const auto capabilities = self.capabilities();
        score += capabilities.limits.max_image_dimension_1D;
        score += capabilities.limits.max_image_dimension_2D;
        score += capabilities.limits.max_image_dimension_3D;
        score += capabilities.limits.max_image_dimension_cube;
        score += capabilities.limits.max_uniform_buffer_range;
        score += device_info.api_major_version * 10'000'000u;
        score += device_info.api_minor_version * 10'000u;
        score += device_info.api_patch_version * 100u;

        if (not self.check_extension_support(raytracing_extensions)) score += 10'000'000u;

        return score;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::info(this const auto& self) noexcept -> physical_device_info {
        const auto handle     = self.handle().handle;
        const auto properties = vk::call<VkPhysicalDeviceProperties>(vkGetPhysicalDeviceProperties, handle);

        auto out = physical_device_info {};

        out.device_id = properties.deviceID;

        const auto device_name_size = std::char_traits<char>::length(properties.deviceName);
        out.device_name.resize(device_name_size);
        stdr::copy(string_view { properties.deviceName, device_name_size }, std::begin(out.device_name));

        out.vendor_id   = properties.vendorID;
        out.vendor_name = [&] noexcept -> string_view {
            switch (properties.vendorID) {
                case 0x1002: return "AMD";
                case 0x1010: return "ImgTex";
                case 0x10DE: return "NVidia";
                case 0x8086: return "Intel";
                case 0x5143: return "Qualcomm";
                case 0x13B5: return "ARM";
            }

            return "UNKNOWN";
        }();

        out.api_major_version = vk::version_major(properties.apiVersion);
        out.api_minor_version = vk::version_minor(properties.apiVersion);
        out.api_patch_version = vk::version_patch(properties.apiVersion);

        out.driver_major_version = vk::version_major(properties.driverVersion);
        out.driver_minor_version = vk::version_minor(properties.driverVersion);
        out.driver_patch_version = vk::version_patch(properties.driverVersion);

        stdr::copy(properties.pipelineCacheUUID, stdr::begin(out.pipeline_cache_uuid));
        out.type = as<physical_device_type>(properties.deviceType);

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::capabilities(this const auto& self) noexcept -> render_capabilities {
        const auto handle     = self.handle().handle;
        const auto properties = vk::call<VkPhysicalDeviceProperties>(vkGetPhysicalDeviceProperties, handle);
        const auto features   = vk::call<VkPhysicalDeviceFeatures>(vkGetPhysicalDeviceFeatures, handle);

        auto out = render_capabilities {};

        out.limits.max_image_dimension_1D                     = properties.limits.maxImageDimension1D;
        out.limits.max_image_dimension_2D                     = properties.limits.maxImageDimension2D;
        out.limits.max_image_dimension_3D                     = properties.limits.maxImageDimension3D;
        out.limits.max_image_dimension_cube                   = properties.limits.maxImageDimensionCube;
        out.limits.max_image_array_layers                     = properties.limits.maxImageArrayLayers;
        out.limits.max_texel_buffer_elements                  = properties.limits.maxTexelBufferElements;
        out.limits.max_uniform_buffer_range                   = properties.limits.maxUniformBufferRange;
        out.limits.max_storage_buffer_range                   = properties.limits.maxStorageBufferRange;
        out.limits.max_push_constants_size                    = properties.limits.maxPushConstantsSize;
        out.limits.max_memory_allocation_count                = properties.limits.maxMemoryAllocationCount;
        out.limits.max_sampler_allocation_count               = properties.limits.maxSamplerAllocationCount;
        out.limits.buffer_image_granularity                   = properties.limits.bufferImageGranularity;
        out.limits.sparse_address_space_size                  = properties.limits.sparseAddressSpaceSize;
        out.limits.max_bound_descriptor_sets                  = properties.limits.maxBoundDescriptorSets;
        out.limits.max_per_stage_descriptor_samplers          = properties.limits.maxPerStageDescriptorSamplers;
        out.limits.max_per_stage_descriptor_uniform_buffers   = properties.limits.maxPerStageDescriptorUniformBuffers;
        out.limits.max_per_stage_descriptor_storage_buffers   = properties.limits.maxPerStageDescriptorStorageBuffers;
        out.limits.max_per_stage_descriptor_sampled_images    = properties.limits.maxPerStageDescriptorSampledImages;
        out.limits.max_per_stage_descriptor_storage_images    = properties.limits.maxPerStageDescriptorStorageImages;
        out.limits.max_per_stage_descriptor_input_attachments = properties.limits.maxPerStageDescriptorInputAttachments;
        out.limits.max_per_stage_resources                    = properties.limits.maxPerStageResources;
        out.limits.max_descriptor_set_samplers                = properties.limits.maxDescriptorSetSamplers;
        out.limits.max_descriptor_set_uniform_buffers         = properties.limits.maxDescriptorSetUniformBuffers;
        out.limits.max_descriptor_set_uniform_buffers_dynamic = properties.limits.maxDescriptorSetUniformBuffersDynamic;
        out.limits.max_descriptor_set_storage_buffers         = properties.limits.maxDescriptorSetStorageBuffers;
        out.limits.max_descriptor_set_storage_buffers_dynamic = properties.limits.maxDescriptorSetStorageBuffersDynamic;
        out.limits.max_descriptor_set_sampled_images          = properties.limits.maxDescriptorSetSampledImages;
        out.limits.max_descriptor_set_storage_images          = properties.limits.maxDescriptorSetStorageImages;
        out.limits.max_descriptor_set_input_attachments       = properties.limits.maxDescriptorSetInputAttachments;
        out.limits.max_vertex_input_attributes                = properties.limits.maxVertexInputAttributes;
        out.limits.max_vertex_input_bindings                  = properties.limits.maxVertexInputBindings;
        out.limits.max_vertex_input_attribute_offset          = properties.limits.maxVertexInputAttributeOffset;
        out.limits.max_vertex_input_binding_stride            = properties.limits.maxVertexInputBindingStride;
        out.limits.max_vertex_output_components               = properties.limits.maxVertexOutputComponents;
        out.limits.max_tessellation_generation_level          = properties.limits.maxTessellationGenerationLevel;
        out.limits.max_tessellation_patch_size                = properties.limits.maxTessellationPatchSize;
        out.limits.max_tessellation_control_per_vertex_input_components
          = properties.limits.maxTessellationControlPerVertexInputComponents;
        out.limits.max_tessellation_control_per_vertex_output_components
          = properties.limits.maxTessellationControlPerVertexOutputComponents;
        out.limits.max_tessellation_control_per_patch_output_components
          = properties.limits.maxTessellationControlPerPatchOutputComponents;
        out.limits.max_tessellation_control_total_output_components
          = properties.limits.maxTessellationControlTotalOutputComponents;
        out.limits.max_tessellation_evaluation_input_components  = properties.limits.maxTessellationEvaluationInputComponents;
        out.limits.max_tessellation_evaluation_output_components = properties.limits.maxTessellationEvaluationOutputComponents;
        out.limits.max_geometry_shader_invocations               = properties.limits.maxGeometryShaderInvocations;
        out.limits.max_geometry_input_components                 = properties.limits.maxGeometryInputComponents;
        out.limits.max_geometry_output_components                = properties.limits.maxGeometryOutputComponents;
        out.limits.max_geometry_output_vertices                  = properties.limits.maxGeometryOutputVertices;
        out.limits.max_geometry_total_output_components          = properties.limits.maxGeometryTotalOutputComponents;
        out.limits.max_fragment_input_components                 = properties.limits.maxFragmentInputComponents;
        out.limits.max_fragment_output_attachments               = properties.limits.maxFragmentOutputAttachments;
        out.limits.max_fragment_dual_src_attachments             = properties.limits.maxFragmentDualSrcAttachments;
        out.limits.max_fragment_combined_output_resources        = properties.limits.maxFragmentCombinedOutputResources;
        out.limits.max_compute_shared_memory_size                = properties.limits.maxComputeSharedMemorySize;
        stdr::copy(properties.limits.maxComputeWorkGroupCount, stdr::begin(out.limits.max_compute_work_group_count));
        out.limits.max_compute_work_group_invocations = properties.limits.maxComputeWorkGroupInvocations;
        stdr::copy(properties.limits.maxComputeWorkGroupSize, stdr::begin(out.limits.max_compute_work_group_size));
        out.limits.sub_pixel_precision_bits     = properties.limits.subPixelPrecisionBits;
        out.limits.sub_texel_precision_bits     = properties.limits.subTexelPrecisionBits;
        out.limits.mipmap_precision_bits        = properties.limits.mipmapPrecisionBits;
        out.limits.max_draw_indexed_index_value = properties.limits.maxDrawIndexedIndexValue;
        out.limits.max_draw_indirect_count      = properties.limits.maxDrawIndirectCount;
        out.limits.max_sampler_lod_bias         = properties.limits.maxSamplerLodBias;
        out.limits.max_sampler_anisotropy       = properties.limits.maxSamplerAnisotropy;
        out.limits.max_viewports                = properties.limits.maxViewports;
        stdr::copy(properties.limits.maxViewportDimensions, stdr::begin(out.limits.max_viewport_dimensions));
        stdr::copy(properties.limits.viewportBoundsRange, stdr::begin(out.limits.viewport_bounds_range));
        out.limits.viewport_sub_pixel_bits             = properties.limits.viewportSubPixelBits;
        out.limits.min_memory_map_alignment            = properties.limits.minMemoryMapAlignment;
        out.limits.min_texel_buffer_offset_alignment   = properties.limits.minTexelBufferOffsetAlignment;
        out.limits.min_uniform_buffer_offset_alignment = properties.limits.minUniformBufferOffsetAlignment;
        out.limits.min_storage_buffer_offset_alignment = properties.limits.minStorageBufferOffsetAlignment;
        out.limits.min_texel_offset                    = properties.limits.minTexelOffset;
        out.limits.max_texel_offset                    = properties.limits.maxTexelOffset;
        out.limits.min_texel_gather_offset             = properties.limits.minTexelGatherOffset;
        out.limits.max_texel_gather_offset             = properties.limits.maxTexelGatherOffset;
        out.limits.min_interpolation_offset            = properties.limits.minInterpolationOffset;
        out.limits.max_interpolation_offset            = properties.limits.maxInterpolationOffset;
        out.limits.sub_pixel_interpolation_offset_bits = properties.limits.subPixelInterpolationOffsetBits;
        out.limits.max_framebuffer_width               = properties.limits.maxFramebufferWidth;
        out.limits.max_framebuffer_height              = properties.limits.maxFramebufferHeight;
        out.limits.max_framebuffer_layers              = properties.limits.maxFramebufferLayers;
        out.limits.framebuffer_color_sample_counts     = as<sample_count_flag>(properties.limits.framebufferColorSampleCounts);
        out.limits.framebuffer_depth_sample_counts     = as<sample_count_flag>(properties.limits.framebufferDepthSampleCounts);
        out.limits.framebuffer_stencil_sample_counts   = as<sample_count_flag>(properties.limits.framebufferStencilSampleCounts);
        out.limits.framebuffer_no_attachments_sample_counts = as<
          sample_count_flag>(properties.limits.framebufferNoAttachmentsSampleCounts);
        out.limits.max_color_attachments               = properties.limits.maxColorAttachments;
        out.limits.sampled_image_color_sample_counts   = as<sample_count_flag>(properties.limits.sampledImageColorSampleCounts);
        out.limits.sampled_image_integer_sample_counts = as<sample_count_flag>(properties.limits.sampledImageIntegerSampleCounts);
        out.limits.sampled_image_depth_sample_counts   = as<sample_count_flag>(properties.limits.sampledImageDepthSampleCounts);
        out.limits.sampled_image_stencil_sample_counts = as<sample_count_flag>(properties.limits.sampledImageStencilSampleCounts);
        out.limits.storage_image_sample_counts         = as<sample_count_flag>(properties.limits.storageImageSampleCounts);
        out.limits.max_sample_mask_words               = properties.limits.maxSampleMaskWords;
        out.limits.timestamp_compute_and_engine        = properties.limits.timestampComputeAndGraphics;
        out.limits.timestamp_period                    = properties.limits.timestampPeriod;
        out.limits.max_clip_distances                  = properties.limits.maxClipDistances;
        out.limits.max_cull_distances                  = properties.limits.maxCullDistances;
        out.limits.max_combined_clip_and_cull_distances = properties.limits.maxCombinedClipAndCullDistances;
        out.limits.discrete_queue_priorities            = properties.limits.discreteQueuePriorities;
        stdr::copy(properties.limits.pointSizeRange, stdr::begin(out.limits.point_size_range));
        stdr::copy(properties.limits.lineWidthRange, stdr::begin(out.limits.line_width_range));
        out.limits.point_size_granularity                  = properties.limits.pointSizeGranularity;
        out.limits.line_width_granularity                  = properties.limits.lineWidthGranularity;
        out.limits.strict_lines                            = properties.limits.strictLines;
        out.limits.standard_sample_locations               = properties.limits.standardSampleLocations;
        out.limits.optimal_buffer_copy_offset_alignment    = properties.limits.optimalBufferCopyOffsetAlignment;
        out.limits.optimal_buffer_copy_row_pitch_alignment = properties.limits.optimalBufferCopyRowPitchAlignment;
        out.limits.non_coherent_atom_size                  = properties.limits.nonCoherentAtomSize;

        out.features.robust_buffer_access                         = features.robustBufferAccess;
        out.features.full_draw_index_uint32                       = features.fullDrawIndexUint32;
        out.features.image_cube_array                             = features.imageCubeArray;
        out.features.independent_blend                            = features.independentBlend;
        out.features.geometry_shader                              = features.geometryShader;
        out.features.tessellation_shader                          = features.tessellationShader;
        out.features.sampler_rate_shading                         = features.sampleRateShading;
        out.features.dual_src_blend                               = features.dualSrcBlend;
        out.features.logic_op                                     = features.logicOp;
        out.features.multi_draw_indirect                          = features.multiDrawIndirect;
        out.features.draw_indirect_first_instance                 = features.drawIndirectFirstInstance;
        out.features.depth_clamp                                  = features.depthClamp;
        out.features.depth_bias_clamp                             = features.depthBiasClamp;
        out.features.fill_mode_non_solid                          = features.fillModeNonSolid;
        out.features.depth_bounds                                 = features.depthBounds;
        out.features.wide_lines                                   = features.wideLines;
        out.features.large_points                                 = features.largePoints;
        out.features.alpha_to_one                                 = features.alphaToOne;
        out.features.multi_viewport                               = features.multiViewport;
        out.features.sampler_anisotropy                           = features.samplerAnisotropy;
        out.features.texture_compression_etc2                     = features.textureCompressionETC2;
        out.features.texture_compression_astc_ldr                 = features.textureCompressionASTC_LDR;
        out.features.texture_compression_bc                       = features.textureCompressionBC;
        out.features.occlusion_query_precise                      = features.occlusionQueryPrecise;
        out.features.pipeline_statistics_query                    = features.pipelineStatisticsQuery;
        out.features.vertex_pipeline_stores_and_atomics           = features.vertexPipelineStoresAndAtomics;
        out.features.fragment_stores_and_atomics                  = features.fragmentStoresAndAtomics;
        out.features.shader_tessellation_and_geometry_point_size  = features.shaderTessellationAndGeometryPointSize;
        out.features.shader_image_gather_extended                 = features.shaderImageGatherExtended;
        out.features.shader_storage_image_extended_formats        = features.shaderStorageImageExtendedFormats;
        out.features.shader_storage_image_multisample             = features.shaderStorageImageMultisample;
        out.features.shader_storage_image_read_without_format     = features.shaderStorageImageReadWithoutFormat;
        out.features.shader_storage_image_write_without_format    = features.shaderStorageImageWriteWithoutFormat;
        out.features.shader_uniform_buffer_array_dynamic_indexing = features.shaderUniformBufferArrayDynamicIndexing;
        out.features.shader_sampled_image_array_dynamic_indexing  = features.shaderSampledImageArrayDynamicIndexing;
        out.features.shader_storage_buffer_array_dynamic_indexing = features.shaderStorageBufferArrayDynamicIndexing;
        out.features.shader_storage_image_array_dynamic_indexing  = features.shaderStorageImageArrayDynamicIndexing;
        out.features.shader_clip_distance                         = features.shaderClipDistance;
        out.features.shader_cull_distance                         = features.shaderCullDistance;
        out.features.shader_float_64                              = features.shaderFloat64;
        out.features.shader_int_64                                = features.shaderInt64;
        out.features.shader_int_16                                = features.shaderInt16;
        out.features.shader_resource_residency                    = features.shaderResourceResidency;
        out.features.shader_resource_min_lod                      = features.shaderResourceMinLod;
        out.features.sparse_binding                               = features.sparseBinding;
        out.features.sparse_residency_buffer                      = features.sparseResidencyBuffer;
        out.features.sparse_residency_image_2D                    = features.sparseResidencyImage2D;
        out.features.sparse_residency_image_3D                    = features.sparseResidencyImage3D;
        out.features.sparse_residency_2_samples                   = features.sparseResidency2Samples;
        out.features.sparse_residency_4_samples                   = features.sparseResidency4Samples;
        out.features.sparse_residency_8_samples                   = features.sparseResidency8Samples;
        out.features.sparse_residency_16_samples                  = features.sparseResidency16Samples;
        out.features.sparse_residency_aliased                     = features.sparseResidencyAliased;
        out.features.variable_multisample_rate                    = features.variableMultisampleRate;
        out.features.inherited_queries                            = features.inheritedQueries;

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::format_properties(this const auto& self, pixel_format format) noexcept
      -> stormkit::gpu::format_properties {
        const auto handle = self.handle().handle;

        auto vk_properties = VkFormatProperties {};
        vk::call(vkGetPhysicalDeviceFormatProperties, handle, vk::to_vk<VkFormat>(format), &vk_properties);

        return as<stormkit::gpu::format_properties>(vk_properties);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::memory_properties(this const auto& self) noexcept -> dynarray<memory_property_flag> {
        const auto handle               = self.handle().handle;
        const auto vk_memory_properties = vk::call<VkPhysicalDeviceMemoryProperties>(vkGetPhysicalDeviceMemoryProperties, handle);

        auto out = dynarray<memory_property_flag> {};
        out.resize(vk_memory_properties.memoryTypeCount);
        for (auto i = 0_u32; i < vk_memory_properties.memoryTypeCount; ++i)
            out[i] = as<memory_property_flag>(vk_memory_properties.memoryTypes[i].propertyFlags);

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::queue_families(this const auto& self) noexcept -> dynarray<queue_family> {
        const auto handle = self.handle().handle;
        return transform(vk::enumerate<VkQueueFamilyProperties>(vkGetPhysicalDeviceQueueFamilyProperties, handle),
                         [](const auto& family) static noexcept {
                             return queue_family { .flags = as<queue_flag>(family.queueFlags), .count = family.queueCount };
                         });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto physical_device_interface::extensions(this const auto& self) noexcept -> dynarray<string> {
        const auto handle = self.handle().handle;
        const auto out    = vk::enumerate_checked<VkExtensionProperties>(vkEnumerateDeviceExtensionProperties, handle, nullptr);

        ensures(out.has_value(), "failed to enumerate the physical device extensions");

        return transform(out.value(), [](const auto& extension) static noexcept {
            const auto size = std::char_traits<char>::length(extension.extensionName);
            return string { extension.extensionName, size };
        });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto physical_device_interface::instance(this const auto& self) noexcept -> VkInstance {
        return self.handle().instance;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto instance_interface::supported_extensions(this const auto& self) noexcept -> dynarray<string> {
        const auto out = vk::enumerate_checked<VkExtensionProperties>(vkEnumerateInstanceExtensionProperties, nullptr);

        ensures(out.has_value(), "failed to enumerate the instance extensions");

        return transform(out.value(), [](const auto& extension) static noexcept {
            const auto size = std::char_traits<char>::length(extension.extensionName);
            return string { extension.extensionName, size };
        });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto instance_interface::supported_layers(this const auto& self) noexcept -> dynarray<string> {
        const auto out = vk::enumerate_checked<VkLayerProperties>(vkEnumerateInstanceLayerProperties);

        ensures(out.has_value(), "failed to enumerate the instance layers");

        return transform(out.value(), [](const auto& layer) static noexcept {
            const auto size = std::char_traits<char>::length(layer.layerName);
            return string { layer.layerName, size };
        });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto instance_interface::physical_devices(this const auto& self) noexcept -> dynarray<view::physical_device> {
        const auto handle  = self.handle();
        const auto devices = vk::enumerate_checked<VkPhysicalDevice>(vkEnumeratePhysicalDevices, handle);

        ensures(devices.has_value(), "failed to enumerate the physical devices");

        auto out = dynarray<view::physical_device> {};
        for (const auto& device : devices.value())
            out.emplace_back(view::physical_device {
              instance_handle<VkPhysicalDevice> { .instance = handle, .handle = device }
            });

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<typename CharT, cmeta::format_context FormatContext>
    constexpr auto tag_invoke(format_as_fn<CharT>, const view::physical_device& physical_device, FormatContext& ctx) noexcept
      -> decltype(ctx.out()) {
        const auto info = physical_device.info();

        return std::format_to(ctx.out(),
                              "physical_device[name: {}, vendor: {}, id: {}, vulkan: {}.{}.{}, driver version: "
                              "{}.{}.{}]",
                              info.device_name,
                              info.vendor_name,
                              info.device_id,
                              info.api_major_version,
                              info.api_minor_version,
                              info.api_patch_version,
                              info.driver_major_version,
                              info.driver_minor_version,
                              info.driver_patch_version);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const instance& value) noexcept -> view::instance {
        return view::instance { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::instance& value) noexcept -> view::instance {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::physical_device& value) noexcept -> view::physical_device {
        return value;
    }
} // namespace stormkit::gpu
