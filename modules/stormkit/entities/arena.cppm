// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/entities/api.hpp>

export module stormkit.entities:arena;

import std;

import stormkit.core;

export namespace stormkit::ecs {
    class STORMKIT_ENTITIES_API arena {
      public:
        static constexpr usize default_chunk_size = 64 * 1024;

        arena() noexcept;
        explicit arena(usize chunk_size) noexcept;

        ~arena();

        arena(const arena&)                    = delete;
        auto operator=(const arena&) -> arena& = delete;

        arena(arena&&) noexcept;
        auto operator=(arena&&) noexcept -> arena&;

        [[nodiscard]]
        auto allocate(usize size, usize alignment = alignof(std::max_align_t)) noexcept -> byte*;
        auto deallocate(byte* ptr, usize size) noexcept -> bool;
        auto reset() noexcept -> void;

        [[nodiscard]]
        auto size() const noexcept -> usize;

        [[nodiscard]]
        auto chunk_size() const noexcept -> usize;

      private:
        struct chunk {
            std::unique_ptr<byte[]> raw;
            byte*                   memory    = nullptr;
            usize                   alignment = alignof(std::max_align_t);
            usize                   capacity  = 0;
            usize                   used      = 0;
        };

        dynarray<chunk> m_chunks;
        usize           m_chunk_size = default_chunk_size;
        usize           m_size       = 0;
    };
} // namespace stormkit::ecs

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

namespace stormkit::ecs {
    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena(usize chunk_size) noexcept : m_chunk_size { chunk_size == 0 ? default_chunk_size : chunk_size } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::~arena() = default;

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena(arena&& other) noexcept
        : m_chunks { std::move(other.m_chunks) }, m_chunk_size { other.m_chunk_size }, m_size { other.m_size } {
        other.m_size = 0;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::operator=(arena&& other) noexcept -> arena& {
        if (this != &other) {
            reset();
            m_chunks     = std::move(other.m_chunks);
            m_chunk_size = other.m_chunk_size;
            m_size       = other.m_size;
            other.m_size = 0;
        }
        return *this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::allocate(usize size, usize alignment) noexcept -> byte* {
        EXPECTS(alignment > 0);
        EXPECTS((alignment & (alignment - 1)) == 0);

        if (not std::empty(m_chunks)) {
            auto& last = m_chunks.back();
            if (alignment <= last.alignment) {
                const auto padded = (size + last.alignment - 1) / last.alignment * last.alignment;
                if (padded <= last.capacity - last.used) {
                    const auto start = last.used;
                    last.used += padded;
                    m_size += size;
                    return last.memory + start;
                }
            }
        }

        const auto chunk_alignment = std::max(alignof(std::max_align_t), alignment);
        const auto padded          = (size + chunk_alignment - 1) / chunk_alignment * chunk_alignment;
        const auto capacity        = std::max(m_chunk_size, padded);
        auto       raw             = std::make_unique_for_overwrite<byte[]>(capacity + chunk_alignment);
        auto*      memory          = reinterpret_cast<byte*>((reinterpret_cast<std::uintptr_t>(raw.get()) + chunk_alignment - 1)
                                                             / chunk_alignment
                                                             * chunk_alignment);

        m_chunks.emplace_back(chunk { std::move(raw), memory, chunk_alignment, capacity, 0 });

        auto& last = m_chunks.back();
        last.used  = padded;
        m_size += size;
        return last.memory;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::deallocate(byte* ptr, usize size) noexcept -> bool {
        if (std::empty(m_chunks)) return false;

        auto& last = m_chunks.back();

        auto* base = last.memory;
        if (ptr < base or ptr >= base + last.capacity) return false;

        const auto start = static_cast<usize>(ptr - base);
        if (start > last.used) return false;

        const auto padded = (size + last.alignment - 1) / last.alignment * last.alignment;
        if (padded != last.used - start) return false;

        last.used = start;
        m_size -= size;

        while (m_chunks.size() > 1 and m_chunks.back().used == 0) m_chunks.pop_back();

        return true;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::reset() noexcept -> void {
        m_chunks.clear();
        m_size = 0;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::size() const noexcept -> usize {
        return m_size;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::chunk_size() const noexcept -> usize {
        return m_chunk_size;
    }
} // namespace stormkit::ecs