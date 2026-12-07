// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The board settings (split, OLEDs, RGB) come from ../../config.h.
#pragma once

// Miryoku's status screen on the master OLED (soflecat.c).
#define SOFLECAT_OLED_MIRYOKU

// Home row mods, as in the default keymap and the Lily58. See keymap.c for
// the per-key exceptions; each modifier's term is adjustable at runtime and
// stored in the user EEPROM block below.
#define TAPPING_TERM 200
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD
#define PERMISSIVE_HOLD_PER_KEY
#define CHORDAL_HOLD
#define FLOW_TAP_TERM 150
// Send the modifier on keydown and take it back if the key turns out to be
// a tap. Makes Shift/Cmd+click instant. Off within 150 ms of the previous
// key so fast typing doesn't flash lone modifiers.
#define SPECULATIVE_HOLD
#define SPECULATIVE_HOLD_FLOW_TERM 150
// get_quick_tap_term() in keymap.c: Miryoku's QUICK_TAP_TERM 0, layer thumbs only
#define QUICK_TAP_TERM_PER_KEY

// Runtime settings kept across reboots (user_config in keymap.c: tapping
// terms and the two macro slots). Same size and version as the default
// keymap: both read the same block. Bump the version to throw them away.
#define EECONFIG_USER_DATA_SIZE 204
#define EECONFIG_USER_DATA_VERSION 3

// Miryoku's mouse key speed and acceleration.
#define MOUSEKEY_DELAY 0
#define MOUSEKEY_INTERVAL 16
#define MOUSEKEY_WHEEL_DELAY 0
#define MOUSEKEY_MAX_SPEED 6
#define MOUSEKEY_TIME_TO_MAX 64
