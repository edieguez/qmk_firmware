// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Sofle's Miryoku layout (keyboards/soflecat/keymaps/miryoku, the source
// of truth) on a Lily58, for Linux (this keymap) and macOS (keymaps/macos,
// which defines LILY58CAT_MACOS and includes this file). Traditional QWERTY,
// Miryoku's vi layers, home row mods Option/Alt, Ctrl, Cmd/Super, Shift from
// the pinky. Left out from the Sofle: the macro slots, the Adjust layer and
// the knob actions (no knobs). The Mouse layer is in, paid for by dropping
// the breathing and swirl underglow effects.
// The Lily58 has four thumbs a side: the Sofle's outer thumbs become the
// Screenshot key on 4,1 and Globe (Super on Linux) on 9,1.
#include QMK_KEYBOARD_H

// The order must match the layer icons in lily58cat.c.
enum layers {
    _BASE,
    _NAV,
    _NUM,
    _MEDIA,
    _SYM,
    _FUN,
    _MOUSE,
};
_Static_assert(_NAV == 1 && _NUM == 2 && _MEDIA == 3 && _SYM == 4 && _FUN == 5 && _MOUSE == 6, "update layer_icons in lily58cat.c");

enum {
    TD_CAPS = 0, // Caps Word on tap, Caps Lock on double tap
#ifdef LILY58CAT_MACOS
    TD_SHOT, // screenshots, see shot_dance_finished()
#endif
};

enum custom_keycodes {
    // Outer key 0,0: ` and, with Shift, ~, each followed by a Space (both are
    // dead keys on US International), so the symbol types at once.
    GRV_TILD = SAFE_RANGE,
#ifdef LILY58CAT_MACOS
    MAC_GLOBE, // consumer usage 0x29D, which QMK has no keycode for
#endif
};

// Everything that differs between the Linux keymap (default) and the macOS
// one. Both hosts use US International, so the dead-key handling is shared.
// The layer diagrams below show the macOS keys.
#ifdef LILY58CAT_MACOS
#    define U_UNDO G(KC_Z) // Miryoku's MAC clipboard option
#    define U_REDO SGUI(KC_Z)
#    define U_CUT G(KC_X)
#    define U_COPY G(KC_C)
#    define U_PSTE G(KC_V)
#    define OS_HOME G(KC_LEFT) // Home/End scroll the document on macOS
#    define OS_END G(KC_RGHT)
#    define OS_BRIU KC_F15 // what macOS treats as brightness keys
#    define OS_BRID KC_F14
#    define OS_SHOT SGUI(KC_4) // area screenshot
#    define OS_SHOT_KEY TD(TD_SHOT)
#    define OS_GLOBE MAC_GLOBE
#    define OS_WBSPC A(KC_BSPC) // delete a word
#    define OS_WDEL A(KC_DEL)
#    define OS_ZOOM0 G(KC_0)
#    define OS_INS LCG(KC_SPC) // emoji picker
#    define OS_FUN1 KC_MCTL    // Mission Control
#    define OS_FUN2 KC_LPAD    // Launchpad
#    define OS_FUN3 LCG(KC_Q)  // lock screen
#else
#    define U_UNDO C(KC_Z) // Miryoku's WIN clipboard option
#    define U_REDO C(KC_Y)
#    define U_CUT C(KC_X)
#    define U_COPY C(KC_C)
#    define U_PSTE C(KC_V)
#    define OS_HOME KC_HOME
#    define OS_END KC_END
#    define OS_BRIU KC_BRIU
#    define OS_BRID KC_BRID
#    define OS_SHOT KC_PSCR
#    define OS_SHOT_KEY KC_PSCR
#    define OS_GLOBE KC_LGUI
#    define OS_WBSPC C(KC_BSPC)
#    define OS_WDEL C(KC_DEL)
#    define OS_ZOOM0 C(KC_0)
#    define OS_INS KC_INS
#    define OS_FUN1 KC_SCRL
#    define OS_FUN2 KC_PAUS
#    define OS_FUN3 KC_APP
#endif

// Home row mods Option/Alt, Ctrl, Cmd/Super, Shift from the pinky in, the
// Sofle's order. Left Alt on ; too: Right Alt is AltGr on Linux and the
// Spanish key on macOS (X and .).
#define HM_A LALT_T(KC_A)
#define HM_S LCTL_T(KC_S)
#define HM_D LGUI_T(KC_D)
#define HM_F LSFT_T(KC_F)
#define HM_J RSFT_T(KC_J)
#define HM_K RGUI_T(KC_K)
#define HM_L RCTL_T(KC_L)
#define HM_SCLN LALT_T(KC_SCLN)
#define PNK_MOD KC_LALT // plain mods on the layers, pinky to middle finger
#define RNG_MOD KC_LCTL
#define MID_MOD KC_LGUI

// Right Alt on X and . held, as in Miryoku: AltGr on Linux, the Spanish key
// on macOS.
#define AG_X RALT_T(KC_X)
#define AG_DOT RALT_T(KC_DOT)

// Thumbs
#define MED_ESC LT(_MEDIA, KC_ESC)
#define NAV_SPC LT(_NAV, KC_SPC)
#define SYM_ENT LT(_SYM, KC_ENT)
#define NUM_BSPC LT(_NUM, KC_BSPC)
#define FUN_DEL LT(_FUN, KC_DEL)
#define MOU_TAB LT(_MOUSE, KC_TAB)

// ACTION_TAP_DANCE_DOUBLE sends the second tap with register_code16(), which
// bypasses process_record, so CW_TOGG can't be used there. Toggle Caps Word
// directly instead. One tap: Caps Word, or Caps Lock off if it was on. Two
// taps: Caps Lock.
static bool caps_dance_sent_capslock = false; // so the release matches the press

static void caps_dance_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1 && !host_keyboard_led_state().caps_lock) {
        caps_word_toggle();
        caps_dance_sent_capslock = false;
    } else {
        caps_word_off(); // its Shift would turn Caps Lock letters lowercase on Linux
        register_code(KC_CAPS);
        caps_dance_sent_capslock = true;
    }
}

static void caps_dance_reset(tap_dance_state_t *state, void *user_data) {
    if (caps_dance_sent_capslock) {
#ifdef LILY58CAT_MACOS
        wait_ms(100); // macOS drops a Caps Lock press that releases too fast
#endif
        unregister_code(KC_CAPS);
    }
}

#ifdef LILY58CAT_MACOS
// macOS screenshots: tap Cmd+Shift+4 (area), double tap Cmd+Shift+3 (whole
// screen), hold Cmd+Shift+5 (capture panel).
static void shot_dance_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count >= 2) {
        tap_code16(G(S(KC_3)));
    } else if (state->pressed && !state->interrupted) {
        tap_code16(G(S(KC_5))); // still held when the dance settled
    } else {
        tap_code16(G(S(KC_4)));
    }
}
#endif

tap_dance_action_t tap_dance_actions[] = {
    [TD_CAPS] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, caps_dance_finished, caps_dance_reset),
#ifdef LILY58CAT_MACOS
    [TD_SHOT] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, shot_dance_finished, NULL),
#endif
};

// The dance settles about TAPPING_TERM after keydown. If TD(TD_CAPS) counted
// as a word break, tapping it to turn Caps Word off would cancel it at once
// and the dance would then turn it back on.
bool caps_word_press_user(uint16_t keycode) {
    switch (keycode) {
        case TD(TD_CAPS):
            return true;
        case KC_A ... KC_Z:
        case KC_MINS:
            add_weak_mods(MOD_BIT(KC_LSFT));
            return true;
        case KC_1 ... KC_0:
        case KC_BSPC:
        case KC_DEL:
        case KC_UNDS:
            return true;
        default:
            return false;
    }
}

// GRV_TILD -> ` or ~    Alt+' -> `
// On US International ` and ~ are dead keys that wait for the next letter,
// so a space follows to get the symbol on its own.
static void tap_dead_key(uint16_t keycode) {
    uint8_t mods = get_mods();
    del_mods(MOD_MASK_ALT);
    tap_code16(keycode);
    tap_code(KC_SPC);
    set_mods(mods);
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // The press decides, and the release has to be swallowed with it.
    static bool quot_was_grave = false;
    uint8_t     mods           = get_mods() | get_speculative_mods();

#ifdef LILY58CAT_MACOS
    // Spanish as on Linux, where AltGr gives them: Right Option (X or . held)
    // + N, Y or / for ñ, ü, ¿ (Option+1 is ¡ on its own). U.S. International
    // - PC has Mac-style Option keys (Option+N is a dead key, Option+Y is ¥),
    // so these are the macOS sequences: the ~ or " dead key then the letter,
    // and Option+Shift+/. Option and Shift are lifted for the taps and put
    // back, since the key that gives Option is still held.
    if (record->event.pressed && (mods & MOD_BIT(KC_RALT)) && (keycode == KC_N || keycode == KC_Y || keycode == KC_SLSH)) {
        bool upper = (mods | get_weak_mods()) & MOD_MASK_SHIFT || is_caps_word_on();
        uint8_t held = get_mods();
        del_mods(MOD_MASK_ALT | MOD_MASK_SHIFT);
        del_weak_mods(MOD_MASK_SHIFT);
        if (keycode == KC_SLSH) {
            tap_code16(LALT(S(KC_SLSH)));
        } else {
            tap_code16(keycode == KC_N ? S(KC_GRV) : S(KC_QUOT));
            uint8_t letter = keycode == KC_N ? KC_N : KC_U;
            tap_code16(upper ? S(letter) : letter);
        }
        set_mods(held);
        return false;
    }
#endif

    switch (keycode) {
        case GRV_TILD:
            if (record->event.pressed) {
                tap_dead_key(mods & MOD_MASK_SHIFT ? S(KC_GRV) : KC_GRV);
            }
            return false;
        case KC_QUOT:
            if (record->event.pressed) {
                quot_was_grave = mods & MOD_MASK_ALT;
                if (quot_was_grave) {
                    tap_dead_key(KC_GRV);
                }
            }
            return !quot_was_grave;
#ifdef LILY58CAT_MACOS
        case MAC_GLOBE:
            host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
            return false;
#endif
        default:
            return true;
    }
}

// Shift and Cmd/Super on F J D K get their own tap-hold tuning below.
static bool is_tuned_hrm(uint16_t keycode) {
    return keycode == HM_F || keycode == HM_J || keycode == HM_D || keycode == HM_K;
}

// Flow Tap would settle Shift/Cmd as taps before Chordal Hold sees the next
// key, which broke fast Shift+/ and Cmd+V. The other mod-taps keep it.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    return !is_tuned_hrm(keycode) && is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) ? FLOW_TAP_TERM : 0;
}

// Shift/Cmd chords often have almost no key overlap at speed, so these four
// get extra time for the chord to register: 350 ms, the Sofle's defaults.
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode) ? TAPPING_TERM + 150 : TAPPING_TERM;
}

// As in Miryoku (QUICK_TAP_TERM 0), but for the layer thumbs only: tap then
// hold always opens the layer instead of auto-repeating Space, Enter...
// Backspace is the exception: tap, then hold again to auto-repeat it.
#ifndef QUICK_TAP_TERM_PER_KEY
#    error "QUICK_TAP_TERM_PER_KEY missing: get_quick_tap_term() would be ignored (see config.h)"
#endif
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return IS_QK_LAYER_TAP(keycode) && keycode != NUM_BSPC ? 0 : QUICK_TAP_TERM;
}

// Shift/Cmd only. With it on Alt/Ctrl, bigrams rolled across hands settled
// as held. And only once they've been held PERMISSIVE_HOLD_MIN_MS, so a fast
// "fi" stays "fi" instead of "I" (see config.h).
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode) && timer_elapsed(record->event.time) >= PERMISSIVE_HOLD_MIN_MS;
}

// Shift/Cmd only, so Shift-click and Cmd-click are instant. Ctrl stays out:
// Ctrl+click is right-click on macOS.
bool get_speculative_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode);
}

// Thumb and inner keys are exempt from the opposite-hands rule, or a home row
// mod plus a same-side thumb (Cmd+Space, Cmd+Tab) settles as a tap.
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L', '*', '*', 'R', 'R', 'R', 'R', 'R', 'R',
                   '*', '*', '*', '*', '*', '*', '*', '*'
);

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * BASE. Traditional QWERTY. Home row mods Opt Ctrl Cmd Shift from the pinky
 * in, Right Option on X and . held, Miryoku's layer-tap thumbs (Esc and Tab
 * are only there). The outer left column has ` and ~ (typed at once, not as
 * dead keys), = and +, Caps, [. Option+' is a backtick too. Spanish: hold X
 * or . and tap N for ñ, Y for ü, / for ¿, 1 for ¡. Screenshot on the outer
 * left thumb (tap area, double tap screen, hold panel; Print Screen on
 * Linux), Globe on the outer right one (Super on Linux), Mute and Play on
 * the inner keys.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * | ` ~  |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  |   -  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | = +  |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  |   \  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |CW/Cap|A/Opt |S/Ctl |D/Cmd |F/Sft |   G  |-------.    ,-------|   H  |J/Sft |K/Cmd |L/Ctl |;/Opt |   '  |
 * |------+------+------+------+------+------| Mute  |    | Play  |------+------+------+------+------+------|
 * |   [  |   Z  |X/ROpt|   C  |   V  |   B  |-------|    |-------|   N  |   M  |   ,  |./ROpt|   /  |   ]  |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   | Shot |Esc/Md|Spc/Nv| /Tab/Ms /       \Ent/Sy\  |Bs/Num|Del/Fn| Globe|
 *                   `----------------------------'         '------''--------------------'
 */
    [_BASE] = LAYOUT(
        GRV_TILD,    KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                          KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_EQL,      KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                          KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSLS,
        TD(TD_CAPS), HM_A,    HM_S,    HM_D,    HM_F,    KC_G,                          KC_H,    HM_J,    HM_K,    HM_L,    HM_SCLN, KC_QUOT,
        KC_LBRC,     KC_Z,    AG_X,    KC_C,    KC_V,    KC_B,    KC_MUTE,     KC_MPLY, KC_N,    KC_M,    KC_COMM, AG_DOT,  KC_SLSH, KC_RBRC,
                                   OS_SHOT_KEY, MED_ESC, NAV_SPC, MOU_TAB,     SYM_ENT, NUM_BSPC, FUN_DEL, OS_GLOBE
    ),

/*
 * The layers below follow Miryoku's vi version. On each one, the hand that
 * holds the thumb gets plain modifiers (Opt Ctrl Cmd Shift from the pinky
 * in) and Right Option; every other key of its 3x5 block and thumbs is off
 * (XXX). The keys outside Miryoku's 36 stay transparent.
 */

/*
 * NAV (hold Space). Clipboard on the top row, arrows on H J K L, Caps Word
 * next to them, line start/PgDn/PgUp/line end/Emoji picker below (Insert on
 * Linux). Right thumbs: Shift+Enter (new line without sending), word delete
 * back and forward.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| Left | Down |  Up  | Right|CapsWd|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------|LnStrt| PgDn | PgUp |LnEnd | Emoji|      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      | XXX  | NAV  | / XXX   /       \S+Ent \  | wBspc| wDel |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_NAV] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, CW_TOGG, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, OS_HOME, KC_PGDN, KC_PGUP, OS_END,  OS_INS,  _______,
                                   _______, XXXXXXX, XXXXXXX, XXXXXXX,     S(KC_ENT), OS_WBSPC, OS_WDEL, _______
    ),

/*
 * NUM (hold Backspace). Numpad under the left hand, . 0 - on the thumbs.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   [  |   7  |   8  |   9  |   ]  |                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   ;  |   4  |   5  |   6  |   =  |-------.    ,-------| XXX  | Shift|  Cmd | Ctrl |  Opt |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |   `  |   1  |   2  |   3  |   \  |-------|    |-------| XXX  | XXX  | XXX  | ROpt | XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |   .  |   0  | /  -    /       \ XXX  \  | NUM  | XXX  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_NUM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LBRC, KC_7,    KC_8,    KC_9,    KC_RBRC,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_SCLN, KC_4,    KC_5,    KC_6,    KC_EQL,                        XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_GRV,  KC_1,    KC_2,    KC_3,    KC_BSLS, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, KC_DOT,  KC_0,    KC_MINS,     XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),

/*
 * MEDIA (hold Esc thumb). Underglow on the top row, previous/volume/next on
 * H J K L under Nav's arrows, Stop/Play/Mute on the thumbs, screen
 * brightness on ; and /.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Mode+| Hue+ | Sat+ | LED+ |RGBTog|      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| Prev | Vol- | Vol+ | Next | Bri+ |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------| XXX  | XXX  | XXX  | XXX  | Bri- |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |MEDIA | XXX  | / XXX   /       \ Stop \  | Play | Mute |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_MEDIA] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       UG_NEXT, UG_HUEU, UG_SATU, UG_VALU, UG_TOGG, _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, OS_BRIU, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, OS_BRID, _______,
                                   _______, XXXXXXX, XXXXXXX, XXXXXXX,     KC_MSTP, KC_MPLY, KC_MUTE, _______
    ),

/*
 * SYM (hold Enter). The shifted Num layer, ( ) _ on the thumbs. ` ~ and ^
 * are dead keys on US International: press Space after them.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   {  |   &  |   *  |   (  |   }  |                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   :  |   $  |   %  |   ^  |   +  |-------.    ,-------| XXX  | Shift|  Cmd | Ctrl |  Opt |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |   ~  |   !  |   @  |   #  |   |  |-------|    |-------| XXX  | XXX  | XXX  | ROpt | XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |   (  |   )  | /  _    /       \ SYM  \  | XXX  | XXX  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_SYM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LCBR, KC_AMPR, KC_ASTR, KC_LPRN, KC_RCBR,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_COLN, KC_DLR,  KC_PERC, KC_CIRC, KC_PLUS,                       XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_TILD, KC_EXLM, KC_AT,   KC_HASH, KC_PIPE, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, KC_LPRN, KC_RPRN, KC_UNDS,     XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),

/*
 * FUN (hold Delete). F-keys in the numpad shape; area screenshot, Mission
 * Control and Launchpad beside them (Print Screen, Scroll Lock and Pause on
 * Linux); Lock screen (Menu on Linux), Space and Tab on the thumbs. The left
 * inner key resets the zoom.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F12 |  F7  |  F8  |  F9  | Shot |                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F11 |  F4  |  F5  |  F6  | MCtrl|-------.    ,-------| XXX  | Shift|  Cmd | Ctrl |  Opt |      |
 * |------+------+------+------+------+------| Zoom0 |    |       |------+------+------+------+------+------|
 * |      |  F10 |  F1  |  F2  |  F3  | LPad |-------|    |-------| XXX  | XXX  | XXX  | ROpt | XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      | Lock | Space| / Tab   /       \ XXX  \  | XXX  | FUN  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_FUN] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_F12,  KC_F7,   KC_F8,   KC_F9,   OS_SHOT,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_F11,  KC_F4,   KC_F5,   KC_F6,   OS_FUN1,                       XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_F10,  KC_F1,   KC_F2,   KC_F3,   OS_FUN2, OS_ZOOM0,    _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, OS_FUN3, KC_SPC,  KC_TAB,      XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),

/*
 * MOUSE (hold Tab). Miryoku's vi version: pointer on H J K L, wheel below
 * it, buttons on the thumbs, clipboard on the top row.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| MsLft| MsDn | MsUp | MsRgt| XXX  |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------| WhLft| WhDn | WhUp | WhRgt| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      | XXX  | XXX  | /MOUSE  /       \ Btn2 \  | Btn1 | Btn3 |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_MOUSE] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       MS_LEFT, MS_DOWN, MS_UP,   MS_RGHT, XXXXXXX, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, MS_WHLL, MS_WHLD, MS_WHLU, MS_WHLR, XXXXXXX, _______,
                                   _______, XXXXXXX, XXXXXXX, XXXXXXX,     MS_BTN2, MS_BTN1, MS_BTN3, _______
    ),
};
// clang-format on
