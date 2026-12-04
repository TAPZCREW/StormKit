// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

module;

#if defined(__cpp_lib_submdspan) and __cpp_lib_submdspan >= 202306L
    #define POLYFILL_SUBMDSPAN false
#else
    #define POLYFILL_SUBMDSPAN true
    #include <mdspan/mdspan.hpp>
#endif

export module mdspan;

#if not POLYFILL_SUBMDSPAN
import std;
#endif

#if not POLYFILL_SUBMDSPAN
export namespace std26 {
    using std::canonical_slices;
    using std::default_accessor;
    using std::dextents;
    using std::extent_slice;
    using std::extents;
    using std::layout_left;
    using std::layout_left_padded;
    using std::layout_right;
    using std::layout_right_padded;
    using std::layout_stride;
    using std::mdspan;
    using std::range_slice;
    using std::subextents;
    using std::submdspan;
    using std::submdspan_mapping_result;

    #if defined(__cpp_lib_dims)
    using std::dims;
    #endif

    inline constexpr auto full_extent    = std::full_extent;
    inline constexpr auto dynamic_extent = std::dynamic_extent;
} // namespace std26
#else
export namespace std26 {
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::canonical_slices;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::default_accessor;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::dextents;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::dims;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::extent_slice;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::extents;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::layout_left;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::layout_left_padded;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::layout_right;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::layout_right_padded;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::layout_stride;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::mdspan;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::range_slice;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::subextents;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::submdspan;
    using ::MDSPAN_IMPL_STANDARD_NAMESPACE::submdspan_mapping_result;

    inline constexpr auto full_extent    = ::MDSPAN_IMPL_STANDARD_NAMESPACE::full_extent;
    inline constexpr auto dynamic_extent = ::MDSPAN_IMPL_STANDARD_NAMESPACE::dynamic_extent;
} // namespace std26
#endif
