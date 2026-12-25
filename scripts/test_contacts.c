#include <assert.h>
#include "../modules/azoteq/drivers/input/contacts.h"

#include "../modules/azoteq/drivers/input/drag_motion.h"

static void test_motion(void) {
    struct drag_point point = {0};
    uint8_t slots[TPS43_SLOT_BYTES] = {0};
    int16_t x = 7, y = -3;
    track_drag(&point, 1, slots, &x, &y);
    assert(x == 7 && y == -3);
    for (int n = 2; n <= 3; ++n) {
        slots[1] = 50;
        slots[3] = 50;
        slots[5] = 1;
        track_drag(&point, n, slots, &x, &y);
        assert(!x && !y);
        slots[1] += 8;
        slots[3] -= 6;
        track_drag(&point, n, slots, &x, &y);
        assert(x == 8 && y == -6);
        slots[5] = 0;
        slots[12] = 1;
        track_drag(&point, n, slots, &x, &y);
        assert(!x && !y);
    }
    track_drag(&point, 0, slots, &x, &y);
    assert(!x && !y);
}

int main(void) {
    test_motion();
    struct contacts s = {0};
    for (int n = 2; n <= 3; ++n) {
        contact_frame(&s, 0, 1, 0, 0, false, 0);
        contact_frame(&s, 30, n, 0, 0, false, 0);
        assert(hold_pending(&s) && s.changed == 30);
        s.held = n;
        assert(contact_frame(&s, 240, n, 30, 5, true, 0) == CONSUME_FRAME);
        assert(contact_frame(&s, 250, n - 1, 0, 0, false, 0) == CONSUME_FRAME);
        s.held = 0;
        assert(!hold_pending(&s));
        assert(contact_frame(&s, 260, 0, 0, 0, false, 0) == CONSUME_FRAME);
        assert(contact_frame(&s, 270, 0, 0, 0, false, 0) == CONSUME_FRAME);
    }
    assert(contact_frame(&s, 300, 2, 0, 2, true, 0) == PASS_FRAME);
    assert(!hold_pending(&s));
    assert(contact_frame(&s, 350, 0, 0, 0, false, 0) == PASS_FRAME);
    for (int n = 1; n <= 3; ++n) {
        contact_frame(&s, n * 10, n, 0, 0, false, 250);
    }
    assert(contact_frame(&s, 80, 2, 0, 0, false, 250) == CONSUME_FRAME);
    assert(contact_frame(&s, 90, 1, 0, 0, false, 250) == CONSUME_FRAME);
    assert(contact_frame(&s, 100, 0, 0, 0, false, 250) == MIDDLE_TAP);
    assert(contact_frame(&s, 110, 0, 0, 0, false, 250) == CONSUME_FRAME);
    for (int i = 0; i < 3; ++i) {
        contact_frame(&s, 0, i == 0 ? 4 : 3, i == 1 ? 20 : 0, 0, false, 250);
        assert(contact_frame(&s, i == 2 ? 251 : 100, 0, 0, 0, false, 250) == CONSUME_FRAME);
    }
    return 0;
}
