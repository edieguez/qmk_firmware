// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Miryoku layout (the same as keyboards/lily58/keymaps/miryoku, plus the
// Sofle's knobs, fifth thumbs, macros and per-key lights) on
// the stock Sofle Choc with an RP2040 Pro Micro clone.
#pragma once

// Miryoku's status screen on the master OLED (miryoku_kb.c): the stock Lily
// font plus the layer and modifier icons at 0x80+, trimmed to 0x20-0xd0.
#ifdef OLED_ENABLE
#    define OLED_FONT_H "keyboards/sofle_choc/keymaps/miryoku/lib/glcdfont.c"
#    define OLED_FONT_START 0x20
#    define OLED_FONT_END 0xd0
#endif

// The half with USB traffic is the master. Helps ProMicros where the slave
// doesn't boot.
#define SPLIT_USB_DETECT
// With a power-only cable both halves decide they're the slave and stay
// that way. This reboots a slave that never hears from a master.
#define SPLIT_WATCHDOG_ENABLE
// Link between the halves at 460,800 baud instead of QMK's 230,400: the
// right half's keys and the lights/screen syncs take half the time. If keys
// on one half drop or the halves lose each other, a worn TRRS cable can't
// keep up: remove this line.
#define SERIAL_USART_SPEED 460800

#define SPLIT_WPM_ENABLE         // bongocat speed on the slave
#define SPLIT_ACTIVITY_ENABLE    // keeps the slave OLED awake while typing on the master
#define SPLIT_OLED_ENABLE        // both OLEDs sleep and wake together
#define SPLIT_LAYER_STATE_ENABLE // the slave lights its own LEDs for the layer overlay
#define RGB_MATRIX_KEYPRESSES    // reactive effects
#define RGB_MATRIX_FRAMEBUFFER_EFFECTS // typing heatmap
#define SPLIT_TRANSPORT_MIRROR   // so the slave sees the master's presses for the reactive effects
#define RGB_MATRIX_SOLID_REACTIVE_GRADIENT_MODE // reactive flash hue drifts over time
#define RGB_MATRIX_MODE_NAME_ENABLE // mode name on the OLED
#define RGB_MATRIX_SLEEP
// Same idle time as the screens. Both halves read the master's activity time
// (SPLIT_ACTIVITY_ENABLE), so the lights go off together.
#define RGB_MATRIX_TIMEOUT 300000 // 5 minutes
// The master alone decides when the screens sleep (miryoku_kb.c) and the slave
// follows, so both go off together. The driver's own per-half timeout is off.
#define OLED_TIMEOUT 0
#define OLED_IDLE_TIMEOUT_MS 300000 // 5 minutes
#define OLED_FADE_OUT
#define OLED_FADE_OUT_INTERVAL 5
#define RGB_MATRIX_MAXIMUM_BRIGHTNESS 100 // higher can brown out the controller

// RGB Matrix effects: one per look (22, plus plain colour), instead of the
// stock sofle_choc list. Read after the board's keyboard.json settings, so
// the stock extras can be switched off here.
#undef ENABLE_RGB_MATRIX_BAND_PINWHEEL_SAT
#undef ENABLE_RGB_MATRIX_BAND_PINWHEEL_VAL
#undef ENABLE_RGB_MATRIX_BAND_SAT
#undef ENABLE_RGB_MATRIX_BAND_SPIRAL_SAT
#undef ENABLE_RGB_MATRIX_BAND_VAL
#undef ENABLE_RGB_MATRIX_CYCLE_OUT_IN
#undef ENABLE_RGB_MATRIX_CYCLE_PINWHEEL
#undef ENABLE_RGB_MATRIX_CYCLE_UP_DOWN
#undef ENABLE_RGB_MATRIX_DUAL_BEACON
#undef ENABLE_RGB_MATRIX_GRADIENT_UP_DOWN
#undef ENABLE_RGB_MATRIX_HUE_BREATHING
#undef ENABLE_RGB_MATRIX_HUE_PENDULUM
#undef ENABLE_RGB_MATRIX_JELLYBEAN_RAINDROPS
#undef ENABLE_RGB_MATRIX_PIXEL_FLOW
#undef ENABLE_RGB_MATRIX_RAINBOW_BEACON
#undef ENABLE_RGB_MATRIX_RAINBOW_MOVING_CHEVRON
#undef ENABLE_RGB_MATRIX_RAINBOW_PINWHEELS
#define ENABLE_RGB_MATRIX_DIGITAL_RAIN
#define ENABLE_RGB_MATRIX_FLOWER_BLOOMING
#define ENABLE_RGB_MATRIX_MULTISPLASH
#define ENABLE_RGB_MATRIX_RIVERFLOW
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTICROSS
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTINEXUS
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_MULTIWIDE
#define ENABLE_RGB_MATRIX_SOLID_REACTIVE_SIMPLE
#define ENABLE_RGB_MATRIX_STARLIGHT_SMOOTH
#define ENABLE_RGB_MATRIX_TYPING_HEATMAP

// Home row mods, as on the Lily58. See keymap.c for the per-key exceptions;
// each modifier's term is tuned at runtime on Media.
#define TAPPING_TERM 200
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD
#define PERMISSIVE_HOLD_PER_KEY
#define CHORDAL_HOLD
// Option/Ctrl pressed within this of the previous letter are always taps.
// 150 ms made Option/Ctrl shortcuts right after typing fail; lowered
// 2026-12-09.
#define FLOW_TAP_TERM 100
// Send the modifier on keydown and take it back if the key turns out to be
// a tap. Makes Shift/Cmd+click instant. Off within 150 ms of the previous
// key so fast typing doesn't flash lone modifiers.
#define SPECULATIVE_HOLD
#define SPECULATIVE_HOLD_FLOW_TERM 150
// get_quick_tap_term() in keymap.c: Miryoku's QUICK_TAP_TERM 0, layer thumbs only
#define QUICK_TAP_TERM_PER_KEY

// get_hold_on_other_key_press() in keymap.c: Shift/Cmd + punctuation on the
// other hand settle as held at once.
#define HOLD_ON_OTHER_KEY_PRESS_PER_KEY

// 8 layers fit an 8-bit layer state (QMK's default is 32-bit).
#define LAYER_STATE_8BIT

// Runtime settings kept across reboots (user_config in keymap.c): the home
// row mod tapping terms tuned on Media, and the two macro slots. Bump the
// version to throw them away (5: the terms came back, 50-350 ms).
#define EECONFIG_USER_DATA_SIZE 204
#define EECONFIG_USER_DATA_VERSION 5

// Mouse keys in Inertia mode: the pointer speeds up along a curve while a
// key is held and glides to a stop after, for precise pointing on the
// MacBook screen (Miryoku's settings jump between a few fixed speeds).
// Starting points from QMK's docs, for a 60 fps rate; tune to taste:
// MAX_SPEED about screen width / 60 (1512 px on a 14" MacBook), TIME_TO_MAX
// about half a second of frames, lower FRICTION glides longer.
#define MOUSEKEY_INERTIA
#define MOUSEKEY_DELAY 150
#define MOUSEKEY_INTERVAL 16
#define MOUSEKEY_MAX_SPEED 24
#define MOUSEKEY_TIME_TO_MAX 32
#define MOUSEKEY_FRICTION 24
#define MOUSEKEY_MOVE_DELTA 1
// The wheel doesn't use inertia; no delay before it scrolls, as in Miryoku.
#define MOUSEKEY_WHEEL_DELAY 0

// Releases are debounced for 3 ms instead of QMK's 5 (presses already count
// at once, asym_eager_defer_pk in rules.mk), so tap-or-hold decisions see
// them 2 ms sooner. If a key ever types twice, go back to 5.
#define DEBOUNCE 3
