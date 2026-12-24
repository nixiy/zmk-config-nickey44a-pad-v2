#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

struct contacts {
    uint32_t start, changed;
    uint8_t count, peak, held, travel;
    bool blocked, consumed;
};

enum contact_result { PASS_FRAME, CONSUME_FRAME, MIDDLE_TAP };

static inline bool hold_pending(const struct contacts *s) {
    return !s->blocked && !s->held && s->count >= 2 && s->count <= 3;
}

// Keep ownership until all fingers leave, including staggered releases.
static inline enum contact_result contact_frame(struct contacts *s, uint32_t now,
        uint8_t n, int dx, int dy, bool scrolling, uint32_t tap_ms) {
    if (!n) {
        bool tap = tap_ms && s->peak == 3 && !s->blocked && now - s->start <= tap_ms;
        bool consume = s->peak >= 3 || s->held || s->consumed;
        *s = (struct contacts){.consumed = consume};
        return tap ? MIDDLE_TAP : consume ? CONSUME_FRAME : PASS_FRAME;
    }
    if (!s->count) {
        *s = (struct contacts){.start = now};
    }
    if (n != s->count) {
        if (s->held || n > 3 || (n < s->count && !tap_ms)) {
            s->blocked = true;
        }
        s->count = n;
        s->changed = now;
        if (n > s->peak) {
            s->peak = n;
        }
    }
    if (s->held || s->consumed) {
        s->consumed = true;
        return CONSUME_FRAME;
    }
    if (!s->blocked && (tap_ms || n >= 2)) {
        int travel = s->travel + abs(dx) + abs(dy);
        if (travel >= 16 || (scrolling && (dx || dy))) {
            s->blocked = true;
        } else {
            s->travel = travel;
        }
    }
    return s->peak >= 3 ? CONSUME_FRAME : PASS_FRAME;
}
