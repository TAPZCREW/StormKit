// Copyright (C) 2026 Arthur LAURENT <arthur.laurent4@gmail.com>
// This file is subject to the license terms in the LICENSE file
// found in the top-level of this distribution

#include "assert.hpp"

import stormkit.core;

/////////////////////////////////////
/////////////////////////////////////
void vma_assert(bool val, char* expr) {
    stormkit::assert(val, expr);
}
