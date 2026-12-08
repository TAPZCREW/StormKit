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

export module stormkit.gpu.resource:shader;

import std;

import stormkit.core;
import stormkit.gpu.core;

namespace cmeta = stormkit::core::meta;

namespace stormkit::gpu {
    export {
        struct shader_payload final {
            shader_stage_flag type {};
        };

        using shader_handle = payload_device_handle<VkShaderModule, shader_payload>;

        struct shader_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto type(this const auto& self) noexcept -> shader_stage_flag;
        };

        inline constexpr auto destroy_shader = +[](const shader_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyShaderModule(handle.device, handle.handle, nullptr);
        };

        using shader_trait = gpu_object_trait<shader_handle, destroy_shader, shader_interface>;

        class STORMKIT_GPU_API shader: public owned<shader_trait> {
          public:
            [[nodiscard]]
            static auto create_from_file(view::device                 device,
                                         const std::filesystem::path& filepath,
                                         shader_stage_flag            type) noexcept -> expected<shader>;

            [[nodiscard]]
            static auto create_from_bytes(view::device device, array_view<const std::byte> data, shader_stage_flag type) noexcept
              -> expected<shader>;

            [[nodiscard]]
            static auto create_from_spirv(view::device device, array_view<const spirv_id> data, shader_stage_flag type) noexcept
              -> expected<shader>;

            [[nodiscard]]
            static auto allocate_from_file(view::device                 device,
                                           const std::filesystem::path& filepath,
                                           shader_stage_flag            type) noexcept -> expected<heap_ptr<shader>>;

            [[nodiscard]]
            static auto allocate_from_bytes(view::device                device,
                                            array_view<const std::byte> data,
                                            shader_stage_flag           type) noexcept -> expected<heap_ptr<shader>>;

            [[nodiscard]]
            static auto allocate_from_spirv(view::device device, array_view<const spirv_id> data, shader_stage_flag type) noexcept
              -> expected<heap_ptr<shader>>;

          private:
            shader(shader_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        namespace view {
            using shader = core::view<shader_trait>;
        } // namespace view

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const shader& value) noexcept -> view::shader;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::shader& value) noexcept -> view::shader;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto shader_interface::type(this const auto& self) noexcept -> shader_stage_flag {
        return self.handle().payload.type;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const shader& value) noexcept -> view::shader {
        return view::shader { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::shader& value) noexcept -> view::shader {
        return value;
    }
} // namespace stormkit::gpu
