// Copyright 2019 Manna Harbour, 2026 edieguez
// https://github.com/manna-harbour/miryoku
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Miryoku, unmodified, transcribed from Miryoku QMK (manna-harbour/
// miryoku_qmk, branch miryoku, a014046, 2025-02-28) built with
// MIRYOKU_ALPHAS=QWERTY, MIRYOKU_TAP=QWERTY and MIRYOKU_CLIPBOARD=MAC; every
// other option is Miryoku's default (Extra is QWERTY, Nav is the default
// arrows-on-JKL' version, layers not flipped, no thumb combos). The keys sit
// where Miryoku's own Sofle mapping puts them: the 3x5 blocks on columns 1-5
// of rows 1-3 (5-8 on the right), the thumbs on 4,2-4,4 and 9,4-9,2. Every
// other key (number row, outer columns, knob clicks, outer thumbs) is off,
// as in Miryoku. The knobs keep QMK's default, volume.
//
// The only changes are names: QMK renamed the keycodes Miryoku uses
// (RGB_* -> RM_* for RGB Matrix, KC_MS_* / KC_WH_* / KC_BTN* -> MS_*).
//
// The layer diagrams show Miryoku's 36 keys. Mods are written for macOS:
// Gui is Cmd, Alt is Option, AltGr is Right Option.
#include QMK_KEYBOARD_H

// Miryoku's layer list, in its order.
enum layers {
    U_BASE,
    U_EXTRA,
    U_TAP,
    U_BUTTON,
    U_NAV,
    U_MOUSE,
    U_MEDIA,
    U_NUM,
    U_SYM,
    U_FUN,
};

#define U_NP KC_NO // key is not present
#define U_NA KC_NO // present but not available for use
#define U_NU KC_NO // available but not used

// MIRYOKU_CLIPBOARD=MAC
#define U_RDO LSG(KC_Z)
#define U_PST LGUI(KC_V)
#define U_CPY LGUI(KC_C)
#define U_CUT LGUI(KC_X)
#define U_UND LGUI(KC_Z)

// Additional Features double tap guard: these keys act on the second tap.
// Boot enters the bootloader. On the top row, Base, Extra and Tap pick the
// alphas. On the bottom row, the layer keys lock a layer by making it the
// default one (index finger: this layer; middle finger: the opposite one);
// double tap Base on its top row to unlock.
enum {
    U_TD_BOOT,
    U_TD_U_BASE,
    U_TD_U_EXTRA,
    U_TD_U_TAP,
    U_TD_U_BUTTON,
    U_TD_U_NAV,
    U_TD_U_MOUSE,
    U_TD_U_MEDIA,
    U_TD_U_NUM,
    U_TD_U_SYM,
    U_TD_U_FUN,
};

void u_td_fn_boot(tap_dance_state_t *state, void *user_data) {
    if (state->count == 2) {
        reset_keyboard();
    }
}

#define U_TD_FN_LAYER(LAYER)                                                     \
    void u_td_fn_##LAYER(tap_dance_state_t *state, void *user_data) {           \
        if (state->count == 2) {                                                 \
            default_layer_set((layer_state_t)1 << LAYER);                        \
        }                                                                        \
    }
U_TD_FN_LAYER(U_BASE)
U_TD_FN_LAYER(U_EXTRA)
U_TD_FN_LAYER(U_TAP)
U_TD_FN_LAYER(U_BUTTON)
U_TD_FN_LAYER(U_NAV)
U_TD_FN_LAYER(U_MOUSE)
U_TD_FN_LAYER(U_MEDIA)
U_TD_FN_LAYER(U_NUM)
U_TD_FN_LAYER(U_SYM)
U_TD_FN_LAYER(U_FUN)

tap_dance_action_t tap_dance_actions[] = {
    [U_TD_BOOT]     = ACTION_TAP_DANCE_FN(u_td_fn_boot),
    [U_TD_U_BASE]   = ACTION_TAP_DANCE_FN(u_td_fn_U_BASE),
    [U_TD_U_EXTRA]  = ACTION_TAP_DANCE_FN(u_td_fn_U_EXTRA),
    [U_TD_U_TAP]    = ACTION_TAP_DANCE_FN(u_td_fn_U_TAP),
    [U_TD_U_BUTTON] = ACTION_TAP_DANCE_FN(u_td_fn_U_BUTTON),
    [U_TD_U_NAV]    = ACTION_TAP_DANCE_FN(u_td_fn_U_NAV),
    [U_TD_U_MOUSE]  = ACTION_TAP_DANCE_FN(u_td_fn_U_MOUSE),
    [U_TD_U_MEDIA]  = ACTION_TAP_DANCE_FN(u_td_fn_U_MEDIA),
    [U_TD_U_NUM]    = ACTION_TAP_DANCE_FN(u_td_fn_U_NUM),
    [U_TD_U_SYM]    = ACTION_TAP_DANCE_FN(u_td_fn_U_SYM),
    [U_TD_U_FUN]    = ACTION_TAP_DANCE_FN(u_td_fn_U_FUN),
};

#define TD_BOOT TD(U_TD_BOOT)
#define TD_BASE TD(U_TD_U_BASE)
#define TD_EXTR TD(U_TD_U_EXTRA)
#define TD_TAP TD(U_TD_U_TAP)
#define TD_NAV TD(U_TD_U_NAV)
#define TD_MOUS TD(U_TD_U_MOUSE)
#define TD_MEDI TD(U_TD_U_MEDIA)
#define TD_NUM TD(U_TD_U_NUM)
#define TD_SYM TD(U_TD_U_SYM)
#define TD_FUN TD(U_TD_U_FUN)

// Shift functions: Shift + Caps Word is Caps Lock.
const key_override_t capsword_key_override = ko_make_basic(MOD_MASK_SHIFT, CW_TOGG, KC_CAPS);

const key_override_t *key_overrides[] = {
    &capsword_key_override,
};

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * BASE. Home row mods Cmd Opt Ctrl Shift from the pinky in, Right Option
 * on X and . held, Button on Z and / held.
 * ,------------------------------------.      ,------------------------------------.
 * |   Q  |   W  |   E  |   R  |   T  |      |   Y  |   U  |   I  |   O  |   P  |
 * |A/Cmd |S/Opt |D/Ctl |F/Sft |   G  |      |   H  |J/Sft |K/Ctl |L/Opt |'/Cmd |
 * |Z/Btn |X/ROpt|   C  |   V  |   B  |      |   N  |   M  |   ,  |./ROpt|//Btn |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               |Esc/  |Spc/  |Tab/  |      |Ent/  |Bsp/  |Del/  |
 *               |Media | Nav  |Mouse |      | Sym  | Num  | Fun  |
 */
    [U_BASE] = LAYOUT(
        U_NP, U_NP,              U_NP,         U_NP,         U_NP,         U_NP,                                  U_NP,          U_NP,         U_NP,         U_NP,           U_NP,                 U_NP,
        U_NP, KC_Q,              KC_W,         KC_E,         KC_R,         KC_T,                                  KC_Y,          KC_U,         KC_I,         KC_O,           KC_P,                 U_NP,
        U_NP, LGUI_T(KC_A),      LALT_T(KC_S), LCTL_T(KC_D), LSFT_T(KC_F), KC_G,                                  KC_H,          LSFT_T(KC_J), LCTL_T(KC_K), LALT_T(KC_L),   LGUI_T(KC_QUOT),      U_NP,
        U_NP, LT(U_BUTTON,KC_Z), ALGR_T(KC_X), KC_C,         KC_V,         KC_B,  U_NP,                     U_NP, KC_N,          KC_M,         KC_COMM,      ALGR_T(KC_DOT), LT(U_BUTTON,KC_SLSH), U_NP,
                                 U_NP,         U_NP,         LT(U_MEDIA,KC_ESC), LT(U_NAV,KC_SPC), LT(U_MOUSE,KC_TAB),   LT(U_SYM,KC_ENT), LT(U_NUM,KC_BSPC), LT(U_FUN,KC_DEL), U_NP, U_NP
    ),

/*
 * EXTRA. Alternative alphas, selected with a double tap of Extra on any
 * layer's top row. Miryoku's default, QWERTY: the same as BASE here.
 */
    [U_EXTRA] = LAYOUT(
        U_NP, U_NP,              U_NP,         U_NP,         U_NP,         U_NP,                                  U_NP,          U_NP,         U_NP,         U_NP,           U_NP,                 U_NP,
        U_NP, KC_Q,              KC_W,         KC_E,         KC_R,         KC_T,                                  KC_Y,          KC_U,         KC_I,         KC_O,           KC_P,                 U_NP,
        U_NP, LGUI_T(KC_A),      LALT_T(KC_S), LCTL_T(KC_D), LSFT_T(KC_F), KC_G,                                  KC_H,          LSFT_T(KC_J), LCTL_T(KC_K), LALT_T(KC_L),   LGUI_T(KC_QUOT),      U_NP,
        U_NP, LT(U_BUTTON,KC_Z), ALGR_T(KC_X), KC_C,         KC_V,         KC_B,  U_NP,                     U_NP, KC_N,          KC_M,         KC_COMM,      ALGR_T(KC_DOT), LT(U_BUTTON,KC_SLSH), U_NP,
                                 U_NP,         U_NP,         LT(U_MEDIA,KC_ESC), LT(U_NAV,KC_SPC), LT(U_MOUSE,KC_TAB),   LT(U_SYM,KC_ENT), LT(U_NUM,KC_BSPC), LT(U_FUN,KC_DEL), U_NP, U_NP
    ),

/*
 * TAP. BASE without the holds (no mods, no layers), for games or other
 * people; selected with a double tap of Tap on a layer's top row. It has no
 * way back, as in Miryoku: unplug the board (the default layer isn't saved).
 * ,------------------------------------.      ,------------------------------------.
 * |   Q  |   W  |   E  |   R  |   T  |      |   Y  |   U  |   I  |   O  |   P  |
 * |   A  |   S  |   D  |   F  |   G  |      |   H  |   J  |   K  |   L  |   '  |
 * |   Z  |   X  |   C  |   V  |   B  |      |   N  |   M  |   ,  |   .  |   /  |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               | Esc  | Space| Tab  |      | Enter| Bspc | Del  |
 */
    [U_TAP] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                       KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    U_NP,
        U_NP, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,                       KC_H,    KC_J,    KC_K,    KC_L,    KC_QUOT, U_NP,
        U_NP, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    U_NP,     U_NP,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, U_NP,
                       U_NP,    U_NP,    KC_ESC,  KC_SPC,  KC_TAB,   KC_ENT,  KC_BSPC, KC_DEL,  U_NP,    U_NP
    ),

/*
 * BUTTON (hold Z or /). Clipboard on the top and bottom rows of both hands,
 * mods on both home rows, mouse buttons on the thumbs.
 * ,------------------------------------.      ,------------------------------------.
 * | Undo |  Cut | Copy | Paste| Redo |      | Redo | Paste| Copy |  Cut | Undo |
 * |  Cmd |  Opt | Ctrl | Shift|      |      |      | Shift| Ctrl |  Opt |  Cmd |
 * | Undo |  Cut | Copy | Paste| Redo |      | Redo | Paste| Copy |  Cut | Undo |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               | Btn3 | Btn1 | Btn2 |      | Btn2 | Btn1 | Btn3 |
 */
    [U_BUTTON] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, U_UND,   U_CUT,   U_CPY,   U_PST,   U_RDO,                      U_RDO,   U_PST,   U_CPY,   U_CUT,   U_UND,   U_NP,
        U_NP, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_NU,                       U_NU,    KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, U_NP,
        U_NP, U_UND,   U_CUT,   U_CPY,   U_PST,   U_RDO,   U_NP,     U_NP,    U_RDO,   U_PST,   U_CPY,   U_CUT,   U_UND,   U_NP,
                       U_NP,    U_NP,    MS_BTN3, MS_BTN1, MS_BTN2,  MS_BTN2, MS_BTN1, MS_BTN3, U_NP,    U_NP
    ),

/*
 * NAV (hold Space). Arrows on J K L ', Caps Word on H (Shift+it: Caps
 * Lock), Home/PgDn/PgUp/End on the bottom row, clipboard on top.
 * ,------------------------------------.      ,------------------------------------.
 * | Boot |  Tap | Extra| Base |      |      | Redo | Paste| Copy |  Cut | Undo |
 * |  Cmd |  Opt | Ctrl | Shift|      |      |CapsWd| Left | Down |  Up  | Right|
 * |      | ROpt |  Num |  Nav |      |      |  Ins | Home | PgDn | PgUp |  End |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               |      | NAV  |      |      | Enter| Bspc |  Del |
 */
    [U_NAV] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, TD_BOOT, TD_TAP,  TD_EXTR, TD_BASE, U_NA,                       U_RDO,   U_PST,   U_CPY,   U_CUT,   U_UND,   U_NP,
        U_NP, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_NA,                       CW_TOGG, KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, U_NP,
        U_NP, U_NA,    KC_ALGR, TD_NUM,  TD_NAV,  U_NA,    U_NP,     U_NP,    KC_INS,  KC_HOME, KC_PGDN, KC_PGUP, KC_END,  U_NP,
                       U_NP,    U_NP,    U_NA,    U_NA,    U_NA,     KC_ENT,  KC_BSPC, KC_DEL,  U_NP,    U_NP
    ),

/*
 * MOUSE (hold Tab). Pointer where Nav has the arrows, wheel below it,
 * buttons on the thumbs.
 * ,------------------------------------.      ,------------------------------------.
 * | Boot |  Tap | Extra| Base |      |      | Redo | Paste| Copy |  Cut | Undo |
 * |  Cmd |  Opt | Ctrl | Shift|      |      |      | MsLft| MsDn | MsUp | MsRgt|
 * |      | ROpt |  Sym | Mouse|      |      |      | WhLft| WhDn | WhUp | WhRgt|
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               |      |      | MOUSE|      | Btn2 | Btn1 | Btn3 |
 */
    [U_MOUSE] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, TD_BOOT, TD_TAP,  TD_EXTR, TD_BASE, U_NA,                       U_RDO,   U_PST,   U_CPY,   U_CUT,   U_UND,   U_NP,
        U_NP, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_NA,                       U_NU,    MS_LEFT, MS_DOWN, MS_UP,   MS_RGHT, U_NP,
        U_NP, U_NA,    KC_ALGR, TD_SYM,  TD_MOUS, U_NA,    U_NP,     U_NP,    U_NU,    MS_WHLL, MS_WHLD, MS_WHLU, MS_WHLR, U_NP,
                       U_NP,    U_NP,    U_NA,    U_NA,    U_NA,     MS_BTN2, MS_BTN1, MS_BTN3, U_NP,    U_NP
    ),

/*
 * MEDIA (hold Esc). RGB on top, previous/volume/next where Nav has the
 * arrows, Stop/Play/Mute on the thumbs. OutAuto is Miryoku's USB/Bluetooth
 * output key; it does nothing on this wired board.
 * ,------------------------------------.      ,------------------------------------.
 * | Boot |  Tap | Extra| Base |      |      |RGBTog| Mode+| Hue+ | Sat+ | Bri+ |
 * |  Cmd |  Opt | Ctrl | Shift|      |      |      | Prev | Vol- | Vol+ | Next |
 * |      | ROpt |  Fun | Media|      |      |OutAut|      |      |      |      |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               | MEDIA|      |      |      | Stop | Play | Mute |
 */
    [U_MEDIA] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, TD_BOOT, TD_TAP,  TD_EXTR, TD_BASE, U_NA,                       RM_TOGG, RM_NEXT, RM_HUEU, RM_SATU, RM_VALU, U_NP,
        U_NP, KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, U_NA,                       U_NU,    KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, U_NP,
        U_NP, U_NA,    KC_ALGR, TD_FUN,  TD_MEDI, U_NA,    U_NP,     U_NP,    OU_AUTO, U_NU,    U_NU,    U_NU,    U_NU,    U_NP,
                       U_NP,    U_NP,    U_NA,    U_NA,    U_NA,     KC_MSTP, KC_MPLY, KC_MUTE, U_NP,    U_NP
    ),

/*
 * NUM (hold Backspace). Numpad on the left, . 0 - on the thumbs.
 * ,------------------------------------.      ,------------------------------------.
 * |   [  |   7  |   8  |   9  |   ]  |      |      | Base | Extra|  Tap | Boot |
 * |   ;  |   4  |   5  |   6  |   =  |      |      | Shift| Ctrl |  Opt |  Cmd |
 * |   `  |   1  |   2  |   3  |   \  |      |      |  Num |  Nav | ROpt |      |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               |   .  |   0  |   -  |      |      |  NUM |      |
 */
    [U_NUM] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, KC_LBRC, KC_7,    KC_8,    KC_9,    KC_RBRC,                    U_NA,    TD_BASE, TD_EXTR, TD_TAP,  TD_BOOT, U_NP,
        U_NP, KC_SCLN, KC_4,    KC_5,    KC_6,    KC_EQL,                     U_NA,    KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, U_NP,
        U_NP, KC_GRV,  KC_1,    KC_2,    KC_3,    KC_BSLS, U_NP,     U_NP,    U_NA,    TD_NUM,  TD_NAV,  KC_ALGR, U_NA,    U_NP,
                       U_NP,    U_NP,    KC_DOT,  KC_0,    KC_MINS,  U_NA,    U_NA,    U_NA,    U_NP,    U_NP
    ),

/*
 * SYM (hold Enter). The shifted Num layer, ( ) _ on the thumbs.
 * ,------------------------------------.      ,------------------------------------.
 * |   {  |   &  |   *  |   (  |   }  |      |      | Base | Extra|  Tap | Boot |
 * |   :  |   $  |   %  |   ^  |   +  |      |      | Shift| Ctrl |  Opt |  Cmd |
 * |   ~  |   !  |   @  |   #  |   |  |      |      |  Sym | Mouse| ROpt |      |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               |   (  |   )  |   _  |      |  SYM |      |      |
 */
    [U_SYM] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, KC_LCBR, KC_AMPR, KC_ASTR, KC_LPRN, KC_RCBR,                    U_NA,    TD_BASE, TD_EXTR, TD_TAP,  TD_BOOT, U_NP,
        U_NP, KC_COLN, KC_DLR,  KC_PERC, KC_CIRC, KC_PLUS,                    U_NA,    KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, U_NP,
        U_NP, KC_TILD, KC_EXLM, KC_AT,   KC_HASH, KC_PIPE, U_NP,     U_NP,    U_NA,    TD_SYM,  TD_MOUS, KC_ALGR, U_NA,    U_NP,
                       U_NP,    U_NP,    KC_LPRN, KC_RPRN, KC_UNDS,  U_NA,    U_NA,    U_NA,    U_NP,    U_NP
    ),

/*
 * FUN (hold Delete). F-keys in the numpad shape, PrtSc/ScrLk/Pause beside
 * them, Menu/Space/Tab on the thumbs.
 * ,------------------------------------.      ,------------------------------------.
 * |  F12 |  F7  |  F8  |  F9  | PrtSc|      |      | Base | Extra|  Tap | Boot |
 * |  F11 |  F4  |  F5  |  F6  | ScrLk|      |      | Shift| Ctrl |  Opt |  Cmd |
 * |  F10 |  F1  |  F2  |  F3  | Pause|      |      |  Fun | Media| ROpt |      |
 * `-------------+------+------+------|      |------+------+------+-------------'
 *               | Menu | Space|  Tab |      |      |      |  FUN |
 */
    [U_FUN] = LAYOUT(
        U_NP, U_NP,    U_NP,    U_NP,    U_NP,    U_NP,                       U_NP,    U_NP,    U_NP,    U_NP,    U_NP,    U_NP,
        U_NP, KC_F12,  KC_F7,   KC_F8,   KC_F9,   KC_PSCR,                    U_NA,    TD_BASE, TD_EXTR, TD_TAP,  TD_BOOT, U_NP,
        U_NP, KC_F11,  KC_F4,   KC_F5,   KC_F6,   KC_SCRL,                    U_NA,    KC_LSFT, KC_LCTL, KC_LALT, KC_LGUI, U_NP,
        U_NP, KC_F10,  KC_F1,   KC_F2,   KC_F3,   KC_PAUS, U_NP,     U_NP,    U_NA,    TD_FUN,  TD_MEDI, KC_ALGR, U_NA,    U_NP,
                       U_NP,    U_NP,    KC_APP,  KC_SPC,  KC_TAB,   U_NA,    U_NA,    U_NA,    U_NP,    U_NP
    ),
};
// clang-format on

#ifdef OLED_ENABLE
// Master OLED: the keyboard draws its Base icon for BASE; every other layer
// (Extra and Tap too when they're the default) shows its name, inverted, in
// the 3 rows the icon uses. 5 characters per row.
bool oled_render_layer_user(uint8_t layer) {
    static const char PROGMEM names[][6] = {
        [U_EXTRA] = "EXTRA", [U_TAP] = " TAP ", [U_BUTTON] = " BTN ", [U_NAV] = " NAV ", [U_MOUSE] = "MOUSE",
        [U_MEDIA] = "MEDIA", [U_NUM] = " NUM ", [U_SYM] = " SYM ", [U_FUN] = " FUN ",
    };
    if (layer == U_BASE || layer >= ARRAY_SIZE(names)) {
        return false;
    }
    oled_write_P(PSTR("     "), true);
    oled_write_P(names[layer], true);
    oled_write_P(PSTR("     "), true);
    return true;
}
#endif
