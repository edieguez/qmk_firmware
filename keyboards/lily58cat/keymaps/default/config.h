// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// get_quick_tap_term() in keymap.c: Miryoku's QUICK_TAP_TERM 0, layer thumbs only
#define QUICK_TAP_TERM_PER_KEY

// Permissive Hold on the Shift/Cmd home row mods only counts once the key
// has been held this long when the other key is released. A fast roll such
// as "fi" (F down, I down and up, F up) lifts I sooner and stays "fi"; a
// deliberate Shift+I takes longer. Below it, the full tapping term applies.
#define PERMISSIVE_HOLD_MIN_MS 120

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
