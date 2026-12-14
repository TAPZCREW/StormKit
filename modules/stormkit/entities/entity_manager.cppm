// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

#include <stormkit/entities/api.hpp>

export module stormkit.entities:entity_manager;

import std;

import stormkit.core;

import :base;
import :meta;
import :message;
import :system;
import :view;

namespace stdr = std::ranges;
namespace stdv = std::views;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::ecs {
    class STORMKIT_ENTITIES_API entity_manager {
      public:
        using delete_cb   = std23::move_only_function<void(byte*)>;
        using relocate_cb = std23::move_only_function<void(byte*, byte*)>;

        entity_manager() noexcept;
        ~entity_manager() noexcept;

        entity_manager(const entity_manager&)                    = delete;
        auto operator=(const entity_manager&) -> entity_manager& = delete;

        entity_manager(entity_manager&&) noexcept;
        auto operator=(entity_manager&&) noexcept -> entity_manager&;

        auto make_entity() noexcept -> entity;
        auto destroy_entity(entity entity) noexcept -> void;
        auto destroy_all_entities() noexcept -> void;
        auto has_entity(entity entity) const noexcept -> bool;

        template<meta::is_component T>
        auto add_component(entity entity, T&& component) noexcept -> cmeta::to_plain_type<T>&;

        auto destroy_component(entity entity, string_view name) noexcept -> void;
        auto destroy_component(entity entity, component_id type) noexcept -> void;

        template<meta::component_with_static_type T>
        auto has_component(entity entity) const noexcept -> bool;
        auto has_component(entity entity, string_view name) const noexcept -> bool;
        auto has_component(entity entity, component_id type) const noexcept -> bool;

        auto entities() const noexcept -> const dynarray<entity>&;

        auto entities_with_component(component_id type) const noexcept -> dynarray<entity>;
        auto entities_with_component(string_view name) const noexcept -> dynarray<entity>;

        template<meta::component_with_static_type T, class Self>
        auto get_component(this Self& self, entity entity) noexcept -> cmeta::forward_const_to<Self, T>&;
        template<meta::is_component T, class Self>
        auto get_component(this Self& self, entity entity, component_id) noexcept -> cmeta::forward_const_to<Self, T>&;
        template<meta::is_component T, class Self>
        auto get_component(this Self& self, entity entity, string_view) noexcept -> cmeta::forward_const_to<Self, T>&;

        template<meta::component_with_static_type T, class Self>
        auto components_of_type(this Self& self) noexcept -> component_view<cmeta::forward_const_to<Self, T>>;
        template<meta::is_component T, class Self>
        auto components_of_type(this Self& self, component_id) noexcept -> component_view<cmeta::forward_const_to<Self, T>>;
        template<meta::is_component T, class Self>
        auto components_of_type(this Self& self, string_view) noexcept -> component_view<cmeta::forward_const_to<Self, T>>;

        auto components_types_of(entity entity) const noexcept -> dynarray<component_id>;

        template<meta::system_type T>
        auto add_system(string name, system::component_ids types, T& sys) noexcept -> system&;
        auto add_system(string name, system::component_ids types, system::closures&& closures) noexcept -> system&;
        auto has_system(string_view name) const noexcept -> bool;
        auto remove_system(string_view name) noexcept -> void;

        template<class Self>
        auto systems(this Self& self) noexcept -> system_view<cmeta::forward_const_to<Self, system>>;

        template<class Self>
        auto get_system(this Self& self, string_view name) noexcept -> cmeta::forward_const_to<Self, system>&;

        auto flush() noexcept -> void;
        auto step(fsecond delta) noexcept -> void;

        auto entity_count() const noexcept -> usize;

        auto add_raw_component(entity                 entity,
                               component_id           type,
                               array_view<const byte> component,
                               delete_cb              delete_func,
                               usize                  alignment = alignof(std::max_align_t)) noexcept -> array_view<byte>;

        template<class Self>
        auto get_raw_component(this Self& self, entity entity, component_id type) noexcept
          -> array_view<cmeta::forward_const_to<Self, byte>>;

      private:
        struct component_pool {
            component_id          type;
            usize                 size;
            dynarray<entity>      entities;
            core::arena           data;
            dynarray<byte*>       slots;
            hash_map<entity, u32> slot_of;
            delete_cb             delete_func;
            relocate_cb           relocate_func;
        };

        using component_store = dynarray<component_pool>;

        auto purpose_to_systems(entity e) noexcept -> void;
        auto remove_from_systems(entity e) noexcept -> void;
        auto get_needed_entities(system& sys) noexcept -> void;

        auto pool_for(component_id type, usize size, delete_cb delete_func) noexcept -> component_pool&;
        auto emplace_component(component_pool& pool, entity entity, usize size, usize alignment) noexcept -> byte*;

        entity next_valid_entity_ = 1;

        dynarray<entity> entities_;

        dynarray<entity> free_entities_;

        hash_set<entity> alive_entities_;
        hash_set<entity> added_entities_;
        hash_set<entity> updated_entities_;
        hash_set<entity> removed_entities_;

        dynarray<system> systems_;

        component_store             components_;
        hash_map<component_id, u32> pool_of_type_;

        message_bus message_bus_;
    };
} // namespace stormkit::ecs

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T>
    auto entity_manager::add_component(entity entity, T&& component) noexcept -> cmeta::to_plain_type<T>& {
        using PureT = cmeta::to_plain_type<T>;

        EXPECTS(has_entity(entity));
        EXPECTS(not has_component(entity, component.type()));

        auto& pool         = pool_for(component.type(), sizeof(PureT), [](auto ptr) static noexcept {
            std::launder(reinterpret_cast<PureT*>(ptr))->~PureT();
        });
        pool.relocate_func = [](byte* dst, byte* src) static noexcept {
            std::construct_at(std::launder(reinterpret_cast<PureT*>(dst)),
                              std::move(*std::launder(reinterpret_cast<PureT*>(src))));
        };

        auto* ptr = emplace_component(pool, entity, sizeof(PureT), alignof(PureT));
        auto* obj = std::construct_at(std::launder(reinterpret_cast<PureT*>(ptr)), std::forward<T>(component));

        updated_entities_.emplace(entity);

        return *obj;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::destroy_component(entity entity, string_view name) noexcept -> void {
        destroy_component(entity, as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::component_with_static_type T>
    inline auto entity_manager::has_component(entity entity) const noexcept -> bool {
        return has_component(entity, T::type());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::has_component(entity entity, string_view name) const noexcept -> bool {
        return has_component(entity, as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::has_component(entity entity, component_id type) const noexcept -> bool {
        EXPECTS(entity != invalid_entity);

        const auto pool_it = pool_of_type_.find(type);
        if (pool_it == pool_of_type_.end()) return false;

        return components_[pool_it->second].slot_of.contains(entity);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entities() const noexcept -> const dynarray<entity>& {
        return entities_;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entities_with_component(component_id type) const noexcept -> dynarray<entity> {
        const auto pool_it = pool_of_type_.find(type);
        if (pool_it == pool_of_type_.end()) return {};

        return components_[pool_it->second].entities;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entities_with_component(string_view name) const noexcept -> dynarray<entity> {
        return entities_with_component(as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::component_with_static_type T, class Self>
    auto entity_manager::get_component(this Self& self, entity entity) noexcept -> cmeta::forward_const_to<Self, T>& {
        return self.template get_component<T>(entity, T::type());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::get_component(this Self& self, entity entity, component_id type) noexcept
      -> cmeta::forward_const_to<Self, T>& {
        return *std::launder(reinterpret_cast<cmeta::forward_const_to<Self, T>*>(self.get_raw_component(entity, type).data()));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::get_component(this Self& self, entity entity, string_view name) noexcept
      -> cmeta::forward_const_to<Self, T>& {
        return self.template get_component<T>(entity, as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::component_with_static_type T, class Self>
    auto entity_manager::components_of_type(this Self& self) noexcept -> component_view<cmeta::forward_const_to<Self, T>> {
        return self.template components_of_type<T>(T::type());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::components_of_type(this Self& self, component_id type) noexcept
      -> component_view<cmeta::forward_const_to<Self, T>> {
        const auto pool_it = self.pool_of_type_.find(type);
        if (pool_it == self.pool_of_type_.end())
            return stdv::transform(array_view<byte* const> {}, component_ref<cmeta::forward_const_to<Self, T>>);

        auto& pool = self.components_[pool_it->second];

        return stdv::transform(array_view<byte* const> { std::data(pool.slots), std::size(pool.slots) },
                               component_ref<cmeta::forward_const_to<Self, T>>);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::components_of_type(this Self& self, string_view name) noexcept
      -> component_view<cmeta::forward_const_to<Self, T>> {
        return self.template components_of_type<T>(as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::components_types_of(entity entity) const noexcept -> dynarray<component_id> {
        EXPECTS(has_entity(entity));

        auto out = dynarray<component_id> {};
        for (const auto& pool : components_)
            if (pool.slot_of.contains(entity)) out.emplace_back(pool.type);

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::system_type T>
    inline auto entity_manager::add_system(string name, system::component_ids types, T& sys) noexcept -> system& {
        auto closures = system::closures {
            .update = bind_front(&T::update, &sys),
        };

        if constexpr (meta::has_pre_update<T>) closures.pre_update = bind_front(&T::pre_update, &sys);
        if constexpr (meta::has_post_update<T>) closures.post_update = bind_front(&T::post_update, &sys);
        if constexpr (meta::has_on_message_received_cb<T>)
            closures.on_message_received = bind_front(&T::on_message_received, &sys);

        return add_system(std::move(name), std::move(types), std::move(closures));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::add_system(string name, system::component_ids types, system::closures&& closures) noexcept
      -> system& {
        auto& sys = systems_.emplace_back(std::move(name), std::move(types), std::move(closures));

        get_needed_entities(sys);

        return sys;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::has_system(string_view name) const noexcept -> bool {
        return stdr::any_of(systems_, [name](const auto& sys) noexcept { return sys.name() == name; });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::remove_system(string_view name) noexcept -> void {
        std::erase_if(systems_, [name](const auto& sys) noexcept { return name == sys.name(); });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::systems(this Self& self) noexcept -> system_view<cmeta::forward_const_to<Self, system>> {
        return stdv::transform(array_view<cmeta::forward_const_to<Self, system>> { std::data(self.systems_),
                                                                                   std::size(self.systems_) },
                               system_ref<cmeta::forward_const_to<Self, system>>);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::get_system(this Self& self, string_view name) noexcept -> cmeta::forward_const_to<Self, system>& {
        EXPECTS(self.has_system(name));

        const auto it = stdr::find_if(self.systems_, [name](const auto& sys) noexcept { return sys.name() == name; });
        ENSURES(it != stdr::cend(self.systems_));

        return *it;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entity_count() const noexcept -> usize {
        return std::size(entities_);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::add_raw_component(entity                 entity,
                                           component_id           type,
                                           array_view<const byte> component,
                                           delete_cb              delete_func,
                                           usize                  alignment) noexcept -> array_view<byte> {
        EXPECTS(has_entity(entity));
        EXPECTS(not has_component(entity, type));

        const auto _size = stdr::size(component);

        auto& pool = pool_for(type, _size, std::move(delete_func));

        ENSURES(pool.size == _size);

        auto* ptr = emplace_component(pool, entity, _size, alignment);

        auto _component = array_view<byte> { ptr, _size };
        stdr::copy(component, stdr::begin(_component));

        updated_entities_.emplace(entity);

        return _component;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::get_raw_component(this Self& self, entity entity, component_id type) noexcept
      -> array_view<cmeta::forward_const_to<Self, byte>> {
        EXPECTS(self.has_entity(entity));
        EXPECTS(self.has_component(entity, type));

        const auto pool_it = self.pool_of_type_.find(type);
        ENSURES(pool_it != self.pool_of_type_.end());

        auto&      pool = self.components_[pool_it->second];
        const auto slot = pool.slot_of.at(entity);

        return { pool.slots[slot], pool.size };
    }
} // namespace stormkit::ecs
