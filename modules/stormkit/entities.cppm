// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

#include <stormkit/entities/api.hpp>

export module stormkit.entities;

import std;

import stormkit.core;

namespace stdr = std::ranges;
namespace stdv = std::views;

namespace cmeta = stormkit::core::meta;

export namespace stormkit::ecs {
    using component_id = u32;

    using entity = u32;

    inline constexpr auto invalid_entity = entity { 0 };

    class system;
    class entity_manager;
    struct message;

    namespace meta {
        template<typename T>
        concept is_component = requires(T&& component) {
            { component.type() };
            requires cmeta::is<cmeta::to_plain_type<decltype(component.type())>, component_id>;
        };

        template<typename T>
        concept component_with_static_type = is_component<T> and requires(T) {
            { T::type() };
            requires cmeta::is<cmeta::to_plain_type<decltype(T::type())>, component_id>;
        };

        template<typename T>
        concept system_type = requires(T& value) {
            value.update(std::declval<entity_manager&>(), std::declval<fsecond>(), std::declval<array_view<const entity>>());
        };

        template<typename T>
        concept has_pre_update = requires(T& value) {
            value.pre_update(std::declval<entity_manager&>(), std::declval<array_view<const entity>>());
        };

        template<typename T>
        concept has_post_update = requires(T& value) {
            value.post_update(std::declval<entity_manager&>(), std::declval<array_view<const entity>>());
        };

        template<typename T>
        concept has_on_message_received_cb = requires(T& value) {
            value.on_message_received(std::declval<entity_manager&>(),
                                      std::declval<const message&>(),
                                      std::declval<array_view<const entity>>());
        };
    } // namespace meta

    inline constexpr auto added_entity_message_id   = u32 { 1 };
    inline constexpr auto removed_entity_message_id = u32 { 2 };

    struct message {
        u32              id;
        dynarray<entity> entities;
    };

    class STORMKIT_ENTITIES_API message_bus {
      public:
        message_bus();
        ~message_bus();

        message_bus(const message_bus&)                    = delete;
        auto operator=(const message_bus&) -> message_bus& = delete;

        message_bus(message_bus&&);
        auto operator=(message_bus&&) -> message_bus&;

        auto push(message&& message) -> void;
        [[nodiscard]]
        auto top() const -> const message&;
        auto pop() -> void;

        [[nodiscard]]
        auto empty() const noexcept -> bool;

      private:
        std::queue<message> m_messages;
    };

    class STORMKIT_ENTITIES_API system {
      public:
        using component_ids = dynarray<component_id>;

        using pre_update_cb          = std::function<void(entity_manager&, array_view<const entity>)>;
        using update_cb              = std::function<void(entity_manager&, fsecond, array_view<const entity>)>;
        using post_update_cb         = std::function<void(entity_manager&, array_view<const entity>)>;
        using on_message_received_cb = std::function<void(entity_manager&, const message&, array_view<const entity>)>;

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

        string m_name;

        component_ids m_types;

        closures m_closures;

        dynarray<entity> m_entities;

        friend class entity_manager;
    };

    class STORMKIT_ENTITIES_API entity_manager {
      public:
        using delete_cb = std::function<void(byte*)>;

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
        auto components_of_type(this Self& self) noexcept -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>>;
        template<meta::is_component T, class Self>
        auto components_of_type(this Self& self, component_id) noexcept
          -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>>;
        template<meta::is_component T, class Self>
        auto components_of_type(this Self& self, string_view) noexcept
          -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>>;

        auto components_types_of(entity entity) const noexcept -> dynarray<component_id>;

        template<meta::system_type T>
        auto add_system(string name, system::component_ids types, T& sys) noexcept -> system&;
        auto add_system(string name, system::component_ids types, system::closures&& closures) noexcept -> system&;
        auto has_system(string_view name) const noexcept -> bool;
        auto remove_system(string_view name) noexcept -> void;

        template<class Self>
        auto systems(this Self& self) noexcept -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, system>>>;

        template<class Self>
        auto get_system(this Self& self, string_view name) noexcept -> cmeta::forward_const_to<Self, system>&;

        auto flush() noexcept -> void;
        auto step(fsecond delta) noexcept -> void;

        auto entity_count() const noexcept -> usize;

        auto add_raw_component(entity entity, component_id type, array_view<const byte> component, delete_cb delete_func) noexcept
          -> array_view<byte>;

        template<class Self>
        auto get_raw_component(this Self& self, entity entity, component_id type) noexcept
          -> array_view<cmeta::forward_const_to<Self, byte>>;

      private:
        struct component_pool {
            component_id          type;
            usize                 size;
            dynarray<entity>      entities;
            dynarray<byte>        data;
            hash_map<entity, u32> slot_of;
            delete_cb             delete_func;
        };

        using component_store = dynarray<component_pool>;

        auto purpose_to_systems(entity e) noexcept -> void;
        auto remove_from_systems(entity e) noexcept -> void;
        auto get_needed_entities(system& sys) noexcept -> void;

        entity m_next_valid_entity = 1;

        dynarray<entity> m_entities;

        dynarray<entity> m_free_entities;

        hash_set<entity> m_alive_entities;
        hash_set<entity> m_added_entities;
        hash_set<entity> m_updated_entities;
        hash_set<entity> m_removed_entities;

        dynarray<system> m_systems;

        component_store             m_components;
        hash_map<component_id, u32> m_pool_of_type;

        message_bus m_message_bus;
    };
} // namespace stormkit::ecs

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    inline auto message_bus::empty() const noexcept -> bool {
        return m_messages.empty();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::name() const noexcept -> const string& {
        return m_name;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::components_used() const noexcept -> const component_ids& {
        return m_types;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto system::clear_entities() noexcept -> void {
        m_entities.clear();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T>
    auto entity_manager::add_component(entity entity, T&& component) noexcept -> cmeta::to_plain_type<T>& {
        using PureT = cmeta::to_plain_type<T>;

        auto _component = add_raw_component(entity,
                                            component.type(),
                                            std::bit_cast<array<byte, sizeof(T)>>(std::forward<T>(component)),
                                            [](auto ptr) static noexcept {
                                                std::launder(reinterpret_cast<PureT*>(ptr))->~PureT();
                                            });

        return *std::launder(reinterpret_cast<PureT*>(stdr::data(_component)));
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

        const auto pool_it = m_pool_of_type.find(type);
        if (pool_it == m_pool_of_type.end()) return false;

        return m_components[pool_it->second].slot_of.contains(entity);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entities() const noexcept -> const dynarray<entity>& {
        return m_entities;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entities_with_component(component_id type) const noexcept -> dynarray<entity> {
        const auto pool_it = m_pool_of_type.find(type);
        if (pool_it == m_pool_of_type.end()) return {};

        return m_components[pool_it->second].entities;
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
    auto entity_manager::components_of_type(this Self& self) noexcept
      -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>> {
        return self.template components_of_type<T>(T::type());
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::components_of_type(this Self& self, component_id type) noexcept
      -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>> {
        const auto pool_it = self.m_pool_of_type.find(type);
        if (pool_it == self.m_pool_of_type.end()) return {};

        auto& pool = self.m_components[pool_it->second];

        auto out = dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>> {};
        out.reserve(std::size(pool.entities));

        auto*      begin  = std::data(pool.data);
        const auto stride = as<ioffset>(pool.size);
        for (const auto i : stdv::iota(usize {}, std::size(pool.entities)))
            out.emplace_back(*std::launder(reinterpret_cast<cmeta::forward_const_to<Self, T>*>(begin + as<ioffset>(i) * stride)));

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<meta::is_component T, class Self>
    auto entity_manager::components_of_type(this Self& self, string_view name) noexcept
      -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, T>>> {
        return self.template components_of_type<T>(as<component_id>(hash_of<hash32>(name)));
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::components_types_of(entity entity) const noexcept -> dynarray<component_id> {
        EXPECTS(has_entity(entity));

        auto out = dynarray<component_id> {};
        for (const auto& pool : m_components)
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
        auto& sys = m_systems.emplace_back(std::move(name), std::move(types), std::move(closures));

        get_needed_entities(sys);

        return sys;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::has_system(string_view name) const noexcept -> bool {
        return stdr::any_of(m_systems, [name](const auto& sys) noexcept { return sys.name() == name; });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::remove_system(string_view name) noexcept -> void {
        std::erase_if(m_systems, [name](const auto& sys) noexcept { return name == sys.name(); });
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::systems(this Self& self) noexcept
      -> dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, system>>> {
        auto out = dynarray<std::reference_wrapper<cmeta::forward_const_to<Self, system>>> {};
        out.reserve(std::size(self.m_systems));

        for (auto& sys : self.m_systems) out.emplace_back(sys);

        return out;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::get_system(this Self& self, string_view name) noexcept -> cmeta::forward_const_to<Self, system>& {
        EXPECTS(self.has_system(name));

        const auto it = stdr::find_if(self.m_systems, [name](const auto& sys) noexcept { return sys.name() == name; });
        ENSURES(it != stdr::cend(self.m_systems));

        return *it;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto entity_manager::entity_count() const noexcept -> usize {
        return std::size(m_entities);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::add_raw_component(entity                 entity,
                                           component_id           type,
                                           array_view<const byte> component,
                                           delete_cb              delete_func) noexcept -> array_view<byte> {
        EXPECTS(has_entity(entity));
        EXPECTS(not has_component(entity, type));

        const auto _size = stdr::size(component);

        auto& pool = [&]() noexcept -> component_pool& {
            const auto it = m_pool_of_type.find(type);
            if (it != m_pool_of_type.end()) return m_components[it->second];

            const auto index = as<u32>(std::size(m_components));
            m_pool_of_type.emplace(type, index);
            m_components.emplace_back(component_pool { type, _size, {}, {}, {}, std::move(delete_func) });
            return m_components.back();
        }();

        ENSURES(pool.size == _size);

        const auto slot = as<u32>(std::size(pool.entities));
        pool.data.resize(std::size(pool.data) + _size);
        pool.entities.emplace_back(entity);
        pool.slot_of.emplace(entity, slot);

        auto _component = array_view<byte> { stdr::data(pool.data) + as<ioffset>(slot) * as<ioffset>(_size), _size };
        stdr::copy(component, stdr::begin(_component));

        m_updated_entities.emplace(entity);

        return _component;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    template<class Self>
    auto entity_manager::get_raw_component(this Self& self, entity entity, component_id type) noexcept
      -> array_view<cmeta::forward_const_to<Self, byte>> {
        EXPECTS(self.has_entity(entity));
        EXPECTS(self.has_component(entity, type));

        const auto pool_it = self.m_pool_of_type.find(type);
        ENSURES(pool_it != self.m_pool_of_type.end());

        auto&      pool = self.m_components[pool_it->second];
        const auto slot = pool.slot_of.at(entity);

        return { stdr::data(pool.data) + as<ioffset>(slot) * as<ioffset>(pool.size), pool.size };
    }
} // namespace stormkit::ecs