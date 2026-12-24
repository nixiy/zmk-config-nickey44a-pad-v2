# TPS43

Source: [geeksville/zmk_driver_azoteq at 66d5102](https://github.com/geeksville/zmk_driver_azoteq/tree/66d510249d139569a4060c35bd78c6a2159f83ed)
under the [MIT license](LICENSE). This directory replaces the upstream west
dependency. The root Zephyr module registers its input driver and DTS bindings.

The driver reads NUM_FINGERS alongside gesture flags and relative motion.
`contacts.h` tracks contact sequences. The driver schedules stationary holds,
filters overlapping chip gestures and releases buttons on cancellation.
Both features are opt-in via the TPS43 binding. The left code mapper translates
BTN_3 to a right press so that the chip's BTN_1 tap can still map to middle.

Run the state tests from the repository root with a host C compiler
(`cc scripts/test_contacts.c -o test_contacts`, then run the executable).
