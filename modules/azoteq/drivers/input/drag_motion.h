#pragma once

#include <stdbool.h>
#include <stdint.h>

// IQS5xx-B000 sections 5.2 and 8.1. Each contact keeps its own 7-byte slot.
// During scrolling the relative registers contain only one axis.
#define TPS43_SLOT_SIZE 7
#define TPS43_SLOT_BYTES (5 * TPS43_SLOT_SIZE)

struct drag_point {
    uint16_t x, y;
    uint8_t slot, count;
};

static inline void track_drag(struct drag_point *p, uint8_t count, const uint8_t *slots,
                              int16_t *dx, int16_t *dy) {
    uint8_t previous = p->count;
    p->count = count;
    if (count == 1 && previous <= 1) {
        return; // Keep the native single-finger deltas.
    }
    *dx = *dy = 0;
    if (count < 2 || count > 3) {
        return;
    }
    for (int i = 0; i < TPS43_SLOT_BYTES; i += TPS43_SLOT_SIZE) {
        const uint8_t *s = &slots[i];
        if (!s[4] && !s[5]) {
            continue; // No touch strength.
        }
        uint16_t x = (s[0] << 8) | s[1];
        uint16_t y = (s[2] << 8) | s[3];
        if (previous == count && p->slot == i) {
            *dx = (int)x - p->x;
            *dy = (int)y - p->y;
        }
        p->x = x;
        p->y = y;
        p->slot = i;
        return;
    }
    p->slot = UINT8_MAX;
}
