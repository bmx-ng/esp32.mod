/* Copyright (c) 2026 Bruce A Henderson and contributors. SPDX-License-Identifier: Zlib */
#pragma once
#include <stdint.h>
#include <string.h>

static void rgb_copy_region(
        int32_t stride, uint8_t *destination,
        const uint8_t *source, int32_t x0, int32_t y0,
        int32_t x1, int32_t y1) {
    const size_t row_bytes = (size_t)(x1 - x0) * 2U;
    for (int32_t row = y0; row < y1; ++row) {
        memcpy(destination + (size_t)row * stride + (size_t)x0 * 2U,
            source + (size_t)row * stride + (size_t)x0 * 2U,
            row_bytes);
    }
}

/* Estimate one memcpy setup as 16 RGB565 pixels. Count overlapping rows
   each time they would be copied. A tie favors the simpler enclosing box. */
static inline int rgb_prefer_separate(const int32_t *width, const int32_t *height,
        int32_t count, int32_t box_width, int32_t box_height) {
    const int64_t row_cost = 16;
    int64_t remaining = (box_width + row_cost) * box_height;
    for (int32_t i = 0; i < count; ++i) {
        remaining -= (width[i] + row_cost) * height[i];
        if (remaining <= 0) return 0;
    }
    return 1;
}

static inline void rgb_copy_damage(uint8_t *dst, const uint8_t *src, int32_t stride,
        const int32_t *x, const int32_t *y, const int32_t *w, const int32_t *h,
        int32_t count, int32_t left, int32_t top, int32_t right, int32_t bottom,
        int separate) {
    if (separate) {
        for (int32_t i = 0; i < count; ++i) {
            rgb_copy_region(stride, dst, src, x[i], y[i], x[i]+w[i], y[i]+h[i]);
        }
    } else {
        rgb_copy_region(stride, dst, src, left, top, right, bottom);
    }
}
