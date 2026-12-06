// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Miryoku layout, QWERTY, Linux with US International. The 3x5 block and
// the inner three thumbs follow Miryoku; the number row, the outer columns
// and the spare thumbs keep the keys of the earlier layout (removed, see git
// history). The base stays
// traditional QWERTY (; on the home row, not Miryoku's '). Miryoku's Mouse
// and Button layers are left out (MOUSEKEY doesn't fit the flash), so 4,4 is a
// plain Tab. Space/Nav is on 4,3.
#include QMK_KEYBOARD_H

// The order must match the layer names in render_layer_name() in lily58cat.c.
enum layers {
    _BASE,
    _NAV,
    _NUM,
    _MEDIA,
    _SYM,
    _FUN,
};
_Static_assert(_NAV == 1 && _NUM == 2 && _MEDIA == 3 && _SYM == 4 && _FUN == 5, "update render_layer_name() in lily58cat.c");

enum {
    TD_CAPS = 0, // Caps Word on tap, Caps Lock on double tap
};

#ifdef LILY58CAT_MACOS
enum custom_keycodes {
    MAC_GLOBE = SAFE_RANGE, // consumer usage 0x29D, which QMK has no keycode for
};
#endif

// Everything that differs between the Linux keymap (default) and the macOS
// one (keymaps/macos, which defines LILY58CAT_MACOS and includes this file).
// Both hosts use US International, so the dead-key handling is shared. The
// layer diagrams below show the Linux keys.
#ifdef LILY58CAT_MACOS
// Cmd sits where Ctrl is on Linux, so Cmd+C/V/Z use the same fingers.
#    define HM_A LCTL_T(KC_A)
#    define HM_D LGUI_T(KC_D)
#    define HM_K RGUI_T(KC_K)
#    define HM_SCLN RCTL_T(KC_SCLN)
#    define PNK_MOD KC_LCTL // plain mods on the layers, pinky and middle finger
#    define MID_MOD KC_LGUI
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
#    define OS_SUPER MAC_GLOBE
#else
// Miryoku's order, Super Alt Ctrl Shift from the pinky in.
#    define HM_A LGUI_T(KC_A)
#    define HM_D LCTL_T(KC_D)
#    define HM_K RCTL_T(KC_K)
#    define HM_SCLN RGUI_T(KC_SCLN)
#    define PNK_MOD KC_LGUI
#    define MID_MOD KC_LCTL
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
#    define OS_SUPER KC_LGUI
#endif
// Left Alt on the right hand too, as Miryoku does: Right Alt is AltGr on
// US International.
#define HM_S LALT_T(KC_S)
#define HM_F LSFT_T(KC_F)
#define HM_J RSFT_T(KC_J)
#define HM_L LALT_T(KC_L)

// AltGr on X and . held, as in Miryoku. On US International that gives
// ñ (AltGr+N), ¿ (AltGr+/), ¡ (AltGr+1) and the rest directly.
#define AG_X RALT_T(KC_X)
#define AG_DOT RALT_T(KC_DOT)

// Thumbs
#define MED_ESC LT(_MEDIA, KC_ESC)
#define NAV_SPC LT(_NAV, KC_SPC)
#define SYM_ENT LT(_SYM, KC_ENT)
#define NUM_BSPC LT(_NUM, KC_BSPC)
#define FUN_DEL LT(_FUN, KC_DEL)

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

tap_dance_action_t tap_dance_actions[] = {
    [TD_CAPS] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, caps_dance_finished, caps_dance_reset),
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

// Shift+Esc -> ~    Alt+' -> `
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
    static bool esc_was_tilde  = false;
    static bool quot_was_grave = false;
    uint8_t     mods           = get_mods() | get_speculative_mods();

    switch (keycode) {
        case KC_ESC: // Shift+Esc -> ~ (the outer Esc, not the Media thumb)
            if (record->event.pressed) {
                esc_was_tilde = mods & MOD_MASK_SHIFT;
                if (esc_was_tilde) {
                    tap_dead_key(S(KC_GRV));
                }
            }
            return !esc_was_tilde;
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

// Shift and Ctrl on F J D K get their own tap-hold tuning below.
static bool is_tuned_hrm(uint16_t keycode) {
    return keycode == HM_F || keycode == HM_J || keycode == HM_D || keycode == HM_K;
}

// Flow Tap would settle Shift/Ctrl as taps before Chordal Hold sees the next
// key, which broke fast Shift+/ and Ctrl+V. The other mod-taps keep it.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    return !is_tuned_hrm(keycode) && is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) ? FLOW_TAP_TERM : 0;
}

// Shift/Ctrl chords often have almost no key overlap at speed, so these four
// get extra time for the chord to register.
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode) ? TAPPING_TERM + 150 : TAPPING_TERM;
}

// As in Miryoku (QUICK_TAP_TERM 0), but for the layer thumbs only: tap then
// hold always opens the layer instead of auto-repeating Space, Backspace...
#ifndef QUICK_TAP_TERM_PER_KEY
#    error "QUICK_TAP_TERM_PER_KEY missing: get_quick_tap_term() would be ignored (see config.h)"
#endif
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return IS_QK_LAYER_TAP(keycode) ? 0 : QUICK_TAP_TERM;
}

// Shift/Ctrl only. With it on Alt/Super, bigrams rolled across hands settled
// as held.
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode);
}

// Shift/Ctrl, so mouse chords (Shift-click, Ctrl-click) are instant.
bool get_speculative_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode);
}

// Thumb and inner keys are exempt from the opposite-hands rule, or a home row
// mod plus a same-side thumb (Ctrl+Space, Ctrl+Tab) settles as a tap.
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',           'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L', '*', '*', 'R', 'R', 'R', 'R', 'R', 'R',
                   '*', '*', '*', '*', '*', '*', '*', '*'
);

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * BASE. Traditional QWERTY. Home row mods on A S D F and J K L ;, AltGr
 * on X and . held, Miryoku's layer-tap thumbs. Backtick is Alt+', tilde is
 * Shift+Esc. The number row, the outer columns, the inner keys and the
 * outer thumbs keep the earlier layout's keys, except = on the left inner
 * key, where Delete was (Delete is on its thumb).
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * | Esc  |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  |   -  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | Tab  |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  |   \  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |CW/Cap|A/LSup|S/LAlt|D/LCtl|F/LSft|   G  |-------.    ,-------|   H  |J/RSft|K/RCtl|L/LAlt|;/RSup|   '  |
 * |------+------+------+------+------+------|   =   |    | Play  |------+------+------+------+------+------|
 * |   [  |   Z  |X/AGr |   C  |   V  |   B  |-------|    |-------|   N  |   M  |   ,  |./AGr |   /  |   ]  |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   | PrtSc|Esc/Md|Spc/Nv| /Tab    /       \Ent/Sy\  |Bs/Num|Del/Fn| Super|
 *                   `----------------------------'         '------''--------------------'
 */
    [_BASE] = LAYOUT(
        KC_ESC,      KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                          KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_TAB,      KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                          KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSLS,
        TD(TD_CAPS), HM_A,    HM_S,    HM_D,    HM_F,    KC_G,                          KC_H,    HM_J,    HM_K,    HM_L,    HM_SCLN, KC_QUOT,
        KC_LBRC,     KC_Z,    AG_X,    KC_C,    KC_V,    KC_B,    KC_EQL,      KC_MPLY, KC_N,    KC_M,    KC_COMM, AG_DOT,  KC_SLSH, KC_RBRC,
                                   OS_SHOT, MED_ESC, NAV_SPC, KC_TAB,          SYM_ENT, NUM_BSPC, FUN_DEL, OS_SUPER
    ),


/*
 * The layers below follow Miryoku's vi version. On each one, the hand that
 * holds the thumb gets plain modifiers (Super Alt Ctrl Shift from the pinky
 * in) and AltGr; every other key of its 3x5 block and thumbs is off (XXX).
 * The keys outside Miryoku's 36 (number row, outer columns, inner keys,
 * outer thumbs) stay transparent. Miryoku's layer locks and Boot key are
 * left out.
 */

/*
 * NAV (hold Space). Clipboard on the top row, arrows on H J K L, Caps Word
 * next to them, Home/PgDn/PgUp/End/Ins below.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | Super|  Alt | Ctrl | Shift| XXX  |-------.    ,-------| Left | Down |  Up  | Right|CapsWd|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | AltGr| XXX  | XXX  | XXX  |-------|    |-------| Home | PgDn | PgUp |  End |  Ins |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      | XXX  | NAV  | / XXX   /       \ Enter\  | Bspc | Del  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_NAV] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, KC_LALT, MID_MOD, KC_LSFT, XXXXXXX,                       KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, CW_TOGG, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, OS_HOME, KC_PGDN, KC_PGUP, OS_END,  KC_INS,  _______,
                                   _______, XXXXXXX, XXXXXXX, XXXXXXX,     KC_ENT,  KC_BSPC, KC_DEL,  _______
    ),

/*
 * NUM (hold Backspace). Numpad under the left hand, . 0 - on the thumbs.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   [  |   7  |   8  |   9  |   ]  |                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |   ;  |   4  |   5  |   6  |   =  |-------.    ,-------| XXX  | Shift| Ctrl |  Alt | Super|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |   `  |   1  |   2  |   3  |   \  |-------|    |-------| XXX  | XXX  | XXX  | AltGr| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |   .  |   0  | /  -    /       \ XXX  \  | NUM  | XXX  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_NUM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LBRC, KC_7,    KC_8,    KC_9,    KC_RBRC,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_SCLN, KC_4,    KC_5,    KC_6,    KC_EQL,                        XXXXXXX, KC_LSFT, MID_MOD, KC_LALT, PNK_MOD, _______,
        _______, KC_GRV,  KC_1,    KC_2,    KC_3,    KC_BSLS, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, KC_DOT,  KC_0,    KC_MINS,     XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),

/*
 * MEDIA (hold Esc thumb). Underglow on the top row, previous/volume/next on
 * H J K L under Nav's arrows, Stop/Play/Mute on the thumbs. Miryoku's
 * Bluetooth key is left out; screen brightness (not in Miryoku) is added on
 * ; and /.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Mode+| Hue+ | Sat+ | LED+ |RGBTog|      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | Super|  Alt | Ctrl | Shift| XXX  |-------.    ,-------| Prev | Vol- | Vol+ | Next | Bri+ |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | AltGr| XXX  | XXX  | XXX  |-------|    |-------| XXX  | XXX  | XXX  | XXX  | Bri- |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |MEDIA | XXX  | / XXX   /       \ Stop \  | Play | Mute |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_MEDIA] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       UG_NEXT, UG_HUEU, UG_SATU, UG_VALU, UG_TOGG, _______,
        _______, PNK_MOD, KC_LALT, MID_MOD, KC_LSFT, XXXXXXX,                       KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, OS_BRIU, _______,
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
 * |      |   :  |   $  |   %  |   ^  |   +  |-------.    ,-------| XXX  | Shift| Ctrl |  Alt | Super|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |   ~  |   !  |   @  |   #  |   |  |-------|    |-------| XXX  | XXX  | XXX  | AltGr| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      |   (  |   )  | /  _    /       \ SYM  \  | XXX  | XXX  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_SYM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LCBR, KC_AMPR, KC_ASTR, KC_LPRN, KC_RCBR,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_COLN, KC_DLR,  KC_PERC, KC_CIRC, KC_PLUS,                       XXXXXXX, KC_LSFT, MID_MOD, KC_LALT, PNK_MOD, _______,
        _______, KC_TILD, KC_EXLM, KC_AT,   KC_HASH, KC_PIPE, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, KC_LPRN, KC_RPRN, KC_UNDS,     XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),

/*
 * FUN (hold Delete). F-keys in the numpad shape, PrtSc/ScrLk/Pause beside
 * them, Menu/Space/Tab on the thumbs.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F12 |  F7  |  F8  |  F9  | PrtSc|                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F11 |  F4  |  F5  |  F6  | ScrLk|-------.    ,-------| XXX  | Shift| Ctrl |  Alt | Super|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |  F10 |  F1  |  F2  |  F3  | Pause|-------|    |-------| XXX  | XXX  | XXX  | AltGr| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *                   |      | Menu | Space| / Tab   /       \ XXX  \  | XXX  | FUN  |      |
 *                   `----------------------------'         '------''--------------------'
 */
    [_FUN] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_F12,  KC_F7,   KC_F8,   KC_F9,   OS_SHOT,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_F11,  KC_F4,   KC_F5,   KC_F6,   KC_SCRL,                       XXXXXXX, KC_LSFT, MID_MOD, KC_LALT, PNK_MOD, _______,
        _______, KC_F10,  KC_F1,   KC_F2,   KC_F3,   KC_PAUS, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                                   _______, KC_APP,  KC_SPC,  KC_TAB,      XXXXXXX, XXXXXXX, XXXXXXX, _______
    ),
};
