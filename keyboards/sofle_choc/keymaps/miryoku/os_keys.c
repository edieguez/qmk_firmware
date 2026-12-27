// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// One firmware for the Mac and the Linux PC: detects the computer (or is told
// with OS_MODE on Media) and translates the Mac keys of keymap.c for the PC:
// the home row mods, the shortcuts and the knobs. Keys the keymap sends from
// code (Globe, macros) are still the Mac's, see
// os-detection-plan.md. The keymap lookup overrides can't live in keymap.c,
// which QMK compiles in the same file as the weak versions.
#include "os_keys.h"
#include "keymap_introspection.h"
#include "miryoku_kb.h"
#include "os_detection.h"
#include "usb_main.h"

// Kept in QMK's 32-bit keyboard EEPROM slot, which nothing else uses here (the
// user block holds the macros and must keep its version): the mode in bits
// 0-1 and the last system detected in bit 2.
enum { OS_MODE_AUTO, OS_MODE_MAC, OS_MODE_PC, OS_MODE_COUNT };
#define OS_SAVED_MODE 3UL
#define OS_SAVED_PC (1UL << 2)

static uint8_t mode           = OS_MODE_AUTO;
static bool    pc             = false; // what the lookups use
static bool    pc_detected    = false;
static bool    change_pending = false; // apply and save once no key is down
static bool    show_pending   = false;
static bool    unsure         = false;

bool os_is_pc(void) {
    return pc;
}

static bool pc_wanted(void) {
    return mode == OS_MODE_AUTO ? pc_detected : mode == OS_MODE_PC;
}

void os_init(void) {
    uint32_t saved = eeconfig_read_kb();
    mode           = saved & OS_SAVED_MODE;
    if (mode >= OS_MODE_COUNT) {
        mode = OS_MODE_AUTO;
    }
    pc_detected = saved & OS_SAVED_PC;
    pc          = pc_wanted();
}

void os_next_mode(void) {
    mode           = (mode + 1) % OS_MODE_COUNT;
    change_pending = true;
    oled_show_os(pc_wanted(), mode == OS_MODE_AUTO ? "AUTO" : "FORCE");
}

// QMK calls this once its guess has been stable for a moment. When it can't
// tell, the board stays on the system it was using.
bool process_detected_host_os_user(os_variant_t os) {
    switch (os) {
        case OS_MACOS:
        case OS_IOS:
            pc_detected = false;
            break;
        case OS_LINUX:
        case OS_WINDOWS:
            pc_detected = true;
            break;
        default:
            break;
    }
    unsure         = os == OS_UNSURE;
    change_pending = true;
    show_pending   = true;
    return true;
}

// QMK guesses from the string descriptor requests it has counted and never
// clears the count, so a PC's BIOS and then Linux would be added together.
// Start over on a bus reset, but only while the computer hasn't given the
// board an address yet: it asks for the strings after that. A reset handled
// later than that (at power-on the main loop waits for USB, SPLIT_USB_DETECT)
// must not throw away requests that were already counted.
void notify_usb_device_state_change_user(struct usb_device_state state) {
    if (state.configure_state == USB_DEVICE_STATE_INIT && USB_DRIVER.state == USB_READY) {
        erase_wlength_data();
    }
}

// QMK looks a key up again on release, so changing system with a key down
// could leave its modifier stuck.
void os_task(bool busy) {
    if (!change_pending || busy) {
        return;
    }
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        if (matrix_get_row(row)) {
            return;
        }
    }
    change_pending = false;
    pc             = pc_wanted();

    uint32_t saved = eeconfig_read_kb();
    uint32_t now   = (saved & ~(OS_SAVED_MODE | OS_SAVED_PC)) | mode | (pc_detected ? OS_SAVED_PC : 0);
    if (now != saved) {
        eeconfig_update_kb(now);
    }
    if (show_pending) {
        show_pending = false;
        oled_show_os(pc, mode != OS_MODE_AUTO ? "FORCE" : unsure ? "OS ?" : "");
    }
}

// Mac Option, Ctrl, Cmd, Shift -> PC Super, Alt, Ctrl, Shift (Miryoku's own
// order), finger by finger. The ring finger is Left Alt on the right hand
// too, since Right Alt is AltGr. AltGr itself (X, . and KC_ALGR on the
// layers) stays.
static uint16_t home_row_mod_to_pc(uint16_t keycode) {
    switch (keycode) {
        case KC_LALT:
            return KC_LGUI;
        case KC_LCTL:
            return KC_LALT;
        case KC_LGUI:
            return KC_LCTL;
        case QK_MOD_TAP ... QK_MOD_TAP_MAX: {
            uint8_t tap = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
            switch (QK_MOD_TAP_GET_MODS(keycode)) {
                case MOD_LALT:
                    return LGUI_T(tap);
                case MOD_LCTL:
                case MOD_RCTL:
                    return LALT_T(tap);
                case MOD_LGUI:
                    return LCTL_T(tap);
                case MOD_RGUI:
                    return RCTL_T(tap);
            }
            return keycode;
        }
        default:
            return keycode;
    }
}

static uint16_t key_to_pc(uint16_t keycode) {
    switch (keycode) {
        case G(KC_LEFT): // line start and end
            return KC_HOME;
        case G(KC_RGHT):
            return KC_END;
        case A(KC_LEFT): // word jumps and word delete
            return C(KC_LEFT);
        case A(KC_RGHT):
            return C(KC_RGHT);
        case A(KC_BSPC):
            return C(KC_BSPC);
        case A(KC_DEL):
            return C(KC_DEL);
        case LALT_T(KC_Z): // Option on Z and / is for the Mac only
            return KC_Z;
        case LALT_T(KC_SLSH):
            return KC_SLSH;
        case KC_F14: // screen brightness
            return KC_BRID;
        case KC_F15:
            return KC_BRIU;
        case LCG(KC_SPC): // emoji picker (KDE)
            return G(KC_DOT);
        // The Mac's natural scrolling flips the wheel, so keymap.c swaps it.
        case MS_WHLU:
            return MS_WHLD;
        case MS_WHLD:
            return MS_WHLU;
        case MS_WHLL:
            return MS_WHLR;
        case MS_WHLR:
            return MS_WHLL;
    }
    // The other Cmd shortcuts are the same with Ctrl: clipboard, undo, zoom.
    // Copy and Paste aren't settled: Ctrl+C stops a program in a terminal, and
    // Ctrl+Insert and Shift+Insert are the alternative. Add their cases above.
    if (IS_QK_MODS(keycode) && (QK_MODS_GET_MODS(keycode) & ~MOD_LSFT) == MOD_LGUI) {
        return (keycode & ~QK_LGUI) | QK_LCTL;
    }
    return home_row_mod_to_pc(keycode);
}

uint16_t keycode_at_keymap_location(uint8_t layer_num, uint8_t row, uint8_t column) {
    uint16_t keycode = keycode_at_keymap_location_raw(layer_num, row, column);
    return pc ? key_to_pc(keycode) : keycode;
}

uint16_t keycode_at_encodermap_location(uint8_t layer_num, uint8_t encoder_idx, bool clockwise) {
    uint16_t keycode = keycode_at_encodermap_location_raw(layer_num, encoder_idx, clockwise);
    return pc ? key_to_pc(keycode) : keycode;
}
