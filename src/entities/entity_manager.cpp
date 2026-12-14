// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>

module stormkit.entities;

import std;

import stormkit.core;

import :base;
import :message;
import :system;
import :entity_manager;

namespace stdr = std::ranges;

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::entity_manager() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::entity_manager(entity_manager&&) noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::operator=(entity_manager&& other) noexcept -> entity_manager& {
        if (this == &other) return *this;

        for (auto& pool : components_)
            if (pool.delete_func)
                for (const auto ptr : pool.slots) pool.delete_func(ptr);

        next_valid_entity_ = std::move(other.next_valid_entity_);
        entities_          = std::move(other.entities_);
        free_entities_     = std::move(other.free_entities_);
        alive_entities_    = std::move(other.alive_entities_);
        added_entities_    = std::move(other.added_entities_);
        updated_entities_  = std::move(other.updated_entities_);
        removed_entities_  = std::move(other.removed_entities_);
        systems_           = std::move(other.systems_);
        components_        = std::move(other.components_);
        pool_of_type_      = std::move(other.pool_of_type_);
        message_bus_       = std::move(other.message_bus_);

        return *this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    entity_manager::~entity_manager() noexcept {
        for (auto& pool : components_)
            if (pool.delete_func)
                for (const auto ptr : pool.slots) pool.delete_func(ptr);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::make_entity() noexcept -> entity {
        const auto e = [this]() noexcept -> entity {
            if (stdr::empty(free_entities_)) return next_valid_entity_++;

            const auto entity = free_entities_.back();
            free_entities_.pop_back();
            return entity;
        }();

        alive_entities_.emplace(e);
        added_entities_.emplace(e);
        updated_entities_.emplace(e);
        message_bus_.push(message { added_entity_message_id, { e } });

        return e;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_entity(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        if (has_entity(e)) {
            removed_entities_.emplace(e);
            message_bus_.push(message { removed_entity_message_id, { e } });
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_all_entities() noexcept -> void {
        for (const auto e : alive_entities_) {
            removed_entities_.emplace(e);
            message_bus_.push(message { removed_entity_message_id, { e } });
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::has_entity(entity e) const noexcept -> bool {
        EXPECTS(e != invalid_entity);

        return alive_entities_.contains(e);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::pool_for(component_id type, usize size, delete_cb delete_func) noexcept -> component_pool& {
        const auto it = pool_of_type_.find(type);
        if (it != pool_of_type_.end()) return components_[it->second];

        const auto index = as<u32>(std::size(components_));
        pool_of_type_.emplace(type, index);
        components_.emplace_back(component_pool { type, size, {}, {}, {}, {}, std::move(delete_func), {} });
        return components_.back();
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::emplace_component(component_pool& pool, entity entity, usize size, usize alignment) noexcept -> byte* {
        const auto slot = as<u32>(std::size(pool.entities));
        auto*      ptr  = pool.data.allocate(size, alignment);
        pool.slots.emplace_back(ptr);
        pool.entities.emplace_back(entity);
        pool.slot_of.emplace(entity, slot);
        return ptr;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::destroy_component(entity entity, component_id type) noexcept -> void {
        EXPECTS(has_entity(entity));
        EXPECTS(has_component(entity, type));

        auto&      pool = components_[pool_of_type_.at(type)];
        const auto slot = pool.slot_of.at(entity);

        auto* ptr = pool.slots[slot];
        if (pool.delete_func) pool.delete_func(ptr);

        const auto last = std::size(pool.entities) - 1;
        if (slot != last) {
            if (pool.relocate_func) {
                pool.relocate_func(ptr, pool.slots[last]);
                if (pool.delete_func) pool.delete_func(pool.slots[last]);
            } else {
                std::copy_n(pool.slots[last], pool.size, ptr);
            }

            pool.slot_of.at(pool.entities[last]) = slot;
            pool.entities[slot]                  = pool.entities[last];
        }

        pool.slot_of.erase(entity);
        pool.entities.pop_back();
        ENSURES(pool.data.deallocate(pool.slots.back(), pool.size));
        pool.slots.pop_back();

        updated_entities_.emplace(entity);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::flush() noexcept -> void {
        if (not stdr::empty(removed_entities_)) {
            if (stdr::empty(added_entities_) and stdr::size(removed_entities_) == stdr::size(entities_)) {
                for (auto& pool : components_) {
                    if (pool.delete_func)
                        for (const auto ptr : pool.slots) pool.delete_func(ptr);

                    pool.entities.clear();
                    pool.data.reset();
                    pool.slots.clear();
                    pool.slot_of.clear();
                }

                for (auto& sys : systems_) sys.clear_entities();

                merge(free_entities_, entities_);
                entities_.clear();
                alive_entities_.clear();
            } else {
                for (const auto e : removed_entities_) {
                    const auto types = components_types_of(e);

                    for (const auto type : types) destroy_component(e, type);

                    remove_from_systems(e);

                    alive_entities_.erase(e);
                    free_entities_.emplace_back(e);
                }

                std::erase_if(entities_, [this](const auto e) noexcept { return removed_entities_.contains(e); });
            }
        }

        for (const auto e : added_entities_)
            if (not removed_entities_.contains(e)) entities_.emplace_back(e);

        added_entities_.clear();
        removed_entities_.clear();

        for (const auto e : updated_entities_)
            if (has_entity(e)) purpose_to_systems(e);

        updated_entities_.clear();

        while (not message_bus_.empty()) {
            for (auto& sys : systems_) sys.on_message_received(*this, message_bus_.top());
            message_bus_.pop();
        }
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::step(fsecond delta) noexcept -> void {
        flush();

        for (auto& sys : systems_) sys.pre_update(*this);
        for (auto& sys : systems_) sys.update(*this, delta);
        for (auto& sys : systems_) sys.post_update(*this);
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto entity_manager::purpose_to_systems(entity e) noexcept -> void {
        EXPECTS(e != invalid_entity);

        if (not has_entity(e)) return;

        for (auto& sys : systems_) {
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

        for (auto& sys : systems_) sys.remove_entity(e);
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