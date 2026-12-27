// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Miryoku (vi version) with a traditional QWERTY base, for macOS, on the
// stock Sofle Choc. The same layout as keyboards/lily58/keymaps/miryoku,
// plus what only the Sofle has: a fifth thumb per side (macro slots,
// Hyper, Globe), knobs per layer, recorded macros, the Mouse layer in
// Inertia mode and per-key lights. Only Miryoku's layers (Nav, Mouse, Media,
// Num, Sym, Fun): no Adjust, Button, Extra or Tap layer, no layer locks, no
// Boot key.
//
// The rule for changes: never replace a Miryoku key; adding to a slot
// Miryoku leaves unused, or outside its 36 keys, is fine once approved.
// Approved exceptions: Nav's thumbs (Shift+Enter and word delete instead of
// Enter, Backspace, Delete), Nav's bottom row (line start/end as Cmd+arrows
// and the emoji picker instead of Home, End, Insert, which macOS lacks), and
// Media's lights (+ moved up a row, - in their place).
//
// The Mac's input source is U.S. International - PC: ` ~ ' " ^ are dead
// keys, so á é í ó ú ñ come from ' or ~ followed by the letter.
#include QMK_KEYBOARD_H
#include "miryoku_kb.h"
#include "os_keys.h"
#include "keymap_introspection.h"
#include <string.h>

// The OLED names in oled_render_layer_user() follow this order.
enum layers {
    _BASE,
    _NAV,
    _MOUSE,
    _NUM,
    _MEDIA,
    _SYM,
    _FUN,
};


enum custom_keycodes {
    // Macro slots, see macro_t. Hold the thumb to record, double tap to play.
    MACRO_1 = SAFE_RANGE,
    MACRO_2,
    CAPS_KEY, // Caps Word on tap, Caps Lock on double tap, see caps_key()
    // Outer key 0,0: ` and, with Shift, ~, each followed by a Space (both are
    // dead keys on U.S. International - PC), so the symbol types at once.
    GRV_TILD,
    MAC_GLOBE, // consumer usage 0x29D, which QMK has no keycode for
    // Media's right knob, see media_knob().
    MEDIA_KNOB_DN,
    MEDIA_KNOB_UP,
    OS_MODE, // detect the computer, force the Mac or force Linux, see os_keys.c
};

// macOS keys, under the same names as in the Lily58 keymap. On a Linux PC
// os_keys.c translates them: Super Alt Ctrl Shift for the home row mods, Ctrl
// for the Cmd shortcuts, and so on. A new Mac shortcut may need a case there.
// Home row mods Option Ctrl Cmd Shift from the pinky in (Miryoku's own order
// is Cmd Opt Ctrl Shift).
#define HM_A LALT_T(KC_A)
#define HM_S LCTL_T(KC_S)
#define HM_D LGUI_T(KC_D)
#define HM_F LSFT_T(KC_F)
#define HM_J RSFT_T(KC_J)
#define HM_K RGUI_T(KC_K)
#define HM_L RCTL_T(KC_L)
// Left Option on ; too: Right Option is the Spanish key (X and .).
#define HM_SCLN LALT_T(KC_SCLN)
#define PNK_MOD KC_LALT // plain mods on the layers, pinky to middle finger
#define RNG_MOD KC_LCTL
#define MID_MOD KC_LGUI
#define U_UNDO G(KC_Z) // Miryoku's MAC clipboard option
#define U_REDO SGUI(KC_Z)
#define U_CUT G(KC_X)
#define U_COPY G(KC_C)
#define U_PSTE G(KC_V)
#define OS_HOME G(KC_LEFT) // Home/End scroll the document on macOS
#define OS_END G(KC_RGHT)
#define OS_BRIU KC_F15 // what macOS treats as brightness keys
#define OS_BRID KC_F14
// The emoji picker in place of Insert, which macOS lacks.
#define MAC_EMOJI LCG(KC_SPC) // character viewer
// macOS natural scrolling (its default) flips the wheel, so the wheel keys
// swap to move the page the way their arrows point.
#define WH_UP MS_WHLD
#define WH_DOWN MS_WHLU
#define WH_LEFT MS_WHLR
#define WH_RGHT MS_WHLL

// Right Option on X and . held, as in Miryoku (AltGr on Linux).
#define AG_X RALT_T(KC_X)
#define AG_DOT RALT_T(KC_DOT)
// Left Option on Z and / held, beside them. Mac only: plain keys on Linux.
#define AL_Z LALT_T(KC_Z)
#define AL_SLSH LALT_T(KC_SLSH)

// Thumbs
#define MED_ESC LT(_MEDIA, KC_ESC)
#define NAV_SPC LT(_NAV, KC_SPC)
#define MOU_TAB LT(_MOUSE, KC_TAB)
#define SYM_ENT LT(_SYM, KC_ENT)
#define NUM_BSPC LT(_NUM, KC_BSPC)
#define FUN_DEL LT(_FUN, KC_DEL)

// Ctrl Shift Option Cmd at once (the same four on Linux, Super for Cmd), for
// shortcuts set up on the computer. Does nothing on its own.
#define HYPER KC_HYPR

// Macro slots: two recorded key sequences on the outer left thumbs. Hold
// the thumb MACRO_REC_HOLD_MS to record (press it again to stop and save);
// double tap it to play as fast as the host takes it, or at the recorded
// pace with a home row Shift held. A single tap only shows 2X, so a stray
// press types nothing. Each key is stored with the modifiers held at the
// time and the gap since the previous key.
#define MACRO_SLOTS 2
#define MACRO_MAX_KEYS 32
#define MACRO_GAP_UNIT_MS 10 // gap[] unit; 250 units = 2.5 s max
#define MACRO_REC_HOLD_MS 500 // longer than a tap-hold: a hold wipes the slot
#define MACRO_DOUBLE_TAP_MS TAPPING_TERM // release to second press

typedef struct {
    uint8_t  len;
    uint8_t  reserved;
    uint16_t keys[MACRO_MAX_KEYS]; // basic keycode with the QK_MODS bits
    uint8_t  gap[MACRO_MAX_KEYS];  // time before the key, in MACRO_GAP_UNIT_MS
} macro_t;

// Home row mod tapping terms, tuned on Media and kept in the user EEPROM
// block: hold Media, press one of its plain modifiers (the left home row),
// turn the right knob (10 ms a click). See media_knob().
enum hrm_mod { HRM_ALT, HRM_CTRL, HRM_CMD, HRM_SHIFT, HRM_MOD_COUNT };
#define HRM_TERM_MIN 50
#define HRM_TERM_MAX 350
#define HRM_TERM_STEP 10
// Shift/Cmd chords often have almost no key overlap at speed, so they get
// longer by default.
#define HRM_TERM_DEFAULTS \
    { [HRM_ALT] = TAPPING_TERM, [HRM_CTRL] = TAPPING_TERM, [HRM_CMD] = TAPPING_TERM + 100, [HRM_SHIFT] = TAPPING_TERM + 100 }
static const uint16_t    hrm_term_default[HRM_MOD_COUNT] = HRM_TERM_DEFAULTS;

// Everything kept in the user EEPROM block.
typedef struct {
    uint16_t term[HRM_MOD_COUNT];
    macro_t  macro[MACRO_SLOTS];
} user_config_t;
_Static_assert(sizeof(user_config_t) == EECONFIG_USER_DATA_SIZE, "user_config_t must fill the user EEPROM block");

// Spanish characters, as AltGr gives them on Linux: hold Right Option (X or
// ., or Right Option on a layer) and tap a vowel for its accent (á é í ó ú),
// N for ñ, Y for ü, / for ¿; ¡ is
// Right Option + 1, which the Mac layout gives itself. U.S. International -
// PC has Mac-style Option keys (Option+N is a dead key, Option+Y is ¥), so
// these are sent as macOS sequences: the ' ~ or " dead key then the letter,
// and Option+Shift+/. Fills `seq` and returns its length, or 0 when the key
// (a basic keycode, a mod-tap's tap key) isn't one of them. `mods` are the 8-bit mods held, Caps Word's Shift
// included.
static uint8_t spanish_sequence(uint16_t keycode, uint8_t mods, uint16_t seq[2]) {
    if (!(mods & MOD_BIT(KC_RALT))) {
        return 0;
    }
    bool upper = mods & MOD_MASK_SHIFT;
    switch (keycode) {
        case KC_A: // á é í ó ú
        case KC_E:
        case KC_I:
        case KC_O:
        case KC_U:
            seq[0] = KC_QUOT;
            seq[1] = upper ? S(keycode) : keycode;
            return 2;
        case KC_N: // ñ
            seq[0] = S(KC_GRV);
            seq[1] = upper ? S(KC_N) : KC_N;
            return 2;
        case KC_Y: // ü
            seq[0] = S(KC_QUOT);
            seq[1] = upper ? S(KC_U) : KC_U;
            return 2;
        case KC_SLSH: // ¿
            seq[0] = LALT(S(KC_SLSH));
            return 1;
        default:
            return 0;
    }
}

static user_config_t user_config     = {.term = HRM_TERM_DEFAULTS};
static int8_t        macro_recording = -1; // slot being recorded, or -1
static uint32_t      macro_last_key_at;
// The thumb being held, or -1; recording starts once it's held
// MACRO_REC_HOLD_MS. macro_tapped is the slot whose thumb was just tapped,
// waiting MACRO_DOUBLE_TAP_MS for the second tap.
static int8_t        macro_held = -1;
static uint16_t      macro_held_since;
static bool          macro_held_recording;
static int8_t        macro_tapped = -1;
static uint16_t      macro_tapped_at;
// The slot as it was before recording, put back if nothing gets recorded.
static macro_t       macro_backup;

static void macro_save(uint8_t slot) {
    eeconfig_update_user_datablock(&user_config.macro[slot], offsetof(user_config_t, macro) + slot * sizeof(macro_t), sizeof(macro_t));
}

// The knob saves once it has rested HRM_SAVE_DELAY_MS, not on every click,
// to spare the flash behind the emulated EEPROM.
#define HRM_SAVE_DELAY_MS 1000
static bool     hrm_terms_dirty = false;
static uint32_t hrm_terms_changed_at;
// The tapping term Media's right knob tunes, picked by pressing one of
// Media's plain modifiers, in the order of enum hrm_mod; -1 (nothing
// picked) skips tracks. Cleared when Media is released. The terms belong to
// the fingers: on a PC the same four are Super, Alt, Ctrl and Shift.
static int8_t hrm_selected = -1;

static void hrm_terms_save(void) {
    hrm_terms_dirty = false;
    eeconfig_update_user_datablock(user_config.term, offsetof(user_config_t, term), sizeof(user_config.term));
}

static void hrm_terms_reset(void) {
    memcpy(user_config.term, hrm_term_default, sizeof(user_config.term));
    hrm_terms_save();
}

// The tapping-term panel on the master OLED (miryoku_kb.c), with the picked
// modifier highlighted and a hint under the four terms.
static void hrm_terms_panel(const char *hint) {
    oled_show_terms(user_config.term, hrm_selected, hint);
}

#ifdef RGB_MATRIX_ENABLE
// Hue stops at its ends instead of wrapping around, like saturation,
// brightness and speed already do; only the effect keys cycle. Shift reverses
// the key, as QMK's own handling does. Returns false when it handled the key.
static bool rgb_key_no_wrap(uint16_t keycode) {
    bool    shifted = get_mods() & MOD_MASK_SHIFT;
    uint8_t hue     = rgb_matrix_get_hue();
    switch (keycode) {
        case RM_HUEU:
        case RM_HUED:
            if ((keycode == RM_HUEU) != shifted) {
                hue = hue > 255 - RGB_MATRIX_HUE_STEP ? 255 : hue + RGB_MATRIX_HUE_STEP;
            } else {
                hue = hue < RGB_MATRIX_HUE_STEP ? 0 : hue - RGB_MATRIX_HUE_STEP;
            }
            rgb_matrix_sethsv(hue, rgb_matrix_get_sat(), rgb_matrix_get_val());
            return false;
        default:
            return true;
    }
}
#endif

// A press on Media of one of its plain modifiers (Option, Ctrl, Cmd, Shift on
// the left home row) picks its tapping term for the right knob; the modifier
// still acts as one while held. Reads the Mac's key from the keymap, so the
// finger picks the same term on a PC.
static void media_knob_pick(keypos_t key) {
    switch (keycode_at_keymap_location_raw(_MEDIA, key.row, key.col)) {
        case KC_LALT: hrm_selected = HRM_ALT;   break;
        case KC_LCTL: hrm_selected = HRM_CTRL;  break;
        case KC_LGUI: hrm_selected = HRM_CMD;   break;
        case KC_LSFT: hrm_selected = HRM_SHIFT; break;
        default: return;
    }
    hrm_terms_panel("TURN KNOB ");
}

// Media's right knob: previous/next track, or the picked tapping term, 10 ms
// a click within 50-350 ms, shown on the term panel and saved once the knob
// rests.
static void media_knob(bool up) {
    if (hrm_selected < 0) {
        tap_code(up ? KC_MNXT : KC_MPRV);
        return;
    }
    int16_t term = user_config.term[hrm_selected] + (up ? HRM_TERM_STEP : -HRM_TERM_STEP);
    term         = term < HRM_TERM_MIN ? HRM_TERM_MIN : term > HRM_TERM_MAX ? HRM_TERM_MAX : term;
    if (term != user_config.term[hrm_selected]) {
        user_config.term[hrm_selected] = term;
        hrm_terms_dirty                = true;
        hrm_terms_changed_at           = timer_read32();
    }
    hrm_terms_panel(term == HRM_TERM_MIN ? "MIN       " : term == HRM_TERM_MAX ? "MAX       " : "TURN KNOB ");
}

// QMK calls this when the block is missing or EECONFIG_USER_DATA_VERSION
// changed: default terms, empty macros.
void eeconfig_init_user_datablock(void) {
    memset(&user_config, 0, sizeof(user_config));
    memcpy(user_config.term, hrm_term_default, sizeof(user_config.term));
    eeconfig_update_user_datablock(&user_config, 0, sizeof(user_config));
}

void keyboard_post_init_user(void) {
    os_init();
    eeconfig_read_user_datablock(&user_config, 0, sizeof(user_config));
    for (uint8_t i = 0; i < HRM_MOD_COUNT; i++) {
        if (user_config.term[i] < HRM_TERM_MIN || user_config.term[i] > HRM_TERM_MAX) {
            hrm_terms_reset();
            break;
        }
    }
    for (uint8_t slot = 0; slot < MACRO_SLOTS; slot++) {
        if (user_config.macro[slot].len > MACRO_MAX_KEYS) {
            user_config.macro[slot].len = 0;
            macro_save(slot);
        }
    }
}

static void macro_stop_recording(void) {
    uint8_t slot    = macro_recording;
    macro_recording = -1;
    oled_keylog_pause(false);
    oled_dismiss_message();
    if (user_config.macro[slot].len == 0) {
        // Nothing typed (a hold by mistake): keep the old macro.
        user_config.macro[slot] = macro_backup;
        oled_show_value("KEPT", user_config.macro[slot].len);
        return;
    }
    macro_save(slot);
    oled_show_value("SAVED", user_config.macro[slot].len);
}

static void macro_start_recording(uint8_t slot) {
    char text[8];
    if (macro_recording >= 0) {
        macro_stop_recording();
    }
    macro_backup                = user_config.macro[slot];
    user_config.macro[slot].len = 0;
    macro_recording             = slot;
    oled_keylog_pause(true); // keep the recorded keys off the screen
    snprintf(text, sizeof(text), "REC\n%u", slot + 1);
    oled_show_message_sticky(text);
}

// Appends one key to the slot being recorded. `timed` is false for the
// second tap of a two-tap key, which follows the first at once.
static void macro_append(uint8_t mods, uint8_t keycode, bool timed) {
    macro_t *macro = &user_config.macro[macro_recording];
    uint32_t gap   = !timed || macro->len == 0 ? 0 : timer_elapsed32(macro_last_key_at) / MACRO_GAP_UNIT_MS;

    macro->keys[macro->len] = ((uint16_t)mods << 8) | keycode;
    macro->gap[macro->len]  = gap > 250 ? 250 : gap;
    macro->len++;
}

// Called for every key press while recording. Basic keys are stored with
// the modifiers held at the time plus any built into the keycode (Nav's
// Cmd+arrows, the clipboard keys...); mod-tap and layer-tap taps count as
// their tap key, holds don't (their modifier shows up in get_mods() on the
// next key). GRV_TILD and Option+' are stored as the two taps they send.
// Everything else (layers, other custom keys, RGB) is skipped.
static void macro_record_key(uint16_t keycode, keyrecord_t *record) {
    macro_t *macro = &user_config.macro[macro_recording];

    uint8_t builtin_mods = 0;
    bool    grave_key    = keycode == GRV_TILD;
    if (grave_key) {
        keycode = KC_GRV;
    } else if (IS_QK_MOD_TAP(keycode)) {
        if (record->tap.count == 0) {
            return;
        }
        keycode = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
    } else if (IS_QK_LAYER_TAP(keycode)) {
        if (record->tap.count == 0) {
            return;
        }
        keycode = QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
    } else if (IS_QK_MODS(keycode)) {
        builtin_mods = QK_MODS_GET_MODS(keycode) & 0x0F; // either side as left
        keycode      = QK_MODS_GET_BASIC_KEYCODE(keycode);
    }
    if (keycode <= KC_TRNS || !IS_QK_BASIC(keycode) || IS_MODIFIER_KEYCODE(keycode)) {
        return;
    }

    uint8_t mods = get_mods() | get_weak_mods() | get_oneshot_mods() | get_speculative_mods();
    // Caps Word adds its Shift after this runs, and Caps Lock is host state
    // that playback can't count on, so store the Shift they give. Caps Word
    // shifts letters and - (to _) when no mod other than Shift or AltGr is
    // held, as in process_caps_word() and caps_word_press_user(); macOS Caps
    // Lock only shifts letters.
    bool letter = keycode >= KC_A && keycode <= KC_Z;
    if ((is_caps_word_on() && (letter || keycode == KC_MINS) && !(mods & ~(MOD_MASK_SHIFT | MOD_BIT(KC_RALT)))) || (letter && host_keyboard_led_state().caps_lock)) {
        mods |= MOD_BIT(KC_LSFT);
    }
    // á ñ ü ¿ as the taps spanish_sequence() sends; both or neither.
    uint16_t seq[2];
    uint8_t  seq_len = spanish_sequence(keycode, mods, seq);
    if (seq_len > 0) {
        if (macro->len + seq_len > MACRO_MAX_KEYS) {
            macro_stop_recording();
            oled_show_message("FULL");
            return;
        }
        for (uint8_t i = 0; i < seq_len; i++) {
            macro_append(seq[i] >> 8, seq[i] & 0xFF, i == 0);
        }
        macro_last_key_at = timer_read32();
        if (macro->len == MACRO_MAX_KEYS) {
            macro_stop_recording();
            oled_show_message("FULL");
        }
        return;
    }

    mods = (mods & 0x0F) | (mods >> 4); // right mods count as left

    // GRV_TILD and Option+' send ` (~ with Shift) and a Space
    // (tap_dead_key()), with Option taken off. Stored as those two taps;
    // both or neither.
    if (grave_key || (keycode == KC_QUOT && (mods & MOD_LALT) && !(mods & (MOD_LCTL | MOD_LGUI)))) {
        if (macro->len + 2 > MACRO_MAX_KEYS) {
            macro_stop_recording();
            oled_show_message("FULL");
            return;
        }
        mods &= ~MOD_LALT;
        macro_append(mods | builtin_mods, KC_GRV, true); // ~ with the Shift
        macro_append(mods | builtin_mods, KC_SPC, false);
    } else {
        macro_append(mods | builtin_mods, keycode, true);
    }
    macro_last_key_at = timer_read32();

    if (macro->len == MACRO_MAX_KEYS) {
        macro_stop_recording();
        oled_show_message("FULL");
    }
}

// Playback runs in the background, one key per housekeeping_task_user()
// call, so the keyboard keeps working; at the recorded pace a key waits for
// its gap. Any key press stops it (STOP) and is swallowed, see
// process_record_user(). The keylog is paused meanwhile so the stopping key
// isn't logged either.
static int8_t   macro_playing = -1; // slot being played, or -1
static uint8_t  macro_play_pos;
static bool     macro_play_paced;
static uint32_t macro_play_next_at;
static bool     macro_keylog_resume; // resume in post_process_record_user()

static void macro_play(uint8_t slot) {
    if (user_config.macro[slot].len == 0) {
        oled_show_value("EMPTY", slot + 1);
        return;
    }
    macro_play_paced = (get_mods() | get_weak_mods() | get_oneshot_mods()) & MOD_MASK_SHIFT;
    del_weak_mods(MOD_MASK_SHIFT);
    del_oneshot_mods(MOD_MASK_SHIFT);
    macro_playing      = slot;
    macro_play_pos     = 0;
    macro_play_next_at = timer_read32();
    oled_keylog_pause(true);
}

static void macro_play_stop(void) {
    macro_playing = -1;
    oled_keylog_pause(macro_recording >= 0);
}

static void macro_play_task(void) {
    if (macro_playing < 0 || (macro_play_paced && !timer_expired32(timer_read32(), macro_play_next_at))) {
        return;
    }
    const macro_t *macro = &user_config.macro[macro_playing];
    // A held Shift (the one that picked the paced mode) must not capitalise
    // the keys; it's put back after each one, in case it's still held.
    uint8_t mods = get_mods();
    if (mods & MOD_MASK_SHIFT) {
        del_mods(MOD_MASK_SHIFT);
        send_keyboard_report();
    }
    tap_code16(macro->keys[macro_play_pos]);
    if (mods & MOD_MASK_SHIFT) {
        set_mods(mods);
        send_keyboard_report();
    }
    macro_play_pos++;
    if (macro_play_pos >= macro->len) {
        macro_play_stop();
        return;
    }
    macro_play_next_at = timer_read32() + macro->gap[macro_play_pos] * MACRO_GAP_UNIT_MS;
}

// The Caps key was a tap dance; it's a plain custom key now (as on the
// Lily58), which lets Caps Word start on the first
// tap instead of after the dance's wait. A second press within
// TAPPING_TERM of the first one's release is a double tap.
static uint16_t caps_tapped_at;
static uint16_t caps_lock_release_at; // 0: Caps Lock not held down
static uint16_t caps_lock_pressed_at;

// macOS drops a Caps Lock press that releases too fast, so it's held 100 ms
// and let go from housekeeping_task_user(), without blocking the keyboard.
static void tap_caps_lock(void) {
    register_code(KC_CAPS);
    caps_lock_pressed_at = timer_read();
    caps_lock_release_at = 1;
}

// One tap: Caps Word on or off at once, or Caps Lock off if it was on. A
// second tap: the first tap's Caps Word is undone and Caps Lock goes on.
static void caps_key(keyrecord_t *record) {
    if (!record->event.pressed) {
        caps_tapped_at = record->event.time | 1;
        return;
    }
    bool double_tap = caps_tapped_at && TIMER_DIFF_16(record->event.time, caps_tapped_at) <= TAPPING_TERM;
    caps_tapped_at  = 0;
    if (double_tap || host_keyboard_led_state().caps_lock) {
        caps_word_off();
        tap_caps_lock();
    } else {
        caps_word_toggle();
    }
}

void housekeeping_task_user(void) {
    if (caps_lock_release_at && timer_elapsed(caps_lock_pressed_at) >= 100) {
        caps_lock_release_at = 0;
        unregister_code(KC_CAPS);
    }
    if (macro_held >= 0 && !macro_held_recording && timer_elapsed(macro_held_since) >= MACRO_REC_HOLD_MS) {
        macro_held_recording = true;
        macro_start_recording(macro_held);
    }
    // A single tap whose second tap never came: hint at the double tap.
    if (macro_tapped >= 0 && timer_elapsed(macro_tapped_at) > MACRO_DOUBLE_TAP_MS) {
        macro_tapped = -1;
        oled_show_message("2X");
    }
    macro_play_task();
    if (hrm_terms_dirty && timer_elapsed32(hrm_terms_changed_at) >= HRM_SAVE_DELAY_MS) {
        hrm_terms_save();
    }
    os_task(macro_playing >= 0 || macro_recording >= 0 || caps_lock_release_at);
}

// Releasing Media ends the knob's pick, so it goes back to skipping tracks.
layer_state_t layer_state_set_user(layer_state_t state) {
    if (!layer_state_cmp(state, _MEDIA)) {
        hrm_selected = -1;
    }
    return state;
}

void post_process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (macro_keylog_resume) {
        macro_keylog_resume = false;
        macro_play_stop();
    }
}

// GRV_TILD -> ` or ~    Option+' -> ` (Left Alt+' on Linux)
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

    // A press during playback only stops it. Releases go through, so keys
    // held before (the macro thumb, Shift) let go normally. The keylog
    // resumes after post_process_record_kb() has skipped this press.
    if (macro_playing >= 0 && record->event.pressed) {
        macro_playing       = -1;
        macro_keylog_resume = true;
        oled_show_message("STOP");
        return false;
    }
    if (macro_recording >= 0 && record->event.pressed && keycode != MACRO_1 && keycode != MACRO_2) {
        macro_record_key(keycode, record);
    }

    uint8_t mods = get_mods() | get_speculative_mods();

    // Right Option + a vowel, N, Y or /: á, ñ, ü, ¿. Option and Shift are lifted for the
    // taps and put back after, since the key that gives Option is still held.
    // On Linux they go out as they are: AltGr gives these characters itself.
    if (record->event.pressed && !os_is_pc()) {
        // A and / are mod-taps: only their taps count.
        uint16_t typed = IS_QK_MOD_TAP(keycode) && record->tap.count > 0 ? QK_MOD_TAP_GET_TAP_KEYCODE(keycode) : keycode;
        uint16_t seq[2];
        uint8_t  seq_len = spanish_sequence(typed, mods | get_weak_mods() | get_oneshot_mods() | (is_caps_word_on() ? MOD_BIT(KC_LSFT) : 0), seq);
        if (seq_len > 0) {
            uint8_t held = get_mods();
            del_mods(MOD_MASK_ALT | MOD_MASK_SHIFT);
            del_weak_mods(MOD_MASK_SHIFT);
            for (uint8_t i = 0; i < seq_len; i++) {
                tap_code16(seq[i]);
            }
            set_mods(held);
            return false;
        }
    }

    if (record->event.pressed && get_highest_layer(layer_state) == _MEDIA) {
        media_knob_pick(record->event.key);
    }

#ifdef RGB_MATRIX_ENABLE
    if (record->event.pressed && !rgb_key_no_wrap(keycode)) {
        return false;
    }
#endif

    switch (keycode) {
        case MAC_GLOBE:
            host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
            return false;
        case GRV_TILD:
            if (record->event.pressed) {
                tap_dead_key(mods & MOD_MASK_SHIFT ? S(KC_GRV) : KC_GRV);
            }
            return false;
        case KC_QUOT:
            if (record->event.pressed) {
                // On Linux AltGr+' is a plain ', without the dead key.
                // With Ctrl or Cmd too (Hyper) it's a shortcut, not a backtick.
                quot_was_grave = (mods & (os_is_pc() ? MOD_BIT(KC_LALT) : MOD_MASK_ALT)) && !(mods & MOD_MASK_CG);
                if (quot_was_grave) {
                    tap_dead_key(KC_GRV);
                }
            }
            return !quot_was_grave;
        case MEDIA_KNOB_DN:
        case MEDIA_KNOB_UP:
            if (record->event.pressed) {
                media_knob(keycode == MEDIA_KNOB_UP);
            }
            return false;
        case OS_MODE:
            if (record->event.pressed) {
                os_next_mode();
            }
            return false;
        case CAPS_KEY:
            caps_key(record);
            return false;
        case MACRO_1:
        case MACRO_2: {
            uint8_t slot = keycode - MACRO_1;
            if (record->event.pressed) {
                if (macro_recording == slot) {
                    macro_stop_recording(); // a press stops, no hold needed
                } else if (macro_tapped == slot && timer_elapsed(macro_tapped_at) <= MACRO_DOUBLE_TAP_MS) {
                    macro_tapped = -1; // second tap: play now
                    macro_play(slot);
                } else {
                    // housekeeping_task_user() starts recording once it's
                    // held long enough. The press time, not now: a mod-tap
                    // held before it can delay the event.
                    macro_tapped         = -1;
                    macro_held           = slot;
                    macro_held_since     = record->event.time;
                    macro_held_recording = false;
                }
            } else if (macro_held == slot) {
                if (!macro_held_recording) {
                    macro_tapped    = slot; // first tap, wait for the second
                    macro_tapped_at = record->event.time;
                }
                macro_held = -1;
            }
            return false;
        }
        default:
            return true;
    }
}

// Caps Word runs before process_record_user(): if CAPS_KEY ended the word,
// the key would then turn it straight back on.
bool caps_word_press_user(uint16_t keycode) {
    switch (keycode) {
        case CAPS_KEY:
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

// The finger of a home row mod, by its letter, since the modifier depends on
// the computer; -1 for any other key.
static int8_t hrm_finger(uint16_t keycode) {
    if (!IS_QK_MOD_TAP(keycode)) {
        return -1;
    }
    switch (QK_MOD_TAP_GET_TAP_KEYCODE(keycode)) {
        case KC_A:
        case KC_SCLN:
            return HRM_ALT;
        case KC_S:
        case KC_L:
            return HRM_CTRL;
        case KC_D:
        case KC_K:
            return HRM_CMD;
        case KC_F:
        case KC_J:
            return HRM_SHIFT;
        default:
            return -1;
    }
}

// Shift and Cmd (F J D K) get their own tap-hold tuning below: the fast
// chords it is for are Shift+key and Cmd+C/V/Z, and Speculative Hold must
// leave the Mac's Ctrl alone. On a PC, D and K are Ctrl and do the same job.
static bool is_tuned_hrm(uint16_t keycode) {
    int8_t finger = hrm_finger(keycode);
    return finger == HRM_SHIFT || finger == HRM_CMD;
}

// Flow Tap would settle Shift/Cmd as taps before Chordal Hold sees the next
// key, which broke fast Shift+/ and Cmd+V. The other mod-taps keep it.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    return !is_tuned_hrm(keycode) && is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) ? FLOW_TAP_TERM : 0;
}

// Per-modifier terms from user_config, tuned on Media. Everything else (Right
// Option on X and ., the layer thumbs) keeps TAPPING_TERM.
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    int8_t finger = hrm_finger(keycode);
    return finger < 0 ? TAPPING_TERM : user_config.term[finger];
}

// As in Miryoku (QUICK_TAP_TERM 0), but for the layer thumbs only: tap then
// hold always opens the layer instead of auto-repeating Space, Enter...
// Backspace is the exception, as in the earlier layouts: tap, then hold
// again within the tapping term to auto-repeat it. Num then needs a fresh
// hold, not a quick tap-hold right after a Backspace.
#ifndef QUICK_TAP_TERM_PER_KEY
#    error "QUICK_TAP_TERM_PER_KEY missing: get_quick_tap_term() would be ignored (see config.h)"
#endif
uint16_t get_quick_tap_term(uint16_t keycode, keyrecord_t *record) {
    return IS_QK_LAYER_TAP(keycode) && keycode != NUM_BSPC ? 0 : QUICK_TAP_TERM;
}

// The key pressed last, recorded before the tap-hold logic sees it (QMK runs
// pre_process_record_user() first), for get_hold_on_other_key_press().
static keypos_t last_press_pos;
static uint16_t last_press_keycode;

bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        last_press_pos     = record->event.key;
        last_press_keycode = keycode;
    }
    return true;
}

// Shift/Cmd only. With it on Alt/Ctrl, bigrams rolled across hands settled
// as held.
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode);
}


// Shift/Cmd settle as held the moment a punctuation or digit key on the other
// hand is pressed, without waiting for it to be released: F+/ F+; F+' come
// out as ? : " even when typed fast. Letters stay with Permissive Hold, since
// rolls like "for" and "first" start with F; so do , . and -, since words
// end in f before them ("of,", "half-"); = and the outer Tab and Shift ("id=",
// "mk" Tab, which would come out as Cmd shortcuts); and the thumbs ("of ").
bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    if (!is_tuned_hrm(keycode)) {
        return false;
    }
    bool left       = record->event.key.row < MATRIX_ROWS / 2;
    bool other_left = last_press_pos.row < MATRIX_ROWS / 2;
    uint8_t row     = last_press_pos.row % (MATRIX_ROWS / 2);
    if (left == other_left || row == MATRIX_ROWS / 2 - 1) {
        return false; // same hand, or a thumb or inner key
    }
    uint16_t other = last_press_keycode;
    if (IS_QK_MOD_TAP(other)) {
        other = QK_MOD_TAP_GET_TAP_KEYCODE(other);
    } else if (IS_QK_LAYER_TAP(other)) {
        other = QK_LAYER_TAP_GET_TAP_KEYCODE(other);
    }
    switch (other) {
        case KC_A ... KC_Z:
        case KC_COMM:
        case KC_DOT:
        case KC_MINS:
        case KC_EQL:
        case KC_TAB:
        case KC_LSFT:
            return false;
        default:
            return true;
    }
}

// Shift/Cmd only, so Shift-click and Cmd-click are instant. Ctrl stays out:
// Ctrl+click is right-click on macOS.
bool get_speculative_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode);
}

// Thumb keys and knob clicks are exempt from the opposite-hands rule, or a
// home row mod plus a same-side thumb (Cmd+Space, Cmd+Tab) settles as a tap.
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L', '*',           '*', 'R', 'R', 'R', 'R', 'R', 'R',
                   '*', '*', '*', '*', '*',   '*', '*', '*', '*', '*'
);

// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * BASE. Traditional QWERTY. Home row mods Opt Ctrl Cmd Shift from the
 * pinky in, Right Option on X and . held, Left Option on Z and /, Miryoku's layer-tap thumbs (Esc
 * is only there). Outside Miryoku's 36 keys: the number row; the outer
 * columns, as on a standard keyboard (` and ~ typed at once, not as dead
 * keys; plain Tab and Shift; Caps Word; minus, backslash, quote, equals; the
 * brackets are on Num); macro slots on the outer left
 * thumbs (hold to record, double tap to play), Hyper and Globe on the
 * outer right ones; Mute and Play on the knob clicks. Option+' is a backtick
 * too. Spanish: hold X or . (Right Option) and tap a vowel for á é í ó ú, N
 * for ñ, Y for ü, / for ¿, 1 for ¡.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * | ` ~  |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  |   -  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | Tab  |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  |   \  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |CW/Cap|A/Opt |S/Ctl |D/Cmd |F/Sft |   G  |-------.    ,-------|   H  |J/Sft |K/Cmd |L/Ctl |;/Opt |   '  |
 * |------+------+------+------+------+------| Mute  |    | Play  |------+------+------+------+------+------|
 * |Shift |Z/Opt |X/ROpt|   C  |   V  |   B  |-------|    |-------|   N  |   M  |   ,  |./ROpt|//Opt | = +  |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |Macro1|Macro2|Esc/Md|Spc/Nv| /Tab/Ms  /       \Ent/Sy\  |Bs/Num|Del/Fn|Hyper | Globe|
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_BASE] = LAYOUT(
        GRV_TILD,    KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                          KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_TAB,      KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                          KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSLS,
        CAPS_KEY,    HM_A,    HM_S,    HM_D,    HM_F,    KC_G,                          KC_H,    HM_J,    HM_K,    HM_L,    HM_SCLN, KC_QUOT,
        KC_LSFT,     AL_Z,    AG_X,    KC_C,    KC_V,    KC_B,    KC_MUTE,     KC_MPLY, KC_N,    KC_M,    KC_COMM, AG_DOT,  AL_SLSH, KC_EQL,
                              MACRO_1, MACRO_2, MED_ESC, NAV_SPC, MOU_TAB,     SYM_ENT, NUM_BSPC, FUN_DEL, HYPER, MAC_GLOBE
    ),

/*
 * The layers below are Miryoku's vi version, as on the Lily58 (Media's lights
 * and the knobs are Sofle-only). On each one, the hand that holds the thumb
 * gets plain modifiers (Opt Ctrl Cmd Shift from the pinky in) and Right
 * Option; every other key of its 3x5 block and thumbs is off (XXX). The keys
 * outside Miryoku's 36 (number row, outer columns, knob clicks, outer
 * thumbs) stay transparent, except where a layer uses them.
 */

/*
 * NAV (hold Space). Clipboard on the top row, arrows on H J K L, Caps Word
 * next to them, line start/PgDn/PgUp/line end/Emoji picker below (approved
 * exception: Cmd+Left/Right for Home/End, which only scroll on macOS, and
 * the emoji picker for Insert, which macOS lacks). The right knob jumps by
 * word (Option+Left/Right). The right thumbs (approved exception) are
 * Shift+Enter (new line without sending), Option+Backspace and Option+Delete
 * (delete the word before or after the cursor) instead of Miryoku's plain
 * Enter/Backspace/Delete. Plain Backspace repeats from Base (tap, then
 * hold).
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| Left | Down |  Up  | Right|CapsWd|      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------|LnStrt| PgDn | PgUp |LnEnd | Emoji|      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      | XXX  | NAV  | / XXX   /       \S+Ent \  | wBspc| wDel |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_NAV] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, CW_TOGG, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, OS_HOME, KC_PGDN, KC_PGUP, OS_END,  MAC_EMOJI, _______,
                          _______, _______, XXXXXXX, XXXXXXX, XXXXXXX,     S(KC_ENT), A(KC_BSPC), A(KC_DEL), _______, _______
    ),

/*
 * MOUSE (hold Tab). Miryoku's vi version: pointer on H J K L, wheel below
 * it, buttons on the thumbs, clipboard on the top row. The right knob
 * zooms (Cmd+- / Cmd+=), its click resets the zoom (Cmd+0).
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| MsLft| MsDn | MsUp | MsRgt| XXX  |      |
 * |------+------+------+------+------+------|       |    | Zoom0 |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------| WhLft| WhDn | WhUp | WhRgt| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      | XXX  | XXX  | /MOUSE  /       \ Btn2 \  | Btn1 | Btn3 |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_MOUSE] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       MS_LEFT, MS_DOWN, MS_UP,   MS_RGHT, XXXXXXX, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     G(KC_0), WH_LEFT, WH_DOWN, WH_UP,   WH_RGHT, XXXXXXX, _______,
                          _______, _______, XXXXXXX, XXXXXXX, XXXXXXX,     MS_BTN2, MS_BTN1, MS_BTN3, _______, _______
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
 *            |      |      |   .  |   0  | /  -    /       \ XXX  \  | NUM  | XXX  |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_NUM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LBRC, KC_7,    KC_8,    KC_9,    KC_RBRC,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_SCLN, KC_4,    KC_5,    KC_6,    KC_EQL,                        XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_GRV,  KC_1,    KC_2,    KC_3,    KC_BSLS, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                          _______, _______, KC_DOT,  KC_0,    KC_MINS,     XXXXXXX, XXXXXXX, XXXXXXX, _______, _______
    ),

/*
 * MEDIA (hold Esc thumb). Miryoku's vi Media layer, previous/volume/next on
 * H J K L under Nav's arrows, Stop/Play/Mute on the thumbs, Out Auto (no-op
 * on a wired board), with the lights rearranged (approved exception to "never
 * replace a Miryoku key"): Miryoku's Effect+, Hue+, Sat+, LED+ moved up to the
 * number row and their - variants in their place, so each + sits above its
 * -; the effect speed +/- next to them, its - in Miryoku's RGB on/off spot,
 * and RGB on/off on the outer column, beside Speed+. Below it, OS picks the
 * computer: detect it, always the Mac, always Linux. The other unused keys
 * around the light block are off, so they type nothing. The right knob skips
 * tracks; after a press of one of the plain modifiers (left home row) it
 * tunes that home row mod's tapping term (10 ms a click, 50-350 ms) until
 * Media is released.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    | Mode+| Hue+ | Sat+ | LED+ | Spd+ |RGBTog|
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Mode-| Hue- | Sat- | LED- | Spd- |  OS  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| Prev | Vol- | Vol+ | Next | XXX  | XXX  |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------| XXX  | XXX  | XXX  | XXX  |OutAut| XXX  |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      |MEDIA | XXX  | / XXX   /       \ Stop \  | Play | Mute |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_MEDIA] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       RM_NEXT, RM_HUEU, RM_SATU, RM_VALU, RM_SPDU, RM_TOGG,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       RM_PREV, RM_HUED, RM_SATD, RM_VALD, RM_SPDD, OS_MODE,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, XXXXXXX, XXXXXXX,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, OU_AUTO, XXXXXXX,
                          _______, _______, XXXXXXX, XXXXXXX, XXXXXXX,     KC_MSTP, KC_MPLY, KC_MUTE, _______, _______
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
 *            |      |      |   (  |   )  | /  _    /       \ SYM  \  | XXX  | XXX  |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_SYM] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_LCBR, KC_AMPR, KC_ASTR, KC_LPRN, KC_RCBR,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_COLN, KC_DLR,  KC_PERC, KC_CIRC, KC_PLUS,                       XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_TILD, KC_EXLM, KC_AT,   KC_HASH, KC_PIPE, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                          _______, _______, KC_LPRN, KC_RPRN, KC_UNDS,     XXXXXXX, XXXXXXX, XXXXXXX, _______, _______
    ),

/*
 * FUN (hold Delete). Miryoku's: F-keys in the numpad shape, PrtSc/ScrLk/
 * Pause beside them, Menu/Space/Tab on the thumbs. The knobs keep their
 * Base jobs.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F12 |  F7  |  F8  |  F9  | PrtSc|                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F11 |  F4  |  F5  |  F6  | ScrLk|-------.    ,-------| XXX  | Shift|  Cmd | Ctrl |  Opt |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      |  F10 |  F1  |  F2  |  F3  | Pause|-------|    |-------| XXX  | XXX  | XXX  | ROpt | XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      | Menu | Space| / Tab   /       \ XXX  \  | XXX  | FUN  |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_FUN] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_F12,  KC_F7,   KC_F8,   KC_F9,   KC_PSCR,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_F11,  KC_F4,   KC_F5,   KC_F6,   KC_SCRL,                       XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_F10,  KC_F1,   KC_F2,   KC_F3,   KC_PAUS, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                          _______, _______, KC_APP,  KC_SPC,  KC_TAB,      XXXXXXX, XXXXXXX, XXXXXXX, _______, _______
    ),
};
// clang-format on

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    // Base: screen brightness (macOS maps F14/F15 to it) and volume. On a
    // layer the knob opposite the holding thumb does the layer's job: Nav
    // jumps by word, Mouse zooms (its click resets the zoom), Media skips
    // tracks or tunes the picked tapping term (media_knob()). Anything else falls
    // through to Base.
    [_BASE]   = { ENCODER_CCW_CW(OS_BRID, OS_BRIU),       ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [_NAV]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(A(KC_LEFT), A(KC_RGHT)) },
    [_MOUSE]  = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(G(KC_MINS), G(KC_EQL)) },
    [_NUM]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_MEDIA]  = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(MEDIA_KNOB_DN, MEDIA_KNOB_UP) },
    [_SYM]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_FUN]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
};
#endif

#ifdef OLED_ENABLE
// The held layer's icon on the master OLED's Miryoku status screen
// (miryoku_kb.c); Base shows the logo.
oled_layer_icon_t oled_layer_icon_user(uint8_t layer) {
    switch (layer) {
        case _NAV:    return OLED_LAYER_ICON_NAV;
        case _MOUSE:  return OLED_LAYER_ICON_MOUSE;
        case _MEDIA:  return OLED_LAYER_ICON_MEDIA;
        case _NUM:    return OLED_LAYER_ICON_NUM;
        case _SYM:    return OLED_LAYER_ICON_SYM;
        case _FUN:    return OLED_LAYER_ICON_FUN;
        default:      return OLED_LAYER_ICON_LOGO;
    }
}
#endif

#ifdef RGB_MATRIX_ENABLE
// Light the keys that do something on the held layer, one colour per
// layer, and blank the rest. The XXX keys and the
// transparent ones stay dark. The slave half needs SPLIT_LAYER_STATE_ENABLE
// for this.
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer = get_highest_layer(layer_state);
    if (layer == _BASE) {
        return true;
    }
    uint8_t hue;
    switch (layer) {
        case _NAV:    hue = 128; break; // cyan
        case _MOUSE:  hue = 43;  break; // yellow
        case _MEDIA:  hue = 213; break; // magenta
        case _NUM:    hue = 170; break; // blue
        case _SYM:    hue = 191; break; // purple
        default:      hue = 85;  break; // green, Fun
    }
    RGB on = hsv_to_rgb((HSV){hue, 255, rgb_matrix_get_val()});

    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            uint8_t index = g_led_config.matrix_co[row][col];
            if (index < led_min || index >= led_max) { // NO_LED is past led_max too
                continue;
            }
            if (keymap_key_to_keycode(layer, (keypos_t){col, row}) > KC_TRNS) {
                rgb_matrix_set_color(index, on.r, on.g, on.b);
            } else {
                rgb_matrix_set_color(index, 0, 0, 0);
            }
        }
    }
    return false;
}
#endif
