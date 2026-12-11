/* Copyright (c) 2026 Bruce A Henderson and contributors. SPDX-License-Identifier: Zlib */
#include <assert.h>
#include "../drivers.mod/displays.mod/rgb.mod/native/esp32_rgb_preserve.h"

static void check(int second_x, int expected_separate) {
    enum { pitch = 96, rows = 4 };
    uint8_t source[pitch * rows], destination[pitch * rows];
    const int32_t x[] = {1, second_x}, y[] = {1, 1};
    const int32_t w[] = {4, 4}, h[] = {2, 2};
    int right = second_x + 4;
    int separate = rgb_prefer_separate(w, h, 2, right - 1, 2);
    assert(separate == expected_separate);
    memset(source, 1, sizeof(source));
    memset(destination, 0, sizeof(destination));
    rgb_copy_damage(destination, source, pitch, x, y, w, h, 2, 1, 1, right, 3, separate);
    for (int row = 0; row < rows; ++row) {
        for (int byte = 0; byte < pitch; ++byte) {
            int col = byte / 2;
            int covered = row >= 1 && row < 3 && col >= 1 && col < right;
            if (separate && col >= 5 && col < second_x) covered = 0;
            assert(destination[row * pitch + byte] == covered);
        }
    }
}

int main(void) {
    check(2, 0);  /* overlapping */
    check(5, 0);  /* touching */
    check(21, 0); /* equal estimated cost */
    check(35, 1); /* sparse */
    return 0;
}
