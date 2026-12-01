// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#include <csetjmp>
#include <cstdio>

#include <png.h>

export module stormkit.image:png;

import std;

import stormkit.core;
import stormkit.image;
import stormkit.math;

namespace stdfs = std::filesystem;

export namespace stormkit::image::details {
    [[nodiscard]]
    auto load_png(array_view<const byte>) noexcept -> image::result<image>;

    [[nodiscard]]
    auto save_png(const image&, const stdfs::path&) noexcept -> image::result<void>;

    [[nodiscard]]
    auto save_png(const image&) noexcept -> image::result<dynarray<byte>>;
} // namespace stormkit::image::details

namespace stdr = std::ranges;

namespace stormkit::image::details {
    namespace png {
        struct read_param {
            usize                   readed;
            array_view<const byte>& data;
        };

        struct write_param {
            dynarray<byte>& data;
        };

        /////////////////////////////////////
        /////////////////////////////////////
        static auto read_func(png_struct* ps, png_byte* d, png_size_t length) noexcept -> void {
            auto& param = *std::bit_cast<read_param*>(png_get_io_ptr(ps));

            auto _d   = array_view { std::bit_cast<byte*>(d), length };
            auto data = param.data.subspan(param.readed, length);

            stdr::copy(data, stdr::begin(_d));

            param.readed += length;
        }

        /////////////////////////////////////
        /////////////////////////////////////
        static auto write_func(png_struct* ps, png_byte* d, png_size_t length) -> void {
            auto& param = *std::bit_cast<write_param*>(png_get_io_ptr(ps));

            auto _d = array_view { std::bit_cast<byte*>(d), length };
            param.data.reserve(std::size(param.data) + length);

            stdr::copy(_d, std::back_inserter(param.data));
        }
    } // namespace png

    /////////////////////////////////////
    /////////////////////////////////////
    auto load_png(array_view<const byte> data) noexcept -> image::result<image> {
        auto image_memory = dynarray<byte> {};
        auto format       = image_format {};
        auto extent       = math::uextent3 {};

        auto read_param = png::read_param { 8u, data };

        auto sig = std::bit_cast<png_const_bytep>(std::data(data));
        if (!png_check_sig(sig, 8u)) return std::unexpected { status_code(image_status_code::failed_to_parse) };
        // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
        //                                .str_error = "[libpng] Failed to validate PNG signature" });

        auto png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!png_ptr) return std::unexpected { status_code(image_status_code::failed_to_parse) };
        // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
        //                                .str_error = "[libpng] Failed to init (png_create_read_struct)" });

        auto info_ptr = png_create_info_struct(png_ptr);
        if (!info_ptr) {
            png_destroy_read_struct(&png_ptr, nullptr, nullptr);
            return std::unexpected { status_code(image_status_code::failed_to_parse) };
            // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
            //                                .str_error = "[libpng] Failed to init (png_create_info_struct)" });
        }

        png_set_read_fn(png_ptr, &read_param, png::read_func);
        png_set_sig_bytes(png_ptr, 8);
        png_read_info(png_ptr, info_ptr);

        auto bit_depth  = 0;
        auto color_type = 0;

        png_get_IHDR(png_ptr,
                     info_ptr,
                     &extent->width.value(),
                     &extent->height.value(),
                     &bit_depth,
                     &color_type,
                     nullptr,
                     nullptr,
                     nullptr);

        if (color_type == PNG_COLOR_TYPE_GRAY) png_set_expand_gray_1_2_4_to_8(png_ptr);
        else if (color_type == PNG_COLOR_TYPE_PALETTE) {
            png_set_palette_to_rgb(png_ptr);
            png_set_filler(png_ptr, 0xFF, PNG_FILLER_AFTER);
        }
        if (bit_depth < 8) png_set_packing(png_ptr);
        if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptr);

        png_get_IHDR(png_ptr,
                     info_ptr,
                     &extent->width.value(),
                     &extent->height.value(),
                     &bit_depth,
                     &color_type,
                     nullptr,
                     nullptr,
                     nullptr);

        switch (color_type) {
            case PNG_COLOR_TYPE_GRAY: {
                if (bit_depth == 8) format = image_format::r8_unorm;
                else if (bit_depth == 16)
                    format = image_format::r16_unorm;

                break;
            }
            case PNG_COLOR_TYPE_GRAY_ALPHA: {
                if (bit_depth == 8) format = image_format::rg8_unorm;
                else if (bit_depth == 16)
                    format = image_format::rg16_unorm;

                break;
            }
            case PNG_COLOR_TYPE_RGB: {
                if (bit_depth == 8) format = image_format::rgb8_unorm;
                else if (bit_depth == 16)
                    format = image_format::rgb16_unorm;

                break;
            }
            case PNG_COLOR_TYPE_RGB_ALPHA: {
                if (bit_depth == 8) format = image_format::rgba8_unorm;
                else if (bit_depth == 16)
                    format = image_format::rgba16_unorm;

                break;
            }
            case PNG_COLOR_TYPE_PALETTE: {
                if (bit_depth == 8) format = image_format::rgba8_unorm;
                else if (bit_depth == 16)
                    format = image_format::rgba16_unorm;

                break;
            }

            default: break;
        }

        png_read_update_info(png_ptr, info_ptr);

        const auto row_bytes = png_get_rowbytes(png_ptr, info_ptr);
        image_memory.resize(extent->height.value() * row_bytes);

        auto row_pointers = dynarray<byte*> { extent->height.value(), nullptr };

        auto buff_pos = std::data(image_memory);

        for (auto i : range(extent->height.value())) row_pointers[i] = &buff_pos[row_bytes * i];

        png_read_image(png_ptr, std::bit_cast<png_bytepp>(std::data(row_pointers)));
        png_read_end(png_ptr, info_ptr);

        png_destroy_info_struct(png_ptr, &info_ptr);
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);

        auto image_data = image::image::image_data_t {
            .extent            = std::move(extent),
            .channel_count     = get_format_channel_count(format),
            .bytes_per_channel = get_format_component_size(format),
            .layers            = 1u,
            .faces             = 1u,
            .mip_levels        = 1u,
            .format            = format,
            .data              = std::move(image_memory)
        };

        return image { std::move(image_data) };
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto save_png(const image&, const stdfs::path&) noexcept -> image::result<void> {
        assert(false, "Not implemented yet !");
        return {};
    }

    /////////////////////////////////////
    /////////////////////////////////////
    auto save_png(const image& image) noexcept -> image::result<dynarray<byte>> {
        auto output = dynarray<byte> {};

        auto write_param = png::write_param { output };

        auto png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!png_ptr) return std::unexpected { status_code(image_status_code::failed_to_parse) };
        // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
        //                                .str_error = "[libpng] Failed to init (png_create_write_struct)" });

        auto info_ptr = png_create_info_struct(png_ptr);
        if (!info_ptr) {
            png_destroy_write_struct(&png_ptr, nullptr);
            return std::unexpected { status_code(image_status_code::failed_to_parse) };
            // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
            //                                .str_error = "[libpng] Failed to init (png_create_info_struct)" });
        }

        if (setjmp(png_jmpbuf(png_ptr))) {
            png_destroy_info_struct(png_ptr, &info_ptr);
            png_destroy_write_struct(&png_ptr, nullptr);
            return std::unexpected { status_code(image_status_code::failed_to_parse) };
            // return std::unexpected(Error { .reason    = Reason::FAILED_TO_PARSE,
            //                                .str_error = "[libpng] Unkown error during png creation" });
        }

        png_set_write_fn(png_ptr, &write_param, png::write_func, nullptr);

        const auto& data = image.image_data();

        png_set_IHDR(png_ptr,
                     info_ptr,
                     data.extent->width.value(),
                     data.extent->height.value(),
                     8,
                     PNG_COLOR_TYPE_RGB_ALPHA,
                     PNG_INTERLACE_NONE,
                     PNG_COMPRESSION_TYPE_DEFAULT,
                     PNG_FILTER_TYPE_DEFAULT);
        png_write_info(png_ptr, info_ptr);

        auto rows = dynarray<byte*> { data.extent->height.value(), nullptr };
        for (auto i : range(data.extent->height.value()))
            rows[i] = const_cast<
              byte*>(&data.data[i * data.extent->width.value() * data.channel_count * data.bytes_per_channel]); // TODO Fix this
                                                                                                                // shit

        png_set_rows(png_ptr, info_ptr, std::bit_cast<png_bytepp>(std::data(rows)));
        png_write_png(png_ptr, info_ptr, PNG_TRANSFORM_IDENTITY, nullptr);
        png_write_end(png_ptr, info_ptr);

        png_destroy_info_struct(png_ptr, &info_ptr);
        png_destroy_write_struct(&png_ptr, nullptr);

        return output;
    }
} // namespace stormkit::image::details
