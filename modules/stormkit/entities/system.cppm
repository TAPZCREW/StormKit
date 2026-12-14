// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/entities/api.hpp>

export module stormkit.entities:system;

import std;

import stormkit.core;

import :base;

export namespace stormkit::ecs {
    class STORMKIT_ENTITIES_API system {
      public:
        using component_ids = dynarray<component_id>;

        using pre_update_cb          = std23::move_only_function<void(entity_manager&, array_view<const entity>)>;
        using update_cb              = std23::move_only_function<void(entity_manager&, fsecond, array_view<const entity>)>;
        using post_update_cb         = std23::move_only_function<void(entity_manager&, array_view<const entity>)>;
        using on_message_received_cb = std23::move_only_function<void(entity_manager&, const message&, array_view<const entity>)>;

        struct closures {
            pre_update_cb          pre_update = monadic::noop();
            update_cb              update;
            post_update_cb         post_update         = monadic::noop();
            on_message_received_cb on_message_received = monadic::noop();
        };

        system(string name, component_ids components, closures&& closures) noexcept;

        system(const system&)                    = delete;
        auto operator=(const system&) -> system& = delete;

        system(system&&) noexcept;
        auto operator=(system&&) noexcept -> system&;

        ~system() noexcept;

        [[nodiscard]]
        auto name() const noexcept -> const string&;
        [[nodiscard]]
        auto components_used() const noexcept -> const component_ids&;

      private:
        auto add_entity(entity e) noexcept -> void;
        auto remove_entity(entity e) noexcept -> void;
        auto clear_entities() noexcept -> void;

        auto pre_update(entity_manager&) noexcept -> void;
        auto update(entity_manager&, fsecond) noexcept -> void;
        auto post_update(entity_manager&) noexcept -> void;

        auto on_message_received(entity_manager&, const message&) noexcept -> void;

        string name_;

        component_ids types_;

        closures closures_;

        dynarray<entity> entities_;

        friend class entity_manager;
    };
} // namespace stormkit::ecs

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::name() const noexcept -> const string& {
        return name_;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::components_used() const noexcept -> const component_ids& {
        return types_;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::clear_entities() noexcept -> void {
        entities_.clear();
    }
} // namespace stormkit::ecs
