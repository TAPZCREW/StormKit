// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.entities;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace {
    struct position {
        f32 x = 0;
        f32 y = 0;

        static constexpr auto type() noexcept -> ecs::component_id { return 1; }
    };

    struct velocity {
        f32 dx = 0;
        f32 dy = 0;

        static constexpr auto type() noexcept -> ecs::component_id { return 2; }
    };

    struct named_component {
        i32 value = 0;

        static constexpr auto type() noexcept -> ecs::component_id {
            return as<ecs::component_id>(hash_of<hash32>(string_view("named")));
        }
    };

    struct counter_system {
        usize update_count = 0;
        usize last_count   = 0;

        auto update(ecs::entity_manager& manager, fsecond delta, array_view<const ecs::entity> entities) noexcept -> void {
            (void)manager;
            (void)delta;
            ++update_count;
            last_count = std::size(entities);
        }
    };

    struct recorder_system {
        dynarray<u32> ids;

        auto update(ecs::entity_manager& manager, fsecond delta, array_view<const ecs::entity> entities) noexcept -> void {
            (void)manager;
            (void)delta;
            (void)entities;
        }

        auto on_message_received(ecs::entity_manager&          manager,
                                 const ecs::message&           msg,
                                 array_view<const ecs::entity> entities) noexcept -> void {
            (void)manager;
            (void)entities;
            ids.emplace_back(msg.id);
        }
    };

    auto _ = test::test_suite {
        "entities.entities",
        {
          { "entities.lifecycle.create_flush_destroy_recycle",
            [] static noexcept {
                ecs::entity_manager manager;
                EXPECTS(manager.entity_count() == 0);

                const auto e = manager.make_entity();
                EXPECTS(e != ecs::invalid_entity);
                EXPECTS(manager.has_entity(e));
                EXPECTS(manager.entity_count() == 0);

                manager.flush();
                EXPECTS(manager.entity_count() == 1);
                EXPECTS(std::ranges::find(manager.entities(), e) != std::ranges::end(manager.entities()));

                manager.destroy_entity(e);
                EXPECTS(manager.has_entity(e));
                EXPECTS(manager.entity_count() == 1);

                manager.flush();
                EXPECTS(not manager.has_entity(e));
                EXPECTS(manager.entity_count() == 0);

                const auto recycled = manager.make_entity();
                EXPECTS(recycled == e);

                manager.flush();
                EXPECTS(manager.entity_count() == 1);
                EXPECTS(manager.entities()[0] == e);
            } },

          { "entities.lifecycle.same_batch_create_destroy",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e = manager.make_entity();
                manager.destroy_entity(e);
                manager.flush();
                EXPECTS(not manager.has_entity(e));
                EXPECTS(manager.entity_count() == 0);

                const auto recycled = manager.make_entity();
                EXPECTS(recycled == e);
                manager.flush();
                EXPECTS(manager.entity_count() == 1);
            } },

          { "entities.components.add_get_has_destroy",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e = manager.make_entity();
                manager.flush();

                auto& p = manager.add_component(e, position { 1.0f, 2.0f });
                EXPECTS(p.x == 1.0f);
                EXPECTS(manager.has_component<position>(e));
                EXPECTS(not manager.has_component<velocity>(e));

                manager.add_component(e, velocity { 3.0f, 4.0f });
                EXPECTS(manager.has_component<velocity>(e));

                EXPECTS(manager.get_component<position>(e).y == 2.0f);
                EXPECTS(manager.get_component<velocity>(e).dx == 3.0f);

                manager.get_component<position>(e).x = 10.0f;
                EXPECTS(manager.get_component<position>(e).x == 10.0f);

                auto components = manager.components_of_type<position>();
                EXPECTS(std::size(components) == 1);
                components[0].get().x = 20.0f;
                EXPECTS(manager.get_component<position>(e).x == 20.0f);

                const auto types = manager.components_types_of(e);
                EXPECTS(std::size(types) == 2);

                manager.destroy_component(e, position::type());
                EXPECTS(not manager.has_component<position>(e));
                EXPECTS(manager.has_component<velocity>(e));
                EXPECTS(std::size(manager.components_types_of(e)) == 1);
                EXPECTS(manager.get_component<velocity>(e).dy == 4.0f);
            } },

          { "entities.components.entities_with_component",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e1 = manager.make_entity();
                const auto          e2 = manager.make_entity();
                const auto          e3 = manager.make_entity();
                manager.flush();

                manager.add_component(e1, position { 0.0f, 0.0f });
                manager.add_component(e2, position { 1.0f, 1.0f });
                manager.add_component(e3, velocity { 1.0f, 0.0f });

                const auto with_position = manager.entities_with_component(position::type());
                EXPECTS(std::size(with_position) == 2);
                EXPECTS(std::ranges::find(with_position, e1) != std::ranges::end(with_position));
                EXPECTS(std::ranges::find(with_position, e2) != std::ranges::end(with_position));
                EXPECTS(std::ranges::find(with_position, e3) == std::ranges::end(with_position));

                const auto with_velocity = manager.entities_with_component(velocity::type());
                EXPECTS(std::size(with_velocity) == 1);
                EXPECTS(with_velocity[0] == e3);

                const auto unknown_type = as<ecs::component_id>(42);
                EXPECTS(std::size(manager.entities_with_component(unknown_type)) == 0);

                manager.destroy_component(e1, position::type());
                const auto after = manager.entities_with_component(position::type());
                EXPECTS(std::size(after) == 1);
                EXPECTS(after[0] == e2);
            } },

          { "entities.components.by_name",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e = manager.make_entity();
                manager.flush();

                manager.add_component(e, named_component { 7 });
                EXPECTS(manager.has_component<named_component>(e));
                EXPECTS(manager.has_component(e, "named"));
                EXPECTS(manager.get_component<named_component>(e).value == 7);

                const auto owners = manager.entities_with_component("named");
                EXPECTS(std::size(owners) == 1);
                EXPECTS(owners[0] == e);

                manager.destroy_component(e, "named");
                EXPECTS(not manager.has_component(e, "named"));
            } },

          { "entities.systems.update_and_remove",
            [] static noexcept {
                counter_system      sys;
                ecs::entity_manager manager;

                auto& s = manager.add_system("counter", { position::type() }, sys);
                EXPECTS(s.name() == "counter");
                EXPECTS(manager.has_system("counter"));

                const auto e = manager.make_entity();
                manager.add_component(e, position { 0.0f, 0.0f });
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.update_count == 1);
                EXPECTS(sys.last_count == 1);

                const auto e2 = manager.make_entity();
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.update_count == 2);
                EXPECTS(sys.last_count == 1);

                manager.remove_system("counter");
                EXPECTS(not manager.has_system("counter"));
            } },

          { "entities.systems.destroy_all_clears_systems",
            [] static noexcept {
                counter_system      sys;
                ecs::entity_manager manager;
                manager.add_system("counter", { position::type() }, sys);

                for (auto i = 0; i < 3; ++i) {
                    const auto e = manager.make_entity();
                    manager.add_component(e, position { 0.0f, 0.0f });
                }
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.last_count == 3);

                manager.destroy_all_entities();
                manager.flush();
                EXPECTS(manager.entity_count() == 0);

                const auto e = manager.make_entity();
                manager.add_component(e, position { 0.0f, 0.0f });
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.update_count == 2);
                EXPECTS(sys.last_count == 1);
            } },

          { "entities.messages.added_and_removed",
            [] static noexcept {
                recorder_system     rec;
                ecs::entity_manager manager;
                manager.add_system("recorder", {}, rec);

                const auto e = manager.make_entity();
                manager.flush();
                EXPECTS(std::size(rec.ids) == 1);
                EXPECTS(rec.ids[0] == as<u32>(ecs::added_entity_message_id));

                manager.destroy_entity(e);
                manager.flush();
                EXPECTS(std::size(rec.ids) == 2);
                EXPECTS(rec.ids[1] == as<u32>(ecs::removed_entity_message_id));
            } },

          { "entities.manager.move_preserves_state",
            [] static noexcept {
                counter_system      sys;
                ecs::entity_manager manager;
                manager.add_system("counter", { position::type() }, sys);

                const auto e = manager.make_entity();
                manager.add_component(e, position { 1.0f, 2.0f });
                manager.flush();

                ecs::entity_manager moved { std::move(manager) };
                EXPECTS(moved.has_entity(e));
                EXPECTS(moved.entity_count() == 1);
                EXPECTS(moved.get_component<position>(e).x == 1.0f);

                moved.step(fsecond { 0.016f });
                EXPECTS(sys.update_count == 1);
                EXPECTS(sys.last_count == 1);
            } },

          { "entities.manager.move_assign_preserves_state",
            [] static noexcept {
                counter_system sys_a;
                counter_system sys_b;

                ecs::entity_manager lhs;
                lhs.add_system("counter", { position::type() }, sys_a);
                const auto discard = lhs.make_entity();
                lhs.flush();
                const auto ea = lhs.make_entity();
                lhs.add_component(ea, position { 1.0f, 2.0f });
                lhs.destroy_entity(discard);
                lhs.flush();

                ecs::entity_manager rhs;
                rhs.add_system("counter", { position::type() }, sys_b);
                const auto eb = rhs.make_entity();
                rhs.add_component(eb, position { 7.0f, 8.0f });
                rhs.flush();

                lhs = std::move(rhs);
                EXPECTS(lhs.has_entity(eb));
                EXPECTS(not lhs.has_entity(ea));
                EXPECTS(lhs.entity_count() == 1);
                EXPECTS(lhs.get_component<position>(eb).x == 7.0f);

                lhs.step(fsecond { 0.016f });
                EXPECTS(sys_b.update_count == 1);
                EXPECTS(sys_a.update_count == 0);
            } },

          { "entities.components.multiple_of_type",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e1 = manager.make_entity();
                const auto          e2 = manager.make_entity();
                const auto          e3 = manager.make_entity();
                manager.flush();

                manager.add_component(e1, position { 1.0f, 2.0f });
                manager.add_component(e2, position { 3.0f, 4.0f });
                manager.add_component(e3, position { 5.0f, 6.0f });

                const auto components = manager.components_of_type<position>();
                EXPECTS(std::size(components) == 3);
                EXPECTS(components[0].get().x == 1.0f);
                EXPECTS(components[0].get().y == 2.0f);
                EXPECTS(components[1].get().x == 3.0f);
                EXPECTS(components[1].get().y == 4.0f);
                EXPECTS(components[2].get().x == 5.0f);
                EXPECTS(components[2].get().y == 6.0f);

                components[1].get().x = 30.0f;
                EXPECTS(manager.get_component<position>(e2).x == 30.0f);
            } },

          { "entities.components.swap_and_pop_integrity",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e1 = manager.make_entity();
                const auto          e2 = manager.make_entity();
                const auto          e3 = manager.make_entity();
                manager.flush();

                manager.add_component(e1, position { 1.0f, 1.0f });
                manager.add_component(e2, position { 2.0f, 2.0f });
                manager.add_component(e3, position { 3.0f, 3.0f });

                manager.destroy_component(e1, position::type());
                EXPECTS(not manager.has_component<position>(e1));
                EXPECTS(manager.has_component<position>(e2));
                EXPECTS(manager.has_component<position>(e3));
                EXPECTS(manager.get_component<position>(e3).x == 3.0f);
                EXPECTS(manager.get_component<position>(e3).y == 3.0f);
                EXPECTS(manager.get_component<position>(e2).x == 2.0f);
                EXPECTS(manager.get_component<position>(e2).y == 2.0f);
            } },

          { "entities.systems.membership_no_duplicate_and_loss",
            [] static noexcept {
                counter_system      sys;
                ecs::entity_manager manager;
                manager.add_system("counter", { position::type() }, sys);

                const auto e = manager.make_entity();
                manager.add_component(e, position { 0.0f, 0.0f });
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.last_count == 1);

                manager.add_component(e, velocity { 1.0f, 0.0f });
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.last_count == 1);

                manager.destroy_component(e, position::type());
                manager.flush();
                manager.step(fsecond { 0.016f });
                EXPECTS(sys.last_count == 0);
            } },

          { "entities.lifecycle.destroy_all_same_batch",
            [] static noexcept {
                ecs::entity_manager manager;
                const auto          e1 = manager.make_entity();
                manager.add_component(e1, position { 1.0f, 1.0f });
                manager.flush();

                const auto e2 = manager.make_entity();
                manager.destroy_all_entities();
                manager.flush();
                EXPECTS(manager.entity_count() == 0);
                EXPECTS(not manager.has_entity(e1));
                EXPECTS(not manager.has_entity(e2));

                const auto recycled = manager.make_entity();
                manager.flush();
                EXPECTS(not manager.has_component<position>(recycled));
            } },
          }
    };
} // namespace