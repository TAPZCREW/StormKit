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

export module stormkit.gpu.execution:descriptors;

import std;

import stormkit.core;
import stormkit.gpu.core;
import stormkit.gpu.resource;

namespace stdr = std::ranges;

namespace cmeta    = stormkit::core::meta;
namespace cmonadic = stormkit::core::monadic;

namespace stormkit::gpu {
    export {
        struct buffer_descriptor {
            descriptor_type    type    = descriptor_type::uniform_buffer;
            u32                binding = 0u;
            view::buffer       buffer;
            std::optional<u32> range  = std::nullopt;
            u32                offset = 0u;
        };

        struct image_descriptor {
            descriptor_type  type    = descriptor_type::combined_image_sampler;
            u32              binding = 0u;
            image_layout     layout  = image_layout::undefined;
            view::image_view image_view;
            view::sampler    sampler;
        };

        using descriptor = std::variant<buffer_descriptor, image_descriptor>;

        struct descriptor_set_layout_binding {
            u32               binding          = 0u;
            descriptor_type   type             = descriptor_type::uniform_buffer;
            shader_stage_flag stages           = shader_stage_flag::none;
            usize             descriptor_count = 1u;
        };

        struct descriptor_pool_size {
            descriptor_type type             = descriptor_type::uniform_buffer;
            u32             descriptor_count = 1u;
        };

        struct descriptor_set_layout_payload final {
            const dynarray<descriptor_set_layout_binding>* bindings = nullptr;
            usize                                          count    = 0;
        };

        using descriptor_set_handle        = device_handle<VkDescriptorSet>;
        using descriptor_set_layout_handle = payload_device_handle<VkDescriptorSetLayout, descriptor_set_layout_payload>;
        using descriptor_pool_handle       = device_handle<VkDescriptorPool>;

        struct descriptor_set_interface: gpu_object_interface {
            auto update(this const auto& self, array_view<const descriptor> descriptors) noexcept -> void;
        };

        struct descriptor_set_layout_interface: gpu_object_interface {
            [[nodiscard]]
            constexpr auto bindings(this const auto& self) noexcept -> array_view<const descriptor_set_layout_binding>;
        };

        struct descriptor_pool_interface: gpu_object_interface {};

        inline constexpr auto destroy_descriptor_set_layout = +[](const descriptor_set_layout_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE)
                handle.table->vkDestroyDescriptorSetLayout(handle.device, handle.handle, nullptr);
        };

        inline constexpr auto destroy_descriptor_pool = +[](const descriptor_pool_handle& handle) noexcept {
            if (handle.handle != VK_NULL_HANDLE) handle.table->vkDestroyDescriptorPool(handle.device, handle.handle, nullptr);
        };

        using descriptor_set_trait = gpu_object_trait<descriptor_set_handle,
                                                      noop_deleter<descriptor_set_handle>,
                                                      descriptor_set_interface>;

        using descriptor_set_layout_trait = gpu_object_trait<descriptor_set_layout_handle,
                                                             destroy_descriptor_set_layout,
                                                             descriptor_set_layout_interface>;

        using descriptor_pool_trait = gpu_object_trait<descriptor_pool_handle,
                                                       destroy_descriptor_pool,
                                                       descriptor_pool_interface>;

        namespace view {
            using descriptor_set        = core::view<descriptor_set_trait>;
            using descriptor_set_layout = core::view<descriptor_set_layout_trait>;
            using descriptor_pool       = core::view<descriptor_pool_trait>;
        } // namespace view

        class STORMKIT_GPU_API descriptor_set: public owned<descriptor_set_trait> {
          public:
            [[nodiscard]]
            static auto create(view::descriptor_pool pool, view::descriptor_set_layout layout) noexcept
              -> expected<descriptor_set>;

            [[nodiscard]]
            static auto create_many(view::descriptor_pool pool, usize count, view::descriptor_set_layout layout) noexcept
              -> expected<dynarray<descriptor_set>>;

            [[nodiscard]]
            static auto allocate(view::descriptor_pool pool, view::descriptor_set_layout layout) noexcept
              -> expected<heap_ptr<descriptor_set>>;

            [[nodiscard]]
            static auto allocate_many(view::descriptor_pool pool, usize count, view::descriptor_set_layout layout) noexcept
              -> expected<dynarray<heap_ptr<descriptor_set>>>;

          private:
            descriptor_set(descriptor_set_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        class STORMKIT_GPU_API descriptor_set_layout: public owned<descriptor_set_layout_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
              -> expected<descriptor_set_layout>;

            [[nodiscard]]
            static auto allocate(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
              -> expected<heap_ptr<descriptor_set_layout>>;

          private:
            struct creation_result {
                descriptor_set_layout_handle                      handle;
                heap_ptr<dynarray<descriptor_set_layout_binding>> bindings;
            };

            static auto do_create(view::device device, array_view<const descriptor_set_layout_binding> bindings) noexcept
              -> expected<creation_result>;

            descriptor_set_layout(descriptor_set_layout_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;

            heap_ptr<dynarray<descriptor_set_layout_binding>> m_bindings;
        };

        class STORMKIT_GPU_API descriptor_pool: public owned<descriptor_pool_trait> {
          public:
            [[nodiscard]]
            static auto create(view::device device, array_view<const descriptor_pool_size> sizes, u32 max_sets) noexcept
              -> expected<descriptor_pool>;

            [[nodiscard]]
            static auto allocate(view::device device, array_view<const descriptor_pool_size> sizes, u32 max_sets) noexcept
              -> expected<heap_ptr<descriptor_pool>>;

          private:
            descriptor_pool(descriptor_pool_handle handle) noexcept;

            STORMKIT_PRIVATE_ALLOCATABLE;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_set& value) noexcept -> view::descriptor_set;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_set& value) noexcept -> view::descriptor_set;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_set_layout& value) noexcept
          -> view::descriptor_set_layout;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_set_layout& value) noexcept
          -> view::descriptor_set_layout;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_pool& value) noexcept -> view::descriptor_pool;

        [[nodiscard]]
        constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_pool& value) noexcept -> view::descriptor_pool;
    }
} // namespace stormkit::gpu

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::gpu {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto descriptor_set_interface::update(this const auto& self, array_view<const descriptor> descriptors) noexcept
      -> void {
        const auto handle = self.handle();

        auto buffers = dynarray<VkDescriptorBufferInfo> {};
        auto images  = dynarray<VkDescriptorImageInfo> {};
        auto writes  = dynarray<VkWriteDescriptorSet> {};

        buffers.reserve(descriptors.size());
        images.reserve(descriptors.size());
        writes.reserve(descriptors.size());

        for (const auto& current : descriptors) {
            cmonadic::either(
              [&](const buffer_descriptor& buffer) noexcept {
                  buffers.emplace_back(VkDescriptorBufferInfo {
                    .buffer = buffer.buffer.native_handle(),
                    .offset = buffer.offset,
                    .range  = buffer.range.value_or(VK_WHOLE_SIZE),
                  });

                  writes.emplace_back(VkWriteDescriptorSet {
                    .sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                    .pNext            = nullptr,
                    .dstSet           = handle.handle,
                    .dstBinding       = buffer.binding,
                    .dstArrayElement  = 0u,
                    .descriptorCount  = 1u,
                    .descriptorType   = vk::to_vk<VkDescriptorType>(buffer.type),
                    .pImageInfo       = nullptr,
                    .pBufferInfo      = &buffers.back(),
                    .pTexelBufferView = nullptr,
                  });
              },
              [&](const image_descriptor& image) noexcept {
                  images.emplace_back(VkDescriptorImageInfo {
                    .sampler     = image.sampler.native_handle(),
                    .imageView   = image.image_view.native_handle(),
                    .imageLayout = vk::to_vk<VkImageLayout>(image.layout),
                  });

                  writes.emplace_back(VkWriteDescriptorSet {
                    .sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                    .pNext            = nullptr,
                    .dstSet           = handle.handle,
                    .dstBinding       = image.binding,
                    .dstArrayElement  = 0u,
                    .descriptorCount  = 1u,
                    .descriptorType   = vk::to_vk<VkDescriptorType>(image.type),
                    .pImageInfo       = &images.back(),
                    .pBufferInfo      = nullptr,
                    .pTexelBufferView = nullptr,
                  });
              })(current);
        }

        vk::call(handle.table->vkUpdateDescriptorSets, handle.device, as<u32>(writes.size()), stdr::data(writes), 0u, nullptr);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    STORMKIT_FORCE_INLINE
    constexpr auto descriptor_set_layout_interface::bindings(this const auto& self) noexcept
      -> array_view<const descriptor_set_layout_binding> {
        const auto payload = self.handle().payload;

        EXPECTS(payload.bindings != nullptr);
        return array_view<const descriptor_set_layout_binding> { payload.bindings->data(), payload.count };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_set& value) noexcept -> view::descriptor_set {
        return view::descriptor_set { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_set& value) noexcept -> view::descriptor_set {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_set_layout& value) noexcept -> view::descriptor_set_layout {
        return view::descriptor_set_layout { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_set_layout& value) noexcept
      -> view::descriptor_set_layout {
        return value;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const descriptor_pool& value) noexcept -> view::descriptor_pool {
        return view::descriptor_pool { value };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    [[nodiscard]]
    constexpr auto tag_invoke(cmeta::tag<view_of>, const view::descriptor_pool& value) noexcept -> view::descriptor_pool {
        return value;
    }
} // namespace stormkit::gpu
