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

module stormkit.gpu.resource;

import std;

import stormkit.core;

namespace stormkit::gpu {
    namespace {
        /////////////////////////////////////
        /////////////////////////////////////
        auto create_shader_handle(view::device device, array_view<const spirv_id> source, shader_stage_flag type) noexcept
          -> expected<shader_handle> {
            const auto element = device.handle();

            ensures(not source.empty(), "the shader source is empty!");

            const auto vk_create_info = VkShaderModuleCreateInfo {
                .sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
                .pNext    = nullptr,
                .codeSize = as<usize>(source.size_bytes()),
                .pCode    = source.data(),
            };

            auto out = shader_handle {};

            TryTo(handle,
                  vk::call_checked<
                    VkShaderModule>(element.table->vkCreateShaderModule, element.device, &vk_create_info, nullptr));
            out.handle = handle;

            out.device  = element.device;
            out.table   = element.table;
            out.payload = shader_payload { .type = type };

            return out;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        auto read_shader_source(const std::filesystem::path& filepath) noexcept -> expected<dynarray<spirv_id>> {
            expects(std::filesystem::is_regular_file(filepath), "the shader filepath is not a regular file");

            TryToTransform(bytes, io::readfile(filepath), [](const auto&) noexcept { return result::error_unknown; });

            ensures(bytes.size() % sizeof(spirv_id) == 0, "the shader source is not valid spirv data!");

            auto out = dynarray<spirv_id> {};
            out.resize(bytes.size() / sizeof(spirv_id));
            std::memcpy(out.data(), bytes.data(), bytes.size());

            return out;
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    shader::shader(shader_handle handle) noexcept : owned<shader_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::create_from_file(view::device device, const std::filesystem::path& filepath, shader_stage_flag type) noexcept
      -> expected<shader> {
        TryTo(source, read_shader_source(filepath));

        return create_from_spirv(device, source, type);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::create_from_bytes(view::device device, array_view<const std::byte> data, shader_stage_flag type) noexcept
      -> expected<shader> {
        ensures(data.size() % sizeof(spirv_id) == 0, "the shader source is not valid spirv data!");

        auto source = dynarray<spirv_id> {};
        source.resize(data.size() / sizeof(spirv_id));
        std::memcpy(source.data(), data.data(), data.size());

        return create_from_spirv(device, source, type);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::create_from_spirv(view::device device, array_view<const spirv_id> data, shader_stage_flag type) noexcept
      -> expected<shader> {
        TryTo(handle, create_shader_handle(device, data, type));
        return shader { std::move(handle) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::allocate_from_file(view::device device, const std::filesystem::path& filepath, shader_stage_flag type) noexcept
      -> expected<heap_ptr<shader>> {
        TryTo(source, read_shader_source(filepath));

        return allocate_from_spirv(device, source, type);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::allocate_from_bytes(view::device device, array_view<const std::byte> data, shader_stage_flag type) noexcept
      -> expected<heap_ptr<shader>> {
        ensures(data.size() % sizeof(spirv_id) == 0, "the shader source is not valid spirv data!");

        auto source = dynarray<spirv_id> {};
        source.resize(data.size() / sizeof(spirv_id));
        std::memcpy(source.data(), data.data(), data.size());

        return allocate_from_spirv(device, source, type);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto shader::allocate_from_spirv(view::device device, array_view<const spirv_id> data, shader_stage_flag type) noexcept
      -> expected<heap_ptr<shader>> {
        TryTo(handle, create_shader_handle(device, data, type));
        return { allocate_unsafe<shader>(std::move(handle)) };
    }
} // namespace stormkit::gpu
