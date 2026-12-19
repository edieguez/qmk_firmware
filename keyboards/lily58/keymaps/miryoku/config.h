// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Underglow, which the stock rev1 has wired but off: a strip of 6 LEDs per
// half, each on its own half (keyboard.json has the 12 and the pin).
#define RGBLED_SPLIT {6, 6}
#define RGBLIGHT_LIMIT_VAL 120
#define RGBLIGHT_SLEEP
#define RGBLIGHT_EFFECT_RAINBOW_MOOD

// Home row mods. See keymap.c for the per-key exceptions.
#define TAPPING_TERM 200
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD
#define PERMISSIVE_HOLD_PER_KEY
#define CHORDAL_HOLD
// Option/Ctrl pressed within this of the previous letter are always taps.
// 150 ms made Option/Ctrl shortcuts right after typing fail.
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

// Flash savers with no behaviour change: 7 layers fit an 8-bit layer state
// (QMK's default is 32-bit arithmetic), and no key is a one-shot.
#define LAYER_STATE_8BIT
#define NO_ACTION_ONESHOT

// Miryoku's mouse key speed and acceleration (the Sofle's Inertia mode
// doesn't fit the flash).
#define MOUSEKEY_DELAY 0
#define MOUSEKEY_INTERVAL 16
#define MOUSEKEY_WHEEL_DELAY 0
#define MOUSEKEY_MAX_SPEED 6
#define MOUSEKEY_TIME_TO_MAX 64

// This keymap's font instead of the stock Lily one: the stock font plus the
// layer and modifier icons at 0x80+, trimmed to 0x20-0xd0 (lib/glcdfont.c).
#undef OLED_FONT_H
#define OLED_FONT_H "keyboards/lily58/keymaps/miryoku/lib/glcdfont.c"
#define OLED_FONT_START 0x20
#define OLED_FONT_END 0xd0
#define SPLIT_ACTIVITY_ENABLE // keeps the slave OLED awake while typing on the master
#define SPLIT_OLED_ENABLE     // both OLEDs sleep and wake together
#define OLED_FADE_OUT
#define OLED_FADE_OUT_INTERVAL 5
