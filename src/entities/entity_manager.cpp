// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

module stormkit.entities;

import std;

import stormkit.core;

namespace stdr = std::ranges;
namespace stdv = std::views;

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::entity_manager() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::entity_manager(entity_manager&&) noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::operator=(entity_manager&&) noexcept -> entity_manager& = default;

    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::~entity_manager() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::make_entity() noexcept -> entity {
        const auto e = [this]() noexcept -> entity {
            if (stdr::empty(m_free_entities)) return m_next_valid_entity++;

            const auto entity = m_free_entities.back();
            m_free_entities.pop_back();
            return entity;
        }();

        m_alive_entities.emplace(e);
        m_added_entities.emplace(e);
        m_updated_entities.emplace(e);
        m_message_bus.push(message { added_entity_message_id, { e } });

        return e;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_entity(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        if (has_entity(e)) {
            m_removed_entities.emplace(e);
            m_message_bus.push(message { removed_entity_message_id, { e } });
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_all_entities() noexcept -> void {
        for (const auto e : m_alive_entities) {
            m_removed_entities.emplace(e);
            m_message_bus.push(message { removed_entity_message_id, { e } });
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::has_entity(entity e) const noexcept -> bool {
        EXPECTS(e != invalid_entity);

        return m_alive_entities.contains(e);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_component(entity entity, component_id type) noexcept -> void {
        EXPECTS(has_entity(entity));
        EXPECTS(has_component(entity, type));

        auto&      pool = m_components[m_pool_of_type.at(type)];
        const auto slot = pool.slot_of.at(entity);

        if (pool.delete_func) pool.delete_func(stdr::data(pool.data) + as<ioffset>(slot) * as<ioffset>(pool.size));

        const auto last = std::size(pool.entities) - 1;
        if (slot != last) {
            const auto* src = stdr::data(pool.data) + as<ioffset>(last) * as<ioffset>(pool.size);
            auto*       dst = stdr::data(pool.data) + as<ioffset>(slot) * as<ioffset>(pool.size);
            std::copy_n(src, pool.size, dst);

            pool.slot_of.at(pool.entities[last]) = slot;
            pool.entities[slot]                  = pool.entities[last];
        }

        pool.slot_of.erase(entity);
        pool.entities.pop_back();
        pool.data.resize(std::size(pool.data) - pool.size);

        m_updated_entities.emplace(entity);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::flush() noexcept -> void {
        if (not stdr::empty(m_removed_entities)) {
            if (stdr::empty(m_added_entities) and stdr::size(m_removed_entities) == stdr::size(m_entities)) {
                for (auto& pool : m_components) {
                    if (pool.delete_func)
                        for (const auto i : stdv::iota(usize {}, std::size(pool.entities)))
                            pool.delete_func(stdr::data(pool.data) + as<ioffset>(i) * as<ioffset>(pool.size));

                    pool.entities.clear();
                    pool.data.clear();
                    pool.slot_of.clear();
                }

                for (auto& sys : m_systems) sys.clear_entities();

                merge(m_free_entities, m_entities);
                m_entities.clear();
                m_alive_entities.clear();
            } else {
                for (const auto e : m_removed_entities) {
                    const auto types = components_types_of(e);

                    for (const auto type : types) destroy_component(e, type);

                    remove_from_systems(e);

                    m_alive_entities.erase(e);
                    m_free_entities.emplace_back(e);
                }

                std::erase_if(m_entities, [this](const auto e) noexcept { return m_removed_entities.contains(e); });
            }
        }

        for (const auto e : m_added_entities)
            if (not m_removed_entities.contains(e)) m_entities.emplace_back(e);

        m_added_entities.clear();
        m_removed_entities.clear();

        for (const auto e : m_updated_entities)
            if (has_entity(e)) purpose_to_systems(e);

        m_updated_entities.clear();

        while (not m_message_bus.empty()) {
            for (auto& sys : m_systems) sys.on_message_received(*this, m_message_bus.top());
            m_message_bus.pop();
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::step(fsecond delta) noexcept -> void {
        flush();

        for (auto& sys : m_systems) sys.pre_update(*this);
        for (auto& sys : m_systems) sys.update(*this, delta);
        for (auto& sys : m_systems) sys.post_update(*this);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::purpose_to_systems(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        if (not has_entity(e)) return;

        for (auto& sys : m_systems) {
            auto matches = true;
            for (const auto type : sys.components_used())
                if (not has_component(e, type)) {
                    matches = false;
                    break;
                }

            if (matches) sys.add_entity(e);
            else
                sys.remove_entity(e);
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::remove_from_systems(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        for (auto& sys : m_systems) sys.remove_entity(e);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::get_needed_entities(system& sys) noexcept -> void {
        for (const auto e : entities()) {
            auto matches = true;
            for (const auto type : sys.components_used())
                if (not has_component(e, type)) {
                    matches = false;
                    break;
                }

            if (matches) sys.add_entity(e);
        }
    }
} // namespace stormkit::ecs