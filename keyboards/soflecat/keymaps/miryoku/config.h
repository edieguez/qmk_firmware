// Copyright 2019 Manna Harbour, 2026 edieguez
// https://github.com/manna-harbour/miryoku
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Miryoku's config.h, unmodified apart from IGNORE_MOD_TAP_INTERRUPT: QMK
// made it the default behaviour of mod-taps and now rejects the define.
// The board settings (split, OLEDs, RGB) come from ../../config.h.
#pragma once

// default but used in macros
#undef TAPPING_TERM
#define TAPPING_TERM 200

// Enable rapid switch from tap to hold, disables double tap hold auto-repeat.
#define QUICK_TAP_TERM 0

// Auto Shift
#define NO_AUTO_SHIFT_ALPHA
#define AUTO_SHIFT_TIMEOUT TAPPING_TERM
#define AUTO_SHIFT_NO_SETUP

// Mouse key speed and acceleration.
#undef MOUSEKEY_DELAY
#define MOUSEKEY_DELAY          0
#undef MOUSEKEY_INTERVAL
#define MOUSEKEY_INTERVAL       16
#undef MOUSEKEY_WHEEL_DELAY
#define MOUSEKEY_WHEEL_DELAY    0
#undef MOUSEKEY_MAX_SPEED
#define MOUSEKEY_MAX_SPEED      6
#undef MOUSEKEY_TIME_TO_MAX
#define MOUSEKEY_TIME_TO_MAX    64
