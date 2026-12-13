// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/entities/api.hpp>

export module stormkit.entities:message;

import std;

import stormkit.core;

import :base;

export namespace stormkit::ecs {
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
} // namespace stormkit::ecs
