// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/api.hpp>
#include <stormkit/core/contract_macro.hpp>

export module stormkit.core.arena;

import std;

import stormkit.core.byte;
import stormkit.core.contract;
import stormkit.core.heap;
import stormkit.core.types;

export namespace stormkit { inline namespace core {
    class STORMKIT_CORE_API arena {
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
            heap_ptr<byte[]> raw;
            byte*            memory    = nullptr;
            usize            alignment = alignof(std::max_align_t);
            usize            capacity  = 0;
            usize            used      = 0;
        };

        dynarray<chunk> chunks_;
        usize           chunk_size_ = default_chunk_size;
        usize           size_       = 0;
    };
}} // namespace stormkit::core

////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////

namespace stormkit { inline namespace core {
    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena() noexcept = default;

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena(usize chunk_size) noexcept : chunk_size_ { chunk_size == 0 ? default_chunk_size : chunk_size } {
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::~arena() = default;

    /////////////////////////////////////
    /////////////////////////////////////
    inline arena::arena(arena&& other) noexcept
        : chunks_ { std::move(other.chunks_) }, chunk_size_ { other.chunk_size_ }, size_ { other.size_ } {
        other.size_ = 0;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::operator=(arena&& other) noexcept -> arena& {
        if (this != &other) {
            reset();
            chunks_     = std::move(other.chunks_);
            chunk_size_ = other.chunk_size_;
            size_       = other.size_;
            other.size_ = 0;
        }
        return *this;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::allocate(usize size, usize alignment) noexcept -> byte* {
        EXPECTS(alignment > 0);
        EXPECTS((alignment & (alignment - 1)) == 0);

        if (not std::empty(chunks_)) {
            auto& last = chunks_.back();
            if (alignment <= last.alignment) {
                const auto padded = (size + last.alignment - 1) / last.alignment * last.alignment;
                if (padded <= last.capacity - last.used) {
                    const auto start = last.used;
                    last.used += padded;
                    size_ += size;
                    return last.memory + start;
                }
            }
        }

        const auto chunk_alignment = std::max(alignof(std::max_align_t), alignment);
        const auto padded          = (size + chunk_alignment - 1) / chunk_alignment * chunk_alignment;
        const auto capacity        = std::max(chunk_size_, padded);
        auto       raw             = heap_ptr<byte[]> { new byte[capacity + chunk_alignment] };
        auto*      memory          = reinterpret_cast<byte*>((reinterpret_cast<std::uintptr_t>(raw.get()) + chunk_alignment - 1)
                                                             / chunk_alignment
                                                             * chunk_alignment);

        chunks_.emplace_back(chunk { std::move(raw), memory, chunk_alignment, capacity, 0 });

        auto& last = chunks_.back();
        last.used  = padded;
        size_ += size;
        return last.memory;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::deallocate(byte* ptr, usize size) noexcept -> bool {
        if (std::empty(chunks_)) return false;

        auto& last = chunks_.back();

        auto* base = last.memory;
        if (ptr < base or ptr >= base + last.capacity) return false;

        const auto start = static_cast<usize>(ptr - base);
        if (start > last.used) return false;

        const auto padded = (size + last.alignment - 1) / last.alignment * last.alignment;
        if (padded != last.used - start) return false;

        last.used = start;
        size_ -= size;

        while (chunks_.size() > 1 and chunks_.back().used == 0) chunks_.pop_back();

        return true;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::reset() noexcept -> void {
        chunks_.clear();
        size_ = 0;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::size() const noexcept -> usize {
        return size_;
    }

    /////////////////////////////////////
    /////////////////////////////////////
    inline auto arena::chunk_size() const noexcept -> usize {
        return chunk_size_;
    }
}
} // namespace stormkit::core