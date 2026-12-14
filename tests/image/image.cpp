// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

import std;

import stormkit.core;
import stormkit.image;
import stormkit.math;
import stormkit.test;

#include <stormkit/test/test_macro.hpp>

using namespace stormkit;

namespace stdr  = std::ranges;
namespace stdfs = std::filesystem;

namespace {
    auto _ = test::test_suite {
        "image.image",
        {
          { "image.format.channel_count",
            [] static noexcept {
                EXPECTS(image::get_format_channel_count(image::image_format::r8_unorm) == 1u);
                EXPECTS(image::get_format_channel_count(image::image_format::rg16f) == 2u);
                EXPECTS(image::get_format_channel_count(image::image_format::rgb8_unorm) == 3u);
                EXPECTS(image::get_format_channel_count(image::image_format::bgr8_unorm) == 3u);
                EXPECTS(image::get_format_channel_count(image::image_format::rgba8_unorm) == 4u);
                EXPECTS(image::get_format_channel_count(image::image_format::srgba8) == 4u);
                EXPECTS(image::get_format_channel_count(image::image_format::undefined) == 0u);
            } },
          { "image.format.component_size",
            [] static noexcept {
                EXPECTS(image::get_format_component_size(image::image_format::r8_unorm) == 1u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba8_unorm) == 1u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba8i) == 1u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba8u) == 1u);
                EXPECTS(image::get_format_component_size(image::image_format::srgba8) == 1u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba16_unorm) == 2u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba16_snorm) == 2u);
                EXPECTS(image::get_format_component_size(image::image_format::rgb16_snorm) == 2u);
                EXPECTS(image::get_format_component_size(image::image_format::r16f) == 2u);
                EXPECTS(image::get_format_component_size(image::image_format::rgba32f) == 4u);
                EXPECTS(image::get_format_component_size(image::image_format::rgb32u) == 4u);
                EXPECTS(image::get_format_component_size(image::image_format::undefined) == 0u);
            } },
          { "image.create",
            [] static noexcept {
                const auto img = image::image {
                    math::uextent3 { 2u, 3u, 1u },
                    image::image_format::rgba8_unorm
                };
                EXPECTS((img.extent() == math::uextent3 { 2u, 3u, 1u }));
                EXPECTS(img.format() == image::image_format::rgba8_unorm);
                EXPECTS(img.channel_count() == 4u);
                EXPECTS(img.bytes_per_channel() == 1u);
                EXPECTS(img.layers() == 1u);
                EXPECTS(img.faces() == 1u);
                EXPECTS(img.mip_levels() == 1u);
                EXPECTS(img.size() == 24u);
                EXPECTS(stdr::all_of(img.data(), [](const auto b) noexcept { return b == byte { 0u }; }));
            } },
          { "image.pixel",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 2u, 2u, 1u },
                    image::image_format::rgba8_unorm
                };

                auto pixel = img.pixel(math::uvec3 { 1u, 1u, 0u });
                EXPECTS(pixel.size() == 4u);
                pixel[0] = byte { 10u };
                pixel[1] = byte { 20u };
                pixel[2] = byte { 30u };
                pixel[3] = byte { 255u };

                // id = x + y * width
                const auto by_id = img.pixel(1u + 1u * 2u);
                EXPECTS(by_id[0] == byte { 10u });
                EXPECTS(by_id[1] == byte { 20u });
                EXPECTS(by_id[2] == byte { 30u });
                EXPECTS(by_id[3] == byte { 255u });

                const auto untouched = img.pixel(0u);
                EXPECTS(stdr::all_of(untouched, [](const auto b) noexcept { return b == byte { 0u }; }));
            } },
          { "image.convert_to",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 1u, 2u, 1u },
                    image::image_format::rgba8_unorm
                };
                img.pixel(0u)[0] = byte { 10u };
                img.pixel(0u)[1] = byte { 20u };
                img.pixel(0u)[2] = byte { 30u };
                img.pixel(0u)[3] = byte { 255u };
                img.pixel(1u)[0] = byte { 255u };
                img.pixel(1u)[1] = byte { 0u };
                img.pixel(1u)[2] = byte { 128u };
                img.pixel(1u)[3] = byte { 200u };

                const auto rgb = img.convert_to(image::image_format::rgb8_unorm);
                EXPECTS(rgb.format() == image::image_format::rgb8_unorm);
                EXPECTS(rgb.channel_count() == 3u);
                EXPECTS(rgb.bytes_per_channel() == 1u);
                EXPECTS(rgb.size() == 6u);
                EXPECTS(rgb.pixel(0u)[0] == byte { 10u });
                EXPECTS(rgb.pixel(0u)[1] == byte { 20u });
                EXPECTS(rgb.pixel(0u)[2] == byte { 30u });
                EXPECTS(rgb.pixel(1u)[0] == byte { 255u });
                EXPECTS(rgb.pixel(1u)[1] == byte { 0u });
                EXPECTS(rgb.pixel(1u)[2] == byte { 128u });

                const auto back = rgb.convert_to(image::image_format::rgba8_unorm);
                EXPECTS(back.format() == image::image_format::rgba8_unorm);
                EXPECTS(back.size() == 8u);
                EXPECTS(back.pixel(0u)[0] == byte { 10u });
                EXPECTS(back.pixel(0u)[1] == byte { 20u });
                EXPECTS(back.pixel(0u)[2] == byte { 30u });
                EXPECTS(back.pixel(0u)[3] == byte { 255u });
                EXPECTS(back.pixel(1u)[3] == byte { 255u });

                const auto same = img.convert_to(image::image_format::rgba8_unorm);
                EXPECTS(same.format() == image::image_format::rgba8_unorm);
                EXPECTS(same.size() == img.size());
                EXPECTS(stdr::equal(same.data(), img.data()));
            } },
          { "image.flip_x",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 2u, 1u, 1u },
                    image::image_format::rgba8_unorm
                };
                img.pixel(0u)[0] = byte { 1u };
                img.pixel(0u)[1] = byte { 2u };
                img.pixel(1u)[0] = byte { 3u };
                img.pixel(1u)[1] = byte { 4u };

                const auto flipped = img.flip_x();
                EXPECTS(flipped.pixel(0u)[0] == byte { 3u });
                EXPECTS(flipped.pixel(0u)[1] == byte { 4u });
                EXPECTS(flipped.pixel(1u)[0] == byte { 1u });
                EXPECTS(flipped.pixel(1u)[1] == byte { 2u });

                const auto twice = flipped.flip_x();
                EXPECTS(stdr::equal(twice.data(), img.data()));
            } },
          { "image.flip_y",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 1u, 2u, 1u },
                    image::image_format::rgba8_unorm
                };
                img.pixel(0u)[0] = byte { 7u };
                img.pixel(1u)[0] = byte { 9u };

                const auto flipped = img.flip_y();
                EXPECTS(flipped.pixel(0u)[0] == byte { 9u });
                EXPECTS(flipped.pixel(1u)[0] == byte { 7u });
            } },
          { "image.flip_z",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 1u, 1u, 2u },
                    image::image_format::rgba8_unorm
                };
                img.pixel(math::uvec3 { 0u, 0u, 0u })[0] = byte { 1u };
                img.pixel(math::uvec3 { 0u, 0u, 1u })[0] = byte { 2u };

                const auto flipped = img.flip_z();
                EXPECTS((flipped.pixel(math::uvec3 { 0u, 0u, 0u })[0] == byte { 2u }));
                EXPECTS((flipped.pixel(math::uvec3 { 0u, 0u, 1u })[0] == byte { 1u }));
            } },
          { "image.png_roundtrip",
            [] static noexcept {
                auto img = image::image {
                    math::uextent3 { 2u, 2u, 1u },
                    image::image_format::rgba8_unorm
                };
                img.pixel(0u)[0] = byte { 10u };
                img.pixel(0u)[1] = byte { 20u };
                img.pixel(0u)[2] = byte { 30u };
                img.pixel(0u)[3] = byte { 255u };
                img.pixel(3u)[0] = byte { 200u };
                img.pixel(3u)[1] = byte { 150u };
                img.pixel(3u)[2] = byte { 100u };
                img.pixel(3u)[3] = byte { 50u };

                const auto saved = img.save_to_memory(image::image_codec::png);
                if (not saved.has_value()) return;
                EXPECTS(saved.has_value());

                const auto& bytes = *saved;
                EXPECTS(bytes.size() >= 8u);
                EXPECTS(bytes[0] == byte { 0x89 });
                EXPECTS(bytes[1] == byte { 0x50 });
                EXPECTS(bytes[2] == byte { 0x4E });
                EXPECTS(bytes[3] == byte { 0x47 });
                EXPECTS(bytes[4] == byte { 0x0D });
                EXPECTS(bytes[5] == byte { 0x0A });
                EXPECTS(bytes[6] == byte { 0x1A });
                EXPECTS(bytes[7] == byte { 0x0A });

                auto       loaded = image::image {};
                const auto res    = loaded.load_from_memory(bytes, image::image_codec::autodetect);
                if (not res.has_value()) return;
                EXPECTS(res.has_value());

                EXPECTS(loaded.format() == image::image_format::rgba8_unorm);
                EXPECTS((loaded.extent() == math::uextent3 { 2u, 2u, 1u }));
                EXPECTS(loaded.channel_count() == 4u);
                EXPECTS(loaded.bytes_per_channel() == 1u);
                EXPECTS(loaded.size() == img.size());
                EXPECTS(stdr::equal(loaded.data(), img.data()));
            } },
          { "image.load_from_file.invalid_format",
            [] static noexcept {
                const auto stamp = std::chrono::duration_cast<
                                     std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch())
                                     .count();
                const auto dir   = stdfs::temp_directory_path() / std::format("stormkit_image_tests_{}", stamp);
                const auto path  = dir / "not_an_image.xyz";

                stdfs::create_directories(dir);
                {
                    std::ofstream file { path, std::ios::binary };
                    file << "this is definitely not an image";
                }

                auto       img = image::image {};
                const auto res = img.load_from_file(path);
                EXPECTS(not res.has_value());

                std::error_code ec;
                stdfs::remove_all(dir, ec);
            } },
          }
    };
} // namespace