#define DT_DRV_COMPAT nickey_drag_modifiers

#include <drivers/input_processor.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/modifiers.h>
#include <zmk/hid.h>
#include <zmk/endpoints.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <azoteq/tps43.h>

// Internal cancellation event on the split proxy.
#define TPS43_DRAG_CANCEL 0x41

#define RIGHT_PAD DEVICE_DT_GET(DT_INST_PHANDLE(0, pointer))
#define LEFT_PAD DEVICE_DT_GET(DT_INST_PHANDLE(0, buttons))

// Both listeners run in the input thread. Only the driver's mode flag crosses threads.
static uint16_t held_button;
static uint8_t modifier;
static bool touching;
static bool middle_pending;
static int32_t initial_dx, initial_dy;

static void set_modifier(uint8_t next) {
    if (next == modifier) {
        return;
    }
    if (modifier) {
        zmk_hid_unregister_mods(modifier);
    }
    modifier = next;
    if (modifier) {
        zmk_hid_register_mods(modifier);
    }
    zmk_endpoints_send_report(HID_USAGE_KEY);
}

static void press_middle(void) {
    middle_pending = false;
    zmk_hid_mouse_button_press(INPUT_BTN_2 - INPUT_BTN_0);
    zmk_endpoints_send_mouse_report();
}

static void finish_drag(bool cancelled) {
    tps43_set_pointer_mode(RIGHT_PAD, false);
    if (middle_pending && !cancelled) {
        // A stationary hold still produces a click on normal release.
        press_middle();
    }
    if (!middle_pending) {
        // The drop must reach the host while the modifier is still down.
        zmk_hid_mouse_button_release(held_button - INPUT_BTN_0);
        zmk_endpoints_send_mouse_report();
    }
    middle_pending = false;
    held_button = 0;
    set_modifier(0);
}

static int process_drag(const struct device *dev, struct input_event *evt,
                        uint32_t param1, uint32_t param2, struct zmk_input_processor_state *state) {
    if (evt->dev == LEFT_PAD) {
        if (evt->type == INPUT_EV_MSC && evt->code == TPS43_DRAG_CANCEL) {
            touching = false;
            if (held_button) {
                finish_drag(true);
            }
            return ZMK_INPUT_PROC_STOP;
        }
        if (evt->type != INPUT_EV_KEY) {
            return ZMK_INPUT_PROC_CONTINUE;
        }
        if (evt->code == INPUT_BTN_TOUCH) {
            touching = evt->value;
        } else if (evt->code >= INPUT_BTN_0 && evt->code <= INPUT_BTN_2) {
            if (evt->value && touching && !held_button) {
                held_button = evt->code;
                tps43_set_pointer_mode(RIGHT_PAD, true);
                if (held_button == INPUT_BTN_2) {
                    // CAD tools can choose the navigation mode at mouse-down.
                    middle_pending = true;
                    initial_dx = initial_dy = 0;
                    return ZMK_INPUT_PROC_STOP;
                }
            } else if (!evt->value && evt->code == held_button) {
                finish_drag(false);
                return ZMK_INPUT_PROC_STOP;
            }
        }
    } else if (evt->dev == RIGHT_PAD && middle_pending && evt->type == INPUT_EV_REL &&
               (evt->code == INPUT_REL_X || evt->code == INPUT_REL_Y)) {
        // Ignore small landing movements before the second finger makes contact.
        if (!modifier) {
            if (evt->code == INPUT_REL_X) {
                initial_dx += evt->value;
            } else {
                initial_dy += evt->value;
            }
            if (initial_dx > -6 && initial_dx < 6 && initial_dy > -6 && initial_dy < 6) {
                return ZMK_INPUT_PROC_STOP;
            }
        } else if (!evt->value) {
            return ZMK_INPUT_PROC_STOP;
        }
        press_middle();
    } else if (evt->dev == RIGHT_PAD && evt->type == INPUT_EV_MSC &&
               evt->code == TPS43_DRAG_COUNT) {
        // Latch the highest count until drop, even during staggered lifts/repositioning.
        if (held_button && evt->value == 3) {
            set_modifier(MOD_LCTL);
        } else if (held_button && evt->value == 2 && !modifier) {
            set_modifier(MOD_LSFT);
        }
        return ZMK_INPUT_PROC_STOP;
    }
    return ZMK_INPUT_PROC_CONTINUE;
}

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE)
// Serialize disconnect cleanup with button events, outside the Bluetooth callback.
static void reset_drag(struct k_work *work) {
    input_report(LEFT_PAD, INPUT_EV_MSC, TPS43_DRAG_CANCEL, 0, false, K_FOREVER);
}
static K_WORK_DEFINE(reset_work, reset_drag);

static void disconnected(struct bt_conn *conn, uint8_t reason) {
    struct bt_conn_info info;
    if (!bt_conn_get_info(conn, &info) && info.role == BT_CONN_ROLE_CENTRAL) {
        k_work_submit(&reset_work);
    }
}
BT_CONN_CB_DEFINE(drag_connection) = {.disconnected = disconnected};
#endif

static const struct zmk_input_processor_driver_api api = {.handle_event = process_drag};
DEVICE_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY, &api);
