// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Miryoku for macOS, as on the Lily58: the 3x5 block, the inner three
// thumbs and the layers Nav, Num, Media, Sym and Fun are lily58cat's macOS
// keymap (keyboards/lily58cat/keymaps/default/keymap.c with
// LILY58CAT_MACOS). The keys Miryoku doesn't use (number row, outer
// columns, knob clicks, outer thumbs) keep the default Sofle keymap's BASE
// keys, and its Adjust layer comes along on 9,0. Miryoku's Mouse layer is
// added on the Tab thumb (the Lily58 has no flash for it). Like the Lily58,
// no Button, Extra or Tap layers, no layer locks, no Boot key.
//
// The Mac's input source is U.S. International - PC: ` ~ ' " ^ are dead
// keys, so á é í ó ú ñ come from ' or ~ followed by the letter.
#include QMK_KEYBOARD_H
#include "miryoku_kb.h"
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
    _ADJUST,
};


enum custom_keycodes {
    // Home row mod tapping terms, see user_config. Selectors in the order of
    // enum hrm_mod, the knob steps, then show and reset.
    HRM_SEL_ALT = SAFE_RANGE,
    HRM_SEL_CTRL,
    HRM_SEL_CMD,
    HRM_SEL_SHIFT,
    HRM_KNOB_UP,
    HRM_KNOB_DN,
    HRM_SHOW,
    HRM_RESET,
    // Macro slots, see macro_t. Hold the thumb to record, double tap to play.
    MACRO_1,
    MACRO_2,
    CAPS_KEY, // Caps Word on tap, Caps Lock on double tap, see caps_key()
    SHOT_KEY, // screenshots, see shot_key()
    // Outer key 0,0: ` and, with Shift, ~, each followed by a Space (both are
    // dead keys on U.S. International - PC), so the symbol types at once.
    GRV_TILD,
};

// lily58cat's LILY58CAT_MACOS values (except the mod order), under the same names, so the two
// keymaps can be compared (and an OS switch added later).
// Home row mods Option Ctrl Cmd Shift from the pinky in, the default Sofle
// keymap's order (Miryoku has Cmd Opt Ctrl Shift, the Lily58's macOS keymap
// Ctrl Opt Cmd Shift).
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
#define OS_SHOT SGUI(KC_4) // area screenshot
// Mac keys in place of PC ones (Insert, Scroll Lock, Pause, Menu).
#define MAC_EMOJI LCG(KC_SPC) // character viewer
#define MAC_LOCK LCG(KC_Q)    // lock screen
// macOS natural scrolling (its default) flips the wheel, so the wheel keys
// swap to move the page the way their arrows point.
#define WH_UP MS_WHLD
#define WH_DOWN MS_WHLU
#define WH_LEFT MS_WHLR
#define WH_RGHT MS_WHLL

// Right Option on X and . held, as in Miryoku (AltGr on Linux).
#define AG_X RALT_T(KC_X)
#define AG_DOT RALT_T(KC_DOT)

// Thumbs
#define MED_ESC LT(_MEDIA, KC_ESC)
#define NAV_SPC LT(_NAV, KC_SPC)
#define MOU_TAB LT(_MOUSE, KC_TAB)
#define SYM_ENT LT(_SYM, KC_ENT)
#define NUM_BSPC LT(_NUM, KC_BSPC)
#define FUN_DEL LT(_FUN, KC_DEL)

// macOS screenshots: tap Cmd+Shift+4 (area), double tap Cmd+Shift+3 (whole
// screen), hold Cmd+Shift+5 (capture panel).
#define SCREENSHOT SHOT_KEY

// Right outer thumb: tap for the macOS Globe key, hold for Adjust. QMK has
// no keycode for Globe (consumer usage 0x29D), so the tap keycode is a
// placeholder that process_record_user() replaces; F24 is never sent.
#define GLB_ADJ LT(_ADJUST, KC_F24)

// Each home row modifier's tapping term is adjustable from Adjust: tap A, S,
// D or F to pick its modifier (Alt/Ctrl/Cmd/Shift), then turn the left knob (5 ms per
// detent). G shows all four, B resets them. The terms are kept in the user
// EEPROM block, so they survive reboots; the selection isn't, and starts at
// Shift. The block has the same layout as the default keymap's, so both
// keymaps share the terms and the macros.
enum hrm_mod { HRM_ALT, HRM_CTRL, HRM_CMD, HRM_SHIFT, HRM_MOD_COUNT };

#define HRM_TERM_STEP 5
#define HRM_TERM_MIN 100
#define HRM_TERM_MAX 500
// Shift/Cmd chords often have almost no key overlap at speed, so they get
// extra time for the chord to register.
#define HRM_TERM_DEFAULTS \
    { [HRM_ALT] = TAPPING_TERM, [HRM_CTRL] = TAPPING_TERM, [HRM_CMD] = TAPPING_TERM + 150, [HRM_SHIFT] = TAPPING_TERM + 150 }

static const char *const hrm_mod_name[HRM_MOD_COUNT] = {"ALT", "CTRL", "CMD", "SHIFT"};
static const uint16_t    hrm_term_default[HRM_MOD_COUNT] = HRM_TERM_DEFAULTS;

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

// Everything kept in the user EEPROM block.
typedef struct {
    uint16_t term[HRM_MOD_COUNT];
    macro_t  macro[MACRO_SLOTS];
} user_config_t;
_Static_assert(sizeof(user_config_t) == EECONFIG_USER_DATA_SIZE, "user_config_t must fill the user EEPROM block");

// Spanish characters as on the Lily58 under Linux: hold Right Option (X or
// ., or Right Option on a layer) and tap N for ñ, Y for ü, / for ¿; ¡ is
// Right Option + 1, which the Mac layout gives itself. U.S. International -
// PC has Mac-style Option keys (Option+N is a dead key, Option+Y is ¥), so
// these are sent as macOS sequences: the ~ or " dead key then the letter,
// and Option+Shift+/. Fills `seq` and returns its length, or 0 when the key
// isn't one of them. `mods` are the 8-bit mods held, Caps Word's Shift
// included.
static uint8_t spanish_sequence(uint16_t keycode, uint8_t mods, uint16_t seq[2]) {
    if (!(mods & MOD_BIT(KC_RALT))) {
        return 0;
    }
    bool upper = mods & MOD_MASK_SHIFT;
    switch (keycode) {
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
static enum hrm_mod  hrm_selected    = HRM_SHIFT; // what the knob adjusts
static int8_t        macro_recording = -1;        // slot being recorded, or -1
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

// Knob changes are saved once the knob has rested HRM_SAVE_DELAY_MS, not on
// every detent, to spare the flash behind the emulated EEPROM.
#define HRM_SAVE_DELAY_MS 1000
static bool     hrm_terms_dirty = false;
static uint32_t hrm_terms_changed_at;

static void hrm_terms_save(void) {
    hrm_terms_dirty = false;
    eeconfig_update_user_datablock(user_config.term, offsetof(user_config_t, term), sizeof(user_config.term));
}

static void macro_save(uint8_t slot) {
    eeconfig_update_user_datablock(&user_config.macro[slot], offsetof(user_config_t, macro) + slot * sizeof(macro_t), sizeof(macro_t));
}

static void hrm_terms_reset(void) {
    memcpy(user_config.term, hrm_term_default, sizeof(user_config.term));
    hrm_terms_save();
}

// QMK calls this when the block is missing or EECONFIG_USER_DATA_VERSION
// changed: default terms, empty macros.
void eeconfig_init_user_datablock(void) {
    memset(&user_config, 0, sizeof(user_config));
    memcpy(user_config.term, hrm_term_default, sizeof(user_config.term));
    eeconfig_update_user_datablock(&user_config, 0, sizeof(user_config));
}

void keyboard_post_init_user(void) {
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

// Clamps, schedules a save if it changed (see housekeeping_task_user()), and
// shows the value either way.
static void hrm_term_set(enum hrm_mod mod, uint16_t term) {
    if (term < HRM_TERM_MIN) {
        term = HRM_TERM_MIN;
    } else if (term > HRM_TERM_MAX) {
        term = HRM_TERM_MAX;
    }
    if (term != user_config.term[mod]) {
        user_config.term[mod] = term;
        hrm_terms_dirty       = true;
        hrm_terms_changed_at  = timer_read32();
    }
    oled_show_value(hrm_mod_name[mod], user_config.term[mod]);
}

// All four, one per two OLED rows.
static void hrm_terms_show(void) {
    char text[48];
    snprintf(text, sizeof(text), "%s\n%u\n%s\n%u\n%s\n%u\n%s\n%u", hrm_mod_name[HRM_ALT], user_config.term[HRM_ALT], hrm_mod_name[HRM_CTRL], user_config.term[HRM_CTRL], hrm_mod_name[HRM_CMD], user_config.term[HRM_CMD], hrm_mod_name[HRM_SHIFT], user_config.term[HRM_SHIFT]);
    oled_show_message(text);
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
        if (record->tap.count == 0 || keycode == GLB_ADJ) { // Globe isn't a key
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
    // ñ ü ¿ as the taps spanish_sequence() sends; both or neither.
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
    if (grave_key || (keycode == KC_QUOT && (mods & MOD_LALT))) {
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

// The Caps and Screenshot keys were tap dances; they're plain custom keys
// now (as on the Lily58), which lets Caps Word start on the first
// tap instead of after the dance's wait. A second press within
// TAPPING_TERM of the first one's release is a double tap.
static uint16_t caps_tapped_at;
static uint16_t shot_pressed_at, shot_tapped_at;
static bool     shot_held, shot_pending;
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

// macOS screenshots: tap Cmd+Shift+4 (area), double tap Cmd+Shift+3 (whole
// screen), hold Cmd+Shift+5 (capture panel). The single tap waits
// TAPPING_TERM for a second one; housekeeping_task_user() sends it.
static void shot_key(keyrecord_t *record) {
    if (record->event.pressed) {
        if (shot_pending && TIMER_DIFF_16(record->event.time, shot_tapped_at) <= TAPPING_TERM) {
            shot_pending = false;
            tap_code16(G(S(KC_3)));
            return;
        }
        shot_held       = true;
        shot_pressed_at = record->event.time;
    } else if (shot_held) {
        shot_held      = false;
        shot_pending   = true;
        shot_tapped_at = record->event.time;
    }
}

void housekeeping_task_user(void) {
    if (shot_held && timer_elapsed(shot_pressed_at) > TAPPING_TERM) {
        shot_held = false;
        tap_code16(G(S(KC_5)));
    }
    if (shot_pending && timer_elapsed(shot_tapped_at) > TAPPING_TERM) {
        shot_pending = false;
        tap_code16(G(S(KC_4)));
    }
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
}

void post_process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (macro_keylog_resume) {
        macro_keylog_resume = false;
        macro_play_stop();
    }
}

// GRV_TILD -> ` or ~    Option+' -> `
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

    // Right Option + N, Y or /: ñ, ü, ¿. Option and Shift are lifted for the
    // taps and put back after, since the key that gives Option is still held.
    if (record->event.pressed) {
        uint16_t seq[2];
        uint8_t  seq_len = spanish_sequence(keycode, mods | get_weak_mods() | get_oneshot_mods() | (is_caps_word_on() ? MOD_BIT(KC_LSFT) : 0), seq);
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

    switch (keycode) {
        case GLB_ADJ: // tap: Globe; hold: Adjust, left to QMK
            if (record->tap.count > 0) {
                host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
                return false;
            }
            return true;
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
        case HRM_SEL_ALT ... HRM_SEL_SHIFT:
            if (record->event.pressed) {
                hrm_selected = keycode - HRM_SEL_ALT;
                oled_show_value(hrm_mod_name[hrm_selected], user_config.term[hrm_selected]);
            }
            return false;
        case HRM_KNOB_UP:
        case HRM_KNOB_DN:
            if (record->event.pressed) {
                hrm_term_set(hrm_selected, user_config.term[hrm_selected] + (keycode == HRM_KNOB_UP ? HRM_TERM_STEP : -HRM_TERM_STEP));
            }
            return false;
        case HRM_SHOW:
            if (record->event.pressed) {
                hrm_terms_show();
            }
            return false;
        case HRM_RESET:
            if (record->event.pressed) {
                hrm_terms_reset();
                hrm_terms_show();
            }
            return false;
        case CAPS_KEY:
            caps_key(record);
            return false;
        case SHOT_KEY:
            shot_key(record);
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

// Shift and Cmd (F J D K) get their own tap-hold tuning below: the fast
// chords it is for are Shift+key and Cmd+C/V/Z, and Speculative Hold must
// leave Ctrl alone.
static bool is_tuned_hrm(uint16_t keycode) {
    return keycode == HM_F || keycode == HM_J || keycode == HM_D || keycode == HM_K;
}

// Flow Tap would settle Shift/Cmd as taps before Chordal Hold sees the next
// key, which broke fast Shift+/ and Cmd+V. The other mod-taps keep it.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    return !is_tuned_hrm(keycode) && is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) ? FLOW_TAP_TERM : 0;
}

// Per-modifier terms from user_config. Everything else (Right Option on X
// and ., the layer thumbs, the dances) keeps TAPPING_TERM.
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case HM_A:
        case HM_SCLN:
            return user_config.term[HRM_ALT];
        case HM_S:
        case HM_L:
            return user_config.term[HRM_CTRL];
        case HM_D:
        case HM_K:
            return user_config.term[HRM_CMD];
        case HM_F:
        case HM_J:
            return user_config.term[HRM_SHIFT];
        default:
            return TAPPING_TERM;
    }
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
// as held. Globe/Adjust too: a key pressed and released while it's held is
// an Adjust key.
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    return is_tuned_hrm(keycode) || keycode == GLB_ADJ;
}


// Shift/Cmd settle as held the moment a punctuation or digit key on the other
// hand is pressed, without waiting for it to be released: F+/ F+; F+' come
// out as ? : " even when typed fast. Letters stay with Permissive Hold, since
// rolls like "for" and "first" start with F; so do , . and -, since words
// end in f before them ("of,", "half-"); and the thumbs ("of ").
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
 * pinky in (the default Sofle keymap's order), Right Option on X and . held,
 * Miryoku's layer-tap thumbs (Esc and Tab are only there). The outer left
 * column has ` and ~ (typed at once, not as dead keys), = and +, Caps, [.
 * Option+' is a backtick too. Spanish as on the Lily58: hold X or . (Right Option) and tap
 * N for ñ, Y for ü, / for ¿, 1 for ¡. The rest is the default Sofle keymap's: macro slots on the
 * outer left thumbs (hold to record, double tap to play), Screenshot and
 * Globe (tap) / Adjust (hold) on the outer right ones, Mute and Play on the knob clicks.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * | ` ~  |   1  |   2  |   3  |   4  |   5  |                    |   6  |   7  |   8  |   9  |   0  |   -  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * | = +  |   Q  |   W  |   E  |   R  |   T  |                    |   Y  |   U  |   I  |   O  |   P  |   \  |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |CW/Cap|A/Opt |S/Ctl |D/Cmd |F/Sft |   G  |-------.    ,-------|   H  |J/Sft |K/Cmd |L/Ctl |;/Opt |   '  |
 * |------+------+------+------+------+------| Mute  |    | Play  |------+------+------+------+------+------|
 * |   [  |   Z  |X/ROpt|   C  |   V  |   B  |-------|    |-------|   N  |   M  |   ,  |./ROpt|   /  |   ]  |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |Macro1|Macro2|Esc/Md|Spc/Nv| /Tab/Ms  /       \Ent/Sy\  |Bs/Num|Del/Fn| Shot |Glb/Ad|
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_BASE] = LAYOUT(
        GRV_TILD,    KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                          KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS,
        KC_EQL,      KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,                          KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSLS,
        CAPS_KEY,    HM_A,    HM_S,    HM_D,    HM_F,    KC_G,                          KC_H,    HM_J,    HM_K,    HM_L,    HM_SCLN, KC_QUOT,
        KC_LBRC,     KC_Z,    AG_X,    KC_C,    KC_V,    KC_B,    KC_MUTE,     KC_MPLY, KC_N,    KC_M,    KC_COMM, AG_DOT,  KC_SLSH, KC_RBRC,
                              MACRO_1, MACRO_2, MED_ESC, NAV_SPC, MOU_TAB,     SYM_ENT, NUM_BSPC, FUN_DEL, SCREENSHOT, GLB_ADJ
    ),

/*
 * The layers below are the Lily58's (Miryoku's vi version). On each one, the
 * hand that holds the thumb gets plain modifiers (Opt Ctrl Cmd Shift from
 * the pinky in) and Right Option; every other key of its 3x5 block and
 * thumbs is off (XXX). The keys outside Miryoku's 36 (number row, outer
 * columns, knob clicks, outer thumbs) stay transparent.
 */

/*
 * NAV (hold Space). Clipboard on the top row, arrows on H J K L, Caps Word
 * next to them, line start/PgDn/PgUp/line end/Emoji picker below (Insert
 * in Miryoku; macOS has none). The right knob
 * jumps by word (Option+Left/Right). The right thumbs are the default
 * keymap's old Lower keys, not Miryoku's plain Enter/Backspace/Delete:
 * Shift+Enter (new line without sending), Option+Backspace and
 * Option+Delete (delete the word before or after the cursor). Plain
 * Backspace repeats from Base (tap, then hold).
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
 * scrolls, clockwise down. Not on the Lily58
 * (no flash for mouse keys there).
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | XXX  | XXX  | XXX  | XXX  | XXX  |                    | Redo | Paste| Copy |  Cut | Undo |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  Opt | Ctrl |  Cmd | Shift| XXX  |-------.    ,-------| MsLft| MsDn | MsUp | MsRgt| XXX  |      |
 * |------+------+------+------+------+------|       |    |       |------+------+------+------+------+------|
 * |      | XXX  | ROpt | XXX  | XXX  | XXX  |-------|    |-------| WhLft| WhDn | WhUp | WhRgt| XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      | XXX  | XXX  | /MOUSE  /       \ Btn2 \  | Btn1 | Btn3 |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_MOUSE] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       U_REDO,  U_PSTE,  U_COPY,  U_CUT,   U_UNDO,  _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       MS_LEFT, MS_DOWN, MS_UP,   MS_RGHT, XXXXXXX, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, WH_LEFT, WH_DOWN, WH_UP,   WH_RGHT, XXXXXXX, _______,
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
 * MEDIA (hold Esc thumb). RGB on the top row, previous/volume/next on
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
 *            |      |      |MEDIA | XXX  | / XXX   /       \ Stop \  | Play | Mute |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_MEDIA] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,                       RM_NEXT, RM_HUEU, RM_SATU, RM_VALU, RM_TOGG, _______,
        _______, PNK_MOD, RNG_MOD, MID_MOD, KC_LSFT, XXXXXXX,                       KC_MPRV, KC_VOLD, KC_VOLU, KC_MNXT, OS_BRIU, _______,
        _______, XXXXXXX, KC_ALGR, XXXXXXX, XXXXXXX, XXXXXXX, _______,     _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, OS_BRID, _______,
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
 * FUN (hold Delete). F-keys in the numpad shape, area screenshot, Mission
 * Control and Launchpad beside them (Miryoku: PrtSc, ScrLk, Pause), Lock
 * screen/Space/Tab on the thumbs (Miryoku: Menu). Left knob zooms (Cmd+-
 * and Cmd+=), its click resets the zoom (Cmd+0).
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |      |      |      |      |      |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F12 |  F7  |  F8  |  F9  | Shot |                    | XXX  | XXX  | XXX  | XXX  | XXX  |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |  F11 |  F4  |  F5  |  F6  | MCtrl|-------.    ,-------| XXX  | Shift|  Cmd | Ctrl |  Opt |      |
 * |------+------+------+------+------+------| Zoom0 |    |       |------+------+------+------+------+------|
 * |      |  F10 |  F1  |  F2  |  F3  | LPad |-------|    |-------| XXX  | XXX  | XXX  | ROpt | XXX  |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      | Lock | Space| / Tab   /       \ XXX  \  | XXX  | FUN  |      |      |
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_FUN] = LAYOUT(
        _______, _______, _______, _______, _______, _______,                       _______, _______, _______, _______, _______, _______,
        _______, KC_F12,  KC_F7,   KC_F8,   KC_F9,   OS_SHOT,                       XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        _______, KC_F11,  KC_F4,   KC_F5,   KC_F6,   KC_MCTL,                       XXXXXXX, KC_LSFT, MID_MOD, RNG_MOD, PNK_MOD, _______,
        _______, KC_F10,  KC_F1,   KC_F2,   KC_F3,   KC_LPAD, G(KC_0),     _______, XXXXXXX, XXXXXXX, XXXXXXX, KC_ALGR, XXXXXXX, _______,
                          _______, _______, MAC_LOCK, KC_SPC, KC_TAB,      XXXXXXX, XXXXXXX, XXXXXXX, _______, _______
    ),

/*
 * ADJUST (hold the right outer thumb; a tap is Globe), as in the default
 * Sofle keymap. RGB controls on the number row, Mission Control and
 * Dictation on W/R. Home
 * row mod tapping terms: tap A, S, D or F to pick Alt/Ctrl/Cmd/Shift, then
 * turn the left knob (5 ms a detent); G shows all four, B resets them; the
 * values are kept in EEPROM. Left knob click: Do Not Disturb. Right knob:
 * previous/next track. Dictation (Ctrl+Opt+Cmd+D) and Do Not Disturb
 * (Ctrl+Opt+Cmd+N) are chords that have to be bound in System Settings.
 * ,-----------------------------------------.                    ,-----------------------------------------.
 * |RGBTog|Mode- |Mode+ | Hue- | Hue+ |      |                    | Sat- | Sat+ | Bri- | Bri+ | Spd- | Spd+ |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      |      |MCtrl |      | Dict |      |                    |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                    |------+------+------+------+------+------|
 * |      | Alt  | Ctrl | Cmd  | Sft  | Show |-------.    ,-------|      |      |      |      |      |      |
 * |------+------+------+------+------+------|  DND  |    |       |------+------+------+------+------+------|
 * |      |      |      |      |      |Reset |-------|    |-------|      |      |      |      |      |      |
 * `-----------------------------------------/       /     \      \-----------------------------------------'
 *            |      |      |      |      | /       /       \      \  |      |      |      |ADJUST|
 *            `-----------------------------------'         '------''---------------------------'
 */
    [_ADJUST] = LAYOUT(
        RM_TOGG,  RM_PREV, RM_NEXT, RM_HUED,   RM_HUEU,    _______,                     RM_SATD, RM_SATU, RM_VALD,  RM_VALU, RM_SPDD, RM_SPDU,
        _______,  _______, KC_MCTL, _______,   LCAG(KC_D), _______,                     _______, _______, _______,  _______, _______, _______,
        _______,  HRM_SEL_ALT, HRM_SEL_CTRL, HRM_SEL_CMD, HRM_SEL_SHIFT, HRM_SHOW,        _______, _______, _______,  _______, _______, _______,
        _______,  _______, _______, _______,   _______,    HRM_RESET, LCAG(KC_N), _______, _______, _______, _______,  _______, _______, _______,
                           _______, _______,   _______,    _______, _______,  _______, _______, _______, _______, _______
    ),
};
// clang-format on

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    // Base, as in the default Sofle keymap: screen brightness (macOS maps
    // F14/F15 to it) and volume. On a layer the knob opposite the holding
    // thumb does the layer's job: Nav jumps by word, Mouse scrolls
    // (clockwise down), Fun zooms. Adjust: the left knob steps the selected
    // home row mod's tapping term, the right one changes track. Anything
    // else falls through to Base.
    [_BASE]   = { ENCODER_CCW_CW(OS_BRID, OS_BRIU),       ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [_NAV]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(A(KC_LEFT), A(KC_RGHT)) },
    [_MOUSE]  = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(WH_UP, WH_DOWN) },
    [_NUM]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_MEDIA]  = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_SYM]    = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),       ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_FUN]    = { ENCODER_CCW_CW(G(KC_MINS), G(KC_EQL)),  ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_ADJUST] = { ENCODER_CCW_CW(HRM_KNOB_DN, HRM_KNOB_UP), ENCODER_CCW_CW(KC_MPRV, KC_MNXT) },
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
        case _ADJUST: return OLED_LAYER_ICON_ADJUST;
        default:      return OLED_LAYER_ICON_LOGO;
    }
}
#endif

#ifdef RGB_MATRIX_ENABLE
// Light the keys that do something on the held layer, one colour per
// layer, and blank the rest, as in the default keymap. The XXX keys and the
// transparent ones stay dark. On Adjust the rest keeps the running effect so
// you can see what you're adjusting. The slave half needs
// SPLIT_LAYER_STATE_ENABLE for this.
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
        case _FUN:    hue = 85;  break; // green
        default:      hue = 21;  break; // orange, Adjust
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
            } else if (layer != _ADJUST) {
                rgb_matrix_set_color(index, 0, 0, 0);
            }
        }
    }
    return false;
}
#endif
