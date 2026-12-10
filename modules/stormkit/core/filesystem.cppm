// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <stormkit/core/contract_macro.hpp>
#include <stormkit/core/platform_macro.hpp>

#include <stormkit/core/try_expected.hpp>

#if STORMKIT_OS_IS_WINDOWS
    #include <fcntl.h>
    #include <io.h>
    #include <sys/stat.h>
#else
    #include <fcntl.h>
    #include <sys/stat.h>
    #include <sys/types.h>
    #include <unistd.h>
#endif

#include <cstdio>

export module stormkit.core.filesystem;

import std;

#if STORMKIT_OS_IS_WINDOWS
import stormkit.platform.win32;
#endif

import stormkit.core.errors;
import stormkit.core.contract;
import stormkit.core.heap;
import stormkit.core.functional;
import stormkit.core.meta;
import stormkit.core.types;
import stormkit.core.private_tag;
import stormkit.core.typesafe.flags;
import stormkit.core.typesafe.safecasts;

export {
    namespace stormkit { inline namespace core { namespace io {
        enum class open_mode {
            binary,
            ainsi,
            utf8,
            wide,
        };
    }}} // namespace stormkit::core::io
}

namespace stormkit { inline namespace core { namespace io::meta {
    template<open_mode Mode>
        requires(Mode != open_mode::binary)
    using open_mode_to_char_type = core::meta::conditional<Mode == open_mode::wide, wchar, char>;
}}} // namespace stormkit::core::io::meta

export {
    namespace stormkit { inline namespace core {
        namespace stdfs = std::filesystem;

        namespace io {
            enum class access {
                read      = 0b1,
                write     = 0b10,
                unchecked = 0b100,
                truncate  = 0b1000,
            };

            enum class share_mode {
                none  = 0,
                read  = 0b1,
                write = 0b10,
            };

            template<open_mode Mode>
            class file_descriptor final {
                using private_tag = private_tag<file_descriptor<Mode>>;

              public:
#if STORMKIT_OS_IS_WINDOWS
                using native_handle_type                = win32::HANDLE;
                static inline const auto invalid_handle = native_handle_type { win32::INVALID_HANDLE_VALUE };
#else
                using native_handle_type             = i32;
                static constexpr auto invalid_handle = native_handle_type { 0 };
#endif

                explicit file_descriptor(private_tag) noexcept;
                ~file_descriptor() noexcept;

                file_descriptor(file_descriptor&)                    = delete;
                auto operator=(file_descriptor&) -> file_descriptor& = delete;

                file_descriptor(file_descriptor&&) noexcept;
                auto operator=(file_descriptor&&) noexcept -> file_descriptor&;

                static auto open(const stdfs::path& path, access access, share_mode share_mode = io::share_mode::read) noexcept
                  -> system_result<file_descriptor>;
                static auto allocate_and_open(const stdfs::path& path,
                                              access             access,
                                              share_mode         share_mode = io::share_mode::read) noexcept
                  -> system_result<heap_ptr<file_descriptor>>;

                auto is_open() const noexcept -> bool;
                auto close() noexcept;

                auto read_to(array_view<byte> out) noexcept -> system_result<usize>;
                auto read_to(array_view<char> out) noexcept -> system_result<usize>
                    requires(Mode == open_mode::utf8 or Mode == open_mode::ainsi);
                auto read_to(array_view<wchar> out) noexcept -> system_result<usize>
                    requires(Mode == open_mode::wide);

                auto write(array_view<const byte> bytes) noexcept -> system_result<usize>;
                auto write(array_view<const char> bytes) noexcept -> system_result<usize>
                    requires(Mode == open_mode::utf8 or Mode == open_mode::ainsi);
                auto write(array_view<const wchar> bytes) noexcept -> system_result<usize>
                    requires(Mode == open_mode::wide);

                auto flush() noexcept -> void;

                auto position() const noexcept -> usize;
                auto size() const noexcept -> usize;

                auto native_descriptor() const noexcept -> native_handle_type;

              private:
                auto do_init(const stdfs::path&, access, share_mode) noexcept -> system_result<void>;

                native_handle_type         m_descriptor = invalid_handle;
                mutable std::atomic<usize> m_size       = 0;
            };

            using binary_file = file_descriptor<open_mode::binary>;
            template<open_mode Mode = open_mode::utf8>
                requires(Mode != open_mode::binary)
            using text_file = file_descriptor<Mode>;

            template<open_mode Mode = open_mode::utf8>
            auto readfile_to(const stdfs::path& path, array_view<meta::open_mode_to_char_type<Mode>> output) noexcept
              -> system_result<usize>;
            template<open_mode Mode = open_mode::utf8>
            auto readfile(const stdfs::path& path) noexcept -> system_result<dynarray<meta::open_mode_to_char_type<Mode>>>;

            auto readfile_to(const stdfs::path& path, array_view<byte> output) noexcept -> system_result<usize>;
            auto readfile(const stdfs::path& path) noexcept -> system_result<dynarray<byte>>;

            template<open_mode Mode = open_mode::utf8>
            auto writefile(const stdfs::path& path, array_view<const meta::open_mode_to_char_type<Mode>> data) noexcept
              -> system_result<usize>;
            auto writefile(const stdfs::path& path, array_view<byte> data) noexcept -> system_result<usize>;
        } // namespace io
    }} // namespace stormkit::core

    template<>
    inline constexpr auto stormkit::meta::flag_trait<stormkit::io::access> = true;

    template<>
    inline constexpr auto stormkit::meta::flag_trait<stormkit::io::share_mode> = true;
} // namespace stormkit::core::io

////////////////////////////////////////////////////////////////////
///                      IMPLEMENTATION                          ///
////////////////////////////////////////////////////////////////////

namespace stdr = std::ranges;

namespace stormkit { inline namespace core { namespace io {
    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline file_descriptor<Mode>::file_descriptor(private_tag) noexcept {
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline file_descriptor<Mode>::~file_descriptor() noexcept {
        close();
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline file_descriptor<Mode>::file_descriptor(file_descriptor&& other) noexcept
        : m_descriptor { std::exchange(other.m_descriptor, invalid_handle) } {
        m_size = other.m_size.load();
        other.m_size.store(0);
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::operator=(file_descriptor&& other) noexcept -> file_descriptor& {
        if (this == &other) [[unlikely]]
            return *this;

        m_descriptor = std::exchange(other.m_descriptor, invalid_handle);
        m_size       = other.m_size.load();
        other.m_size.store(0);

        return *this;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::open(const stdfs::path& path, access access, share_mode share_mode) noexcept
      -> system_result<file_descriptor<Mode>> {
        auto out = file_descriptor<Mode> { private_token<file_descriptor<Mode>> };
        Try(out.do_init(path, access, share_mode));
        return { std::move(out) };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::allocate_and_open(const stdfs::path& path, access access, share_mode share_mode) noexcept
      -> system_result<heap_ptr<file_descriptor<Mode>>> {
        auto out = allocate_unsafe<file_descriptor<Mode>>(private_token<file_descriptor<Mode>>);
        Try(out->do_init(path, access, share_mode));
        return { std::move(out) };
    }

    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::is_open() const noexcept -> bool {
        return m_descriptor != invalid_handle;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::close() noexcept {
        if (is_open()) {
            flush();
#if STORMKIT_OS_IS_WINDOWS
            win32::CloseHandle
#else
            ::close
#endif
              (m_descriptor);
            m_descriptor = invalid_handle;
            m_size       = 0;
        }
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::read_to(array_view<byte> out) noexcept -> system_result<usize> {
        EXPECTS(m_descriptor != invalid_handle);
#if STORMKIT_OS_IS_WINDOWS
        // TODO support async WriteFileEx
        auto       ret     = win32::DWORD { 0 };
        const auto succeed = win32::ReadFile(m_descriptor,
                                             reinterpret_cast<void*>(stdr::data(out)),
                                             as<win32::DWORD>(stdr::size(out)),
                                             &ret,
                                             nullptr);
        if (not succeed) return std::unexpected { error_code::from_win32() };
#else
        const auto ret = ::read(m_descriptor, reinterpret_cast<void*>(stdr::data(out)), as<u32>(stdr::size(out)));
        if (ret == -1) return std::unexpected { error_code::from_errno() };
#endif

        return system_result<usize> { std::in_place, as<usize>(ret) };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::read_to(array_view<char> out) noexcept -> system_result<usize>
        requires(Mode == open_mode::utf8 or Mode == open_mode::ainsi)
    {
        return read_to(mutable_bytes_of(out));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::read_to(array_view<wchar> out) noexcept -> system_result<usize>
        requires(Mode == open_mode::wide)
    {
        return read_to(mutable_bytes_of(out));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::write(array_view<const byte> data) noexcept -> system_result<usize> {
        EXPECTS(m_descriptor != invalid_handle);
#if STORMKIT_OS_IS_WINDOWS
        // TODO support async WriteFileEx
        auto       ret     = win32::DWORD { 0 };
        const auto succeed = win32::WriteFile(m_descriptor,
                                              std::bit_cast<const void*>(stdr::data(data)),
                                              as<win32::DWORD>(stdr::size(data)),
                                              &ret,
                                              nullptr);
        if (not succeed) return std::unexpected { error_code::from_win32() };
#else
        const auto ret = ::write(m_descriptor, std::bit_cast<const void*>(stdr::data(data)), as<u32>(stdr::size(data)));
        if (ret == -1) return std::unexpected { error_code::from_errno() };
#endif

        return system_result<usize> { std::in_place, as<usize>(ret) };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::write(array_view<const char> data) noexcept -> system_result<usize>
        requires(Mode == open_mode::utf8 or Mode == open_mode::ainsi)
    {
        return write(bytes_of(data));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::write(array_view<const wchar> data) noexcept -> system_result<usize>
        requires(Mode == open_mode::wide)
    {
        return write(bytes_of(data));
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::flush() noexcept -> void {
        EXPECTS(m_descriptor != invalid_handle);
#if STORMKIT_OS_IS_WINDOWS
        win32::FlushFileBuffers(reinterpret_cast<win32::HANDLE>(m_descriptor));
#else
    #if STORMKIT_OS_IS_LINUX
        fdatasync
    #else
        fsync
    #endif
          (m_descriptor);
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::position() const noexcept -> usize {
        EXPECTS(m_descriptor != invalid_handle);
#if STORMKIT_OS_IS_WINDOWS
        auto current_position = win32::LARGE_INTEGER { .QuadPart = 0 };
        SetFilePointerEx(m_descriptor, win32::LARGE_INTEGER { .QuadPart = 0 }, &current_position, win32::FILE_CURRENT);
        return as<usize>(current_position.QuadPart);
#else
        return as<usize>(lseek(m_descriptor, 0, SEEK_CUR));
#endif
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    inline auto file_descriptor<Mode>::size() const noexcept -> usize {
        EXPECTS(m_descriptor != invalid_handle);
        if (m_size == 0) {
#if STORMKIT_OS_IS_WINDOWS
            auto       size    = win32::LARGE_INTEGER { .QuadPart = 0 };
            const auto succeed = win32::GetFileSizeEx(m_descriptor, &size);
            if (succeed) m_size = as<usize>(size.QuadPart);
#else
            const auto old_pos = lseek(m_descriptor, 0, SEEK_SET);
            m_size             = as<usize>(lseek(m_descriptor, 0, SEEK_END));
            lseek(m_descriptor, as<i32>(old_pos), SEEK_SET);
#endif
        }

        return m_size;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto file_descriptor<Mode>::native_descriptor() const noexcept -> native_handle_type {
        EXPECTS(m_descriptor != invalid_handle);
        return m_descriptor;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    inline auto file_descriptor<Mode>::do_init(const stdfs::path& path, access access, share_mode share_mode) noexcept
      -> system_result<void> {
        if (not has_flag_bit(access, access::unchecked)) {
            auto error_code_ = std::error_code {};
            if (has_flag_bit(access, access::read) and not stdfs::exists(path, error_code_))
                return std::unexpected { error_code::from_stderrc(std::errc::no_such_file_or_directory) };
            if (error_code_) return std::unexpected { error_code::from_stderror_code(std::move(error_code_)) };

            error_code_ = {};
            if (stdfs::is_directory(path, error_code_))
                return std::unexpected { error_code::from_stderrc(std::errc::is_a_directory) };
            if (error_code_ and error_code_ != std::errc::no_such_file_or_directory)
                return std::unexpected { error_code::from_stderror_code(std::move(error_code_)) };
        }

#if STORMKIT_OS_IS_WINDOWS
        const auto path_as_string = [&path]() noexcept -> std::string {
            auto ec = std::error_code {};
            auto p  = path;

            if (not p.is_absolute()) p = stdfs::absolute(p, ec);
            if (ec) p = path;

            p = p.lexically_normal();

            auto native = p.string();
            std::ranges::replace(native, '/', '\\');

            if (native.starts_with(R"(\\?\\)")) return native;
            if (native.starts_with(R"(\\)")) return R"(\\?\UNC\)" + native.substr(2);

            return R"(\\?\\)" + native;
        }();

        const auto win32_access = [&access]() noexcept -> win32::DWORD {
            if (has_flag_bit(access, io::access::read)) return win32::GENERIC_READ;
            else if (has_flag_bit(access, io::access::write))
                return win32::GENERIC_WRITE;
            else
                return win32::GENERIC_WRITE | win32::GENERIC_READ;
            std::unreachable();
        }();

        const auto win32_share_mode = [&share_mode] noexcept -> win32::DWORD {
            auto out = win32::DWORD { 0 };

            if (has_flag_bit(share_mode, io::share_mode::read)) out |= win32::FILE_SHARE_READ;
            if (has_flag_bit(share_mode, io::share_mode::write)) out |= win32::FILE_SHARE_WRITE;

            return out;
        }();

        const auto win32_disposition = has_flag_bit(access, io::access::truncate) ? win32::CREATE_ALWAYS : win32::OPEN_ALWAYS;

        const auto ret = win32::CreateFileA(stdr::data(path_as_string),
                                            win32_access,
                                            win32_share_mode,
                                            nullptr,
                                            win32_disposition,
                                            win32::FILE_ATTRIBUTE_NORMAL,
                                            win32::INVALID_HANDLE_VALUE);
        if (ret == win32::INVALID_HANDLE_VALUE) return std::unexpected { error_code::from_win32() };
#else
        const auto posix_access = [&access]() noexcept {
            auto out = 0;
            if (has_flag_bit(access, access::read) and has_flag_bit(access, access::write)) out = O_RDWR;
            else if (has_flag_bit(access, access::read))
                out = O_RDONLY;
            else if (has_flag_bit(access, access::write))
                out = O_WRONLY | O_CREAT;
            if (has_flag_bit(access, access::truncate)) out |= O_TRUNC;
            return out;
        }();

        const auto ret = ::open(path.c_str(), posix_access, 0666);
        if (ret == -1) return std::unexpected { error_code::from_errno() };
#endif
        m_descriptor = ret;
        return {};
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto readfile_to(const stdfs::path& path, array_view<meta::open_mode_to_char_type<Mode>> out) noexcept
      -> system_result<usize> {
        TryTo(file, (text_file<Mode>::open(path, access::read)));
        ENSURES(stdr::size(out) >= file.size());
        TryTo(readed, file.read_to(out));
        return { readed };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
    STORMKIT_FORCE_INLINE
    inline auto readfile(const stdfs::path& path) noexcept -> system_result<dynarray<meta::open_mode_to_char_type<Mode>>> {
        TryTo(file, (text_file<Mode>::open(path, access::read)));
        auto out = dynarray<meta::open_mode_to_char_type<Mode>> {};
        out.resize(file.size());
        TryTo(readed, file.read_to(out));
        out.resize(readed);
        return out;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto readfile_to(const stdfs::path& path, array_view<byte> out) noexcept -> system_result<usize> {
        TryTo(file, binary_file::open(path, access::read));
        TryTo(readed, file.read_to(out));
        return { readed };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto readfile(const stdfs::path& path) noexcept -> system_result<dynarray<byte>> {
        TryTo(file, (binary_file::open(path, access::read)));
        auto out = dynarray<byte> {};
        out.resize(file.size());
        TryTo(readed, file.read_to(out));
        out.resize(readed);
        return out;
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    template<open_mode Mode>
        STORMKIT_FORCE_INLINE
    inline auto writefile(const stdfs::path& path, array_view<const meta::open_mode_to_char_type<Mode>> data) noexcept
      -> system_result<usize> {
        TryTo(file, (text_file<Mode>::open(path, access::write)));
        TryTo(writed, file.write(data));
        return { writed };
    }

    ////////////////////////////////////////
    ////////////////////////////////////////
    STORMKIT_FORCE_INLINE
    inline auto writefile(const stdfs::path& path, array_view<byte> data) noexcept -> system_result<usize> {
        TryTo(file, (binary_file::open(path, access::write)));
        TryTo(writed, file.write(data));
        return { writed };
    }
}}} // namespace stormkit::core::io
