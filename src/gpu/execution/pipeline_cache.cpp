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
import stormkit.core.hash.crc;
import stormkit.log;

namespace stdr  = std::ranges;
namespace stdfs = std::filesystem;

namespace stormkit::gpu {
    namespace {
        constexpr auto MAGIC   = u32 { 0xDEADBEEF };
        constexpr auto VERSION = u32 { 1u };

        struct cache_guard {
            u32   magic;
            usize data_size;
            u64   data_hash;
        };

        struct cache_infos {
            u32 version;
            u64 vendor_id;
            u64 device_id;
        };

        /////////////////////////////////////
        /////////////////////////////////////
        auto create_pipeline_cache(view::device device, const void* data, usize size) noexcept -> expected<VkPipelineCache> {
            const auto element = device.handle();

            const auto vk_create_info = VkPipelineCacheCreateInfo {
                .sType           = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
                .pNext           = nullptr,
                .flags           = 0,
                .initialDataSize = as<usize>(size),
                .pInitialData    = data,
            };

            return vk::call_checked<
              VkPipelineCache>(element.table->vkCreatePipelineCache, element.device, &vk_create_info, nullptr);
        }
    } // namespace

    /////////////////////////////////////
    /////////////////////////////////////
    pipeline_cache::pipeline_cache(pipeline_cache_handle handle) noexcept : owned<pipeline_cache_trait> { handle } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_cache::do_create(view::device                 device,
                                   view::physical_device        physical_device,
                                   const std::filesystem::path& filepath) noexcept -> expected<pipeline_cache_handle> {
        const auto element = device.handle();
        const auto info    = physical_device.info();

        auto out = pipeline_cache_handle {};

        if (not stdfs::exists(filepath)) {
            TryTo(handle, create_pipeline_cache(device, nullptr, 0u));
            out.handle = handle;
        } else {
            auto guard = cache_guard {};
            auto infos = cache_infos {};
            auto uuid  = array<u8, VK_UUID_SIZE> {};

            TryToTransform(raw, io::readfile(filepath), [](const auto&) noexcept { return result::error_unknown; });

            ensures(raw.size() >= sizeof(guard) + sizeof(infos) + sizeof(uuid), "pipeline cache file is truncated!");

            std::memcpy(&guard, raw.data(), sizeof(guard));
            std::memcpy(&infos, raw.data() + sizeof(guard), sizeof(infos));
            std::memcpy(uuid.data(), raw.data() + sizeof(guard) + sizeof(infos), sizeof(uuid));

            const auto valid = guard.magic == MAGIC
                               and infos.version == VERSION
                               and infos.vendor_id == info.vendor_id
                               and infos.device_id == info.device_id
                               and stdr::equal(uuid, info.pipeline_cache_uuid);

            if (not valid) {
                TryTo(handle, create_pipeline_cache(device, nullptr, 0u));
                out.handle = handle;
            } else {
                const auto data_size = guard.data_size;

                ensures(raw.size() == sizeof(guard) + sizeof(infos) + sizeof(uuid) + data_size,
                        "pipeline cache file is corrupted!");

                const auto data = array_view<const std::byte> { raw.data() + sizeof(guard) + sizeof(infos) + sizeof(uuid),
                                                                data_size };

                ensures(guard.data_hash == as<u64>(core::hash::crc64(data)), "pipeline cache data hash mismatch!");

                TryTo(handle,
                      create_pipeline_cache(device, raw.data() + sizeof(guard) + sizeof(infos) + sizeof(uuid), data_size));
                out.handle = handle;
            }
        }

        out.device = element.device;
        out.table  = element.table;

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_cache::create_from_file(view::device                 device,
                                          view::physical_device        physical_device,
                                          const std::filesystem::path& filepath) noexcept -> expected<pipeline_cache> {
        TryTo(handle, do_create(device, physical_device, filepath));

        auto out          = pipeline_cache { std::move(handle) };
        out.m_path        = filepath;
        out.m_device_info = physical_device.info();

        return expected<pipeline_cache> { std::in_place, std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_cache::allocate_from_file(view::device                 device,
                                            view::physical_device        physical_device,
                                            const std::filesystem::path& filepath) noexcept
      -> expected<heap_ptr<pipeline_cache>> {
        TryTo(handle, do_create(device, physical_device, filepath));

        auto out           = allocate_unsafe<pipeline_cache>(std::move(handle));
        out->m_path        = filepath;
        out->m_device_info = physical_device.info();

        return { std::move(out) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_cache::save_cache() noexcept -> expected<void> {
        const auto element = handle();
        const auto info    = m_device_info;

        auto size = usize { 0u };
        Try(vk::call_checked(element.table->vkGetPipelineCacheData, element.device, element.handle, &size, nullptr));

        auto data = dynarray<std::byte> {};
        data.resize(size);

        Try(vk::call_checked(element.table->vkGetPipelineCacheData, element.device, element.handle, &size, stdr::data(data)));

        auto guard = cache_guard {
            .magic     = MAGIC,
            .data_size = data.size(),
            .data_hash = as<u64>(core::hash::crc64(data)),
        };

        auto infos = cache_infos {
            .version   = VERSION,
            .vendor_id = info.vendor_id,
            .device_id = info.device_id,
        };

        auto raw = dynarray<std::byte> {};
        raw.resize(sizeof(guard) + sizeof(infos) + sizeof(info.pipeline_cache_uuid) + data.size());

        std::memcpy(raw.data(), &guard, sizeof(guard));
        std::memcpy(raw.data() + sizeof(guard), &infos, sizeof(infos));
        std::memcpy(raw.data() + sizeof(guard) + sizeof(infos),
                    info.pipeline_cache_uuid.data(),
                    sizeof(info.pipeline_cache_uuid));
        std::memcpy(raw.data() + sizeof(guard) + sizeof(infos) + sizeof(info.pipeline_cache_uuid), data.data(), data.size());

        TryTransform(io::writefile(m_path, raw), [](const auto&) noexcept { return result::error_unknown; });

        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto pipeline_cache::path() const noexcept -> const std::filesystem::path& {
        return m_path;
    }
} // namespace stormkit::gpu
