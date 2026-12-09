// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/platform_macro.hpp>

#include <stormkit/wsi/api.hpp>

export module stormkit.wsi:monitor;

import std;

import stormkit.core;
import stormkit.math.extent;

export {
    namespace stormkit::wsi {
        struct monitor {
            enum class flag {
                none = 0,
                primary,
            };

            flag   flags = flag::none;
            string name;

            dynarray<math::uextent2> extents;
            u32                      scale_factor = 1;

            [[nodiscard]]
            constexpr auto operator<=>(const monitor& other) const noexcept -> std::strong_ordering;

            [[nodiscard]]
            constexpr auto operator==(const monitor& other) const noexcept -> bool;

            void* native_handle = nullptr;
        };

        [[nodiscard]]
        constexpr auto tag_invoke(as_fn<string_view>,
                                  monitor::flag flags,
                                  source_location_arg = std::source_location::current()) noexcept -> string_view;

        template<typename CharT>
        constexpr auto tag_invoke(format_as_fn<CharT>, const monitor& monitor, meta::format_context auto& ctx) noexcept
          -> decltype(ctx.out());

        [[nodiscard]]
        STORMKIT_WSI_API auto get_monitors(bool update = false) noexcept -> core::system_result<array_view<const monitor>>;

        [[nodiscard]]
        STORMKIT_WSI_API auto get_primary_monitor() noexcept -> core::system_result<std::reference_wrapper<const monitor>>;
    } // namespace stormkit::wsi

    template<>
    inline constexpr auto stormkit::core::meta::flag_trait<stormkit::wsi::monitor::flag> = true;
} // namespace stormkit::wsi

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stormkit::wsi {
    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_PURE
    constexpr auto monitor::operator<=>(const monitor& other) const noexcept -> std::strong_ordering {
        if (auto ret = flags <=> other.flags; ret != 0) return ret;

#if STORMKIT_COMPILER_IS_CLANG
        if (auto ret = name.compare(other.name); ret != 0) {
            if (ret < 0) return std::strong_ordering::less;
            else if (ret > 0)
                return std::strong_ordering::greater;
        }
#else
        if (auto ret = name <=> other.name; ret != 0) return ret;
#endif

        if (auto ret = std::size(extents) <=> std::size(other.extents); ret != 0) return ret;

        for (auto i : range(std::size(extents))) {
            if (auto ret = as<u32>(extents[i]->width) <=> as<u32>(other.extents[i]->width); ret != 0) return ret;
            if (auto ret = as<u32>(extents[i]->height) <=> as<u32>(other.extents[i]->height); ret != 0) return ret;
        }

        return std::strong_ordering::equal;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_PURE
    constexpr auto monitor::operator==(const monitor& other) const noexcept -> bool {
        if (flags != other.flags) return false;
        if (name != other.name) return false;
        if (std::size(extents) != std::size(other.extents)) return false;
        for (auto i : range(std::size(extents))) {
            if (extents[i]->width != other.extents[i]->width) return false;
            if (extents[i]->height != other.extents[i]->height) return false;
        }

        return true;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE STORMKIT_CONST
    constexpr auto tag_invoke(as_fn<string_view>, monitor::flag flags, source_location_arg) noexcept -> string_view {
        switch (flags) {
            case monitor::flag::none: return "monitor::flag::none";
            case monitor::flag::primary: return "monitor::flag::primary";
            default: break;
        }

        std::unreachable();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<typename CharT>
    STORMKIT_FORCE_INLINE
    constexpr auto tag_invoke(format_as_fn<CharT>, const monitor& monitor, meta::format_context auto& ctx) noexcept
      -> decltype(ctx.out()) {
        return std::format_to(ctx.out(),
                              "[monitor name: {}, flags: {}, extents: {}, scale_factor: {}]",
                              monitor.name,
                              monitor.flags,
                              monitor.extents,
                              monitor.scale_factor);
    }
} // namespace stormkit::wsi
