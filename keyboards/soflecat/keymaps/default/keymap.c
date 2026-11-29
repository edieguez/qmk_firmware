/* Copyright 2023 Brian Low
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include QMK_KEYBOARD_H
#include <string.h>

enum layers {
    _BASE,
    _LOWER,
    _UPPER,
    _ADJUST,
};

enum {
    TD_CAPS = 0, // Caps Word on tap, Caps Lock on double tap
    TD_SHOT,     // screenshots, see shot_dance_finished()
};

enum custom_keycodes {
    // macOS Globe key. QMK has no keycode for consumer usage 0x29D (KC_LNG1
    // is something else), so it's sent by hand below.
    MACOS_GLOBE = SAFE_RANGE,
    ES_NTIL, // ñ and ü: Option dead key, then the letter
    ES_UDIA,
    // Home row mod tapping terms, see user_config. Selectors in the order of
    // enum hrm_mod, the knob steps, then show and reset.
    HRM_SEL_ALT,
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
};

#define ES_IQUE A(S(KC_SLSH)) // ¿
#define ES_IEXL A(KC_1)       // ¡
// macOS screenshots: tap Cmd+Shift+4 (area), double tap Cmd+Shift+3 (whole
// screen), hold Cmd+Shift+5 (capture panel).
#define SCREENSHOT TD(TD_SHOT)

// Backspace on tap, Upper on hold. Tap, then hold again to auto-repeat.
// Kept out of get_permissive_hold(): a backspace rolled into the next
// letter has to stay a tap.
#define UPP_BSPC LT(_UPPER, KC_BSPC)

// Each home row modifier's tapping term is adjustable from Adjust: tap A, S,
// D or F to pick Alt/Ctrl/Cmd/Shift, then turn the left knob (5 ms per
// detent). G shows all four, B resets them. The terms are kept in the user
// EEPROM block, so they survive reboots; the selection isn't, and starts at
// Shift. QMK's Dynamic Tapping Term wasn't used: it moves the one global
// term and doesn't save it.
enum hrm_mod { HRM_ALT, HRM_CTRL, HRM_CMD, HRM_SHIFT, HRM_MOD_COUNT };

#define HRM_TERM_STEP 5
#define HRM_TERM_MIN 100
#define HRM_TERM_MAX 500
// Shift/Cmd chords often have almost no key overlap at speed, so they get
// extra time for the chord to register. +80 wasn't enough. Hold On Other Key
// Press fixed the misses but fired on plain bigrams ("fi" -> "I").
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
// the modifiers held at the time plus any built into the keycode (Lower's
// S(KC_ENTER), A(KC_BSPC), ¡, ¿...); mod-tap and layer-tap taps count as
// their tap key, holds don't (their modifier shows up in get_mods() on the
// next key). ñ and ü are stored as their two taps. Everything else
// (layers, other custom keys, RGB) is skipped.
static void macro_record_key(uint16_t keycode, keyrecord_t *record) {
    macro_t *macro = &user_config.macro[macro_recording];

    // ñ and ü as tap_mac_accent() sends them: the Option dead key without
    // Shift, then the letter, shifted for a capital. Both or neither.
    if (keycode == ES_NTIL || keycode == ES_UDIA) {
        if (macro->len + 2 > MACRO_MAX_KEYS) {
            macro_stop_recording();
            oled_show_message("FULL");
            return;
        }
        uint8_t letter = keycode == ES_NTIL ? KC_N : KC_U;
        uint8_t mods   = get_mods() | get_weak_mods() | get_oneshot_mods();
        mods           = (mods & 0x0F) | (mods >> 4);
        bool upper     = (mods & MOD_LSFT) || is_caps_word_on() || host_keyboard_led_state().caps_lock;
        mods &= ~MOD_LSFT;
        macro_append(mods | MOD_LALT, letter, true);
        macro_append(upper ? mods | MOD_LSFT : mods, letter, false);
        macro_last_key_at = timer_read32();
        if (macro->len == MACRO_MAX_KEYS) {
            macro_stop_recording();
            oled_show_message("FULL");
        }
        return;
    }

    uint8_t builtin_mods = 0;
    if (IS_QK_MOD_TAP(keycode)) {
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

    uint8_t mods = get_mods() | get_weak_mods() | get_oneshot_mods();
    // Caps Word adds its Shift after this runs, and Caps Lock is host state
    // that playback can't count on, so store the Shift they give. Caps Word
    // shifts letters and - (to _) when no mod other than Shift or AltGr is
    // held, as in process_caps_word() and caps_word_press_user(); macOS Caps
    // Lock only shifts letters.
    bool letter = keycode >= KC_A && keycode <= KC_Z;
    if ((is_caps_word_on() && (letter || keycode == KC_MINS) && !(mods & ~(MOD_MASK_SHIFT | MOD_BIT(KC_RALT)))) || (letter && host_keyboard_led_state().caps_lock)) {
        mods |= MOD_BIT(KC_LSFT);
    }
    mods = (mods & 0x0F) | (mods >> 4); // right mods count as left
    // The key overrides run after this, and playback's tap_code16() skips
    // them, so store what they send: Shift+Esc is Shift+` (~), Option+' is
    // ` with Option taken off. Other mods held stay, as with the overrides.
    if (keycode == KC_ESC && (mods & MOD_LSFT)) {
        keycode = KC_GRV;
    } else if (keycode == KC_QUOTE && (mods & MOD_LALT)) {
        keycode = KC_GRV;
        mods &= ~MOD_LALT;
    }
    // After the overrides: they only look at the held mods.
    macro_append(mods | builtin_mods, keycode, true);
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

void housekeeping_task_user(void) {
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

// Option+N / Option+U is a dead key on macOS; the letter after it gets the
// accent. Shift (or Caps Word, which never sees this key) only applies to
// the letter, since Option+Shift+N is a different character.
static void tap_mac_accent(uint16_t dead_key, uint8_t letter) {
    uint8_t mods  = get_mods();
    bool    upper = (mods | get_weak_mods()) & MOD_MASK_SHIFT || is_caps_word_on();
    del_mods(MOD_MASK_SHIFT);
    del_weak_mods(MOD_MASK_SHIFT);
    tap_code16(dead_key);
    tap_code16(upper ? S(letter) : letter);
    set_mods(mods);
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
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

    switch (keycode) {
        case MACOS_GLOBE:
            if (record->event.pressed) {
                host_consumer_send(AC_NEXT_KEYBOARD_LAYOUT_SELECT);
            } else {
                host_consumer_send(0);
            }
            return false;
        case ES_NTIL:
        case ES_UDIA:
            if (record->event.pressed) {
                tap_mac_accent(A(keycode == ES_NTIL ? KC_N : KC_U), keycode == ES_NTIL ? KC_N : KC_U);
            }
            return false;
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

// ACTION_TAP_DANCE_DOUBLE sends the second tap with register_code16(), which
// bypasses process_record, so CW_TOGG can't be used there. Toggle Caps Word
// directly instead. One tap: Caps Word, or Caps Lock off if it was on. Two
// taps: Caps Lock.
static bool caps_dance_sent_capslock = false; // so the release matches the press

static void caps_dance_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (host_keyboard_led_state().caps_lock) {
            register_code(KC_CAPS);
            caps_dance_sent_capslock = true;
        } else {
            caps_word_toggle();
            caps_dance_sent_capslock = false;
        }
    } else {
        register_code(KC_CAPS);
        caps_dance_sent_capslock = true;
    }
}

static void caps_dance_reset(tap_dance_state_t *state, void *user_data) {
    if (caps_dance_sent_capslock) {
        wait_ms(100); // macOS drops a Caps Lock press that releases too fast
        unregister_code(KC_CAPS);
    }
}

static void shot_dance_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count >= 2) {
        tap_code16(G(S(KC_3)));
    } else if (state->pressed && !state->interrupted) {
        tap_code16(G(S(KC_5))); // still held when the dance settled
    } else {
        tap_code16(G(S(KC_4)));
    }
}

tap_dance_action_t tap_dance_actions[] = {
    [TD_CAPS] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, caps_dance_finished, caps_dance_reset),
    [TD_SHOT] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, shot_dance_finished, NULL),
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

// Flow Tap would settle Shift/Cmd as taps before Chordal Hold sees the next
// key, which broke fast Shift+/ and Cmd+V. The Alt/Ctrl keys keep it.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    switch (keycode) {
        case LSFT_T(KC_F):
        case RSFT_T(KC_J):
        case LGUI_T(KC_D):
        case RGUI_T(KC_K):
            return 0;
        default:
            return is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode) ? FLOW_TAP_TERM : 0;
    }
}

// Per-modifier terms from user_config. Everything else (the Caps dance, the
// layer taps) keeps TAPPING_TERM.
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LALT_T(KC_A):
        case RALT_T(KC_SCLN):
            return user_config.term[HRM_ALT];
        case LCTL_T(KC_S):
        case RCTL_T(KC_L):
            return user_config.term[HRM_CTRL];
        case LGUI_T(KC_D):
        case RGUI_T(KC_K):
            return user_config.term[HRM_CMD];
        case LSFT_T(KC_F):
        case RSFT_T(KC_J):
            return user_config.term[HRM_SHIFT];
        default:
            return TAPPING_TERM;
    }
}

// Shift/Cmd only. With it on Alt/Ctrl, bigrams rolled across hands settled
// as held ("also" -> "aso").
bool get_permissive_hold(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LSFT_T(KC_F):
        case RSFT_T(KC_J):
        case LGUI_T(KC_D):
        case RGUI_T(KC_K):
            return true;
        default:
            return false;
    }
}

// Shift/Cmd only, so mouse chords (Shift-click, Cmd-click) are instant.
// Ctrl stays out: Ctrl+click is right-click on macOS.
bool get_speculative_hold(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LSFT_T(KC_F):
        case RSFT_T(KC_J):
        case LGUI_T(KC_D):
        case RGUI_T(KC_K):
            return true;
        default:
            return false;
    }
}

// Shift+Esc = ~. Grave Escape turns Cmd+Esc into Cmd+`, which macOS eats, so
// it couldn't cancel Cmd+Tab.
const key_override_t tilde_esc_override = ko_make_basic(MOD_MASK_SHIFT, KC_ESC, S(KC_GRV));

// Option+' = `. No spare key for it.
const key_override_t grave_key_override = ko_make_basic(MOD_MASK_ALT, KC_QUOTE, KC_GRV);

const key_override_t *key_overrides[] = {
    &tilde_esc_override,
    &grave_key_override,
};

// Thumb keys and knob clicks are exempt from the opposite-hands rule, or a
// home row mod plus a same-side thumb (Cmd+Space, Cmd+Enter) settles as a tap.
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L',                     'R', 'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L', 'L', '*',           '*', 'R', 'R', 'R', 'R', 'R', 'R',
                   '*', '*', '*', '*', '*',   '*', '*', '*', '*', '*'
);

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * BASE. Home row mods on A S D F and J K L ;. Lower and Adjust are thumb
 * holds, Upper is held Backspace. Delete is Lower+Esc, backtick is Option+'.
 * The outer left thumbs are macro slots: hold to record (press again to
 * save), double tap to play, with a home row Shift held for the recorded
 * pace. Screenshots on the right thumb next to Adjust: tap area, double tap whole screen, hold the capture panel.
 * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
 * | Esc  |   1  |   2  |   3  |   4  |   5  |                                |   6  |   7  |   8  |   9  |   0  |   -  |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * | Tab  |   Q  |   W  |   E  |   R  |   T  |                                |   Y  |   U  |   I  |   O  |   P  |  \   |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |CW/Caps|A/LAlt|S/LCtl|D/LGui|F/LSft|   G  |-------.                ,-------|   H  |J/RSft|K/RGui|L/RCtl|;/RAlt|  '   |
 * |------+------+------+------+------+------|  Mute |                | Play  |------+------+------+------+------+------|
 * |  [   |   Z  |   X  |   C  |   V  |   B  |-------|                |-------|   N  |   M  |   ,  |   .  |   /  |  ]   |
 * `-----------------------------------------/       /                \      \-----------------------------------------'
 *                       |Macro1|Macro2|Globe |LOWER | Space|    |Enter |Bs/Upp|  =   | Shot |ADJUST|
 *                       `----------------------------------'              '------''---------------------------'
 */
    [_BASE] = LAYOUT(
        KC_ESC,      KC_1,          KC_2,          KC_3,          KC_4,          KC_5,                                          KC_6,          KC_7,          KC_8,          KC_9,          KC_0,            KC_MINUS,
        KC_TAB,      KC_Q,          KC_W,          KC_E,          KC_R,          KC_T,                                          KC_Y,          KC_U,          KC_I,          KC_O,          KC_P,            KC_BSLS,
        TD(TD_CAPS), LALT_T(KC_A),  LCTL_T(KC_S),  LGUI_T(KC_D),  LSFT_T(KC_F),  KC_G,                                          KC_H,          RSFT_T(KC_J),  RGUI_T(KC_K),  RCTL_T(KC_L),  RALT_T(KC_SCLN), KC_QUOTE,
        KC_LBRC,     KC_Z,          KC_X,          KC_C,          KC_V,          KC_B,    KC_MUTE,             KC_MPLY,        KC_N,          KC_M,          KC_COMMA,      KC_DOT,        KC_SLASH,        KC_RBRC,
                                                    MACRO_1,       MACRO_2,      MACOS_GLOBE, MO(_LOWER), KC_SPACE, KC_ENTER, UPP_BSPC, KC_EQUAL, SCREENSHOT, MO(_ADJUST)
    ),

/*
 * LOWER. Arrows with word jumps beside them; line start, line end (Cmd+Left/
 * Right: macOS Home/End only scroll), PgUp, PgDn on the outer column.
 * Backspace sends Option+Backspace, Enter sends Shift+Enter. The right knob
 * jumps by word.
 * ñ on N, ü on U, ¿ on /, ¡ on 1 (Option sequences); Delete on Esc.
 * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
 * | Del  |   ¡  |      |      |      |      |                                |      |      |      |      |      |LnStrt|
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      |      |      |      |      |      |                                | wLeft|   ü  |      |wRight|      |LnEnd |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      |      |      |      |      |      |-------.                ,-------|  Left|  Down|   Up | Right|      | PgUp |
 * |------+------+------+------+------+------|       |                |       |------+------+------+------+------+------|
 * |      |      |      |      |      |      |-------|                |-------|   ñ  |      |      |      |   ¿  | PgDn |
 * `-----------------------------------------/       /                \      \-----------------------------------------'
 *                       |      |      |      |LOWER |      |    |Sft+Enter| wBspc|      |      |      |
 *                       `----------------------------------'              '------''---------------------------'
 */
    [_LOWER] = LAYOUT(
        KC_DEL,   ES_IEXL, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                                     KC_TRNS,    KC_TRNS, KC_TRNS,   KC_TRNS,     KC_TRNS,    G(KC_LEFT),
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                                     A(KC_LEFT), ES_UDIA, KC_TRNS,   A(KC_RIGHT), KC_TRNS,    G(KC_RIGHT),
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                                     KC_LEFT,    KC_DOWN, KC_UP,     KC_RIGHT,    KC_TRNS,    KC_PGUP,
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,          KC_TRNS,           ES_NTIL,    KC_TRNS,    KC_TRNS, KC_TRNS,     ES_IQUE,    KC_PGDN,
                                    KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, S(KC_ENTER),    A(KC_BSPC), KC_TRNS, KC_TRNS, KC_TRNS
    ),

/*
 * UPPER. F1-F5 on the number row, F6-F10 on Q-T, F11/F12 on D/F, all under
 * the left hand since the layer is a right-thumb hold. Left knob zooms,
 * click resets.
 * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
 * |      |  F1  |  F2  |  F3  |  F4  |  F5  |                                |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      |  F6  |  F7  |  F8  |  F9  |  F10 |                                |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      |      |      |  F11 |  F12 |      |-------.                ,-------|      |      |      |      |      |      |
 * |------+------+------+------+------+------| Zoom0 |                |       |------+------+------+------+------+------|
 * |      |      |      |      |      |      |-------|                |-------|      |      |      |      |      |      |
 * `-----------------------------------------/       /                \      \-----------------------------------------'
 *                       |      |      |      |      |      |    |      |UPPER |      |      |      |
 *                       `----------------------------------'    '------''---------------------------'
 */
    [_UPPER] = LAYOUT(
        KC_TRNS,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,                                       KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS,  KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,                                      KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_F11,  KC_F12,  KC_TRNS,                                     KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, G(KC_0),          KC_TRNS,           KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
                                    KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
    ),

/*
 * ADJUST. RGB controls on the number row, Mission Control and Dictation on
 * W/R. Home row mod tapping terms: tap A, S, D or F to pick
 * Alt/Ctrl/Cmd/Shift, then turn the left knob (5 ms a detent); G shows all
 * four, B resets them; the values are kept in EEPROM. Left knob click: Do Not
 * Disturb. Right knob: previous/next track. Dictation (Ctrl+Opt+Cmd+D) and Do
 * Not Disturb (Ctrl+Opt+Cmd+N) are chords that have to be bound in System
 * Settings.
 * ,-----------------------------------------------------.                    ,-----------------------------------------------------.
 * |RGBTog|Mode- |Mode+ | Hue- | Hue+ |      |                                | Sat- | Sat+ | Bri- | Bri+ | Spd- | Spd+ |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      |      |MCtrl |      | Dict |      |                                |      |      |      |      |      |      |
 * |------+------+------+------+------+------|                                |------+------+------+------+------+------|
 * |      | Alt  | Ctrl | Cmd  | Sft  | Show |-------.                ,-------|      |      |      |      |      |      |
 * |------+------+------+------+------+------|  DND  |                |       |------+------+------+------+------+------|
 * |      |      |      |      |      |Reset |-------|                |-------|      |      |      |      |      |      |
 * `-----------------------------------------/       /                \      \-----------------------------------------'
 *                       |      |      |      |      |      |    |      |      |      |      |ADJUST|
 *                       `----------------------------------'              '------''---------------------------'
 */
    [_ADJUST] = LAYOUT(
        RM_TOGG,  RM_PREV, RM_NEXT, RM_HUED,   RM_HUEU,    KC_TRNS,                                     RM_SATD, RM_SATU, RM_VALD,  RM_VALU, RM_SPDD, RM_SPDU,
        KC_TRNS,  KC_TRNS, KC_MCTL, KC_TRNS,   LCAG(KC_D), KC_TRNS,                                     KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS,  HRM_SEL_ALT, HRM_SEL_CTRL, HRM_SEL_CMD, HRM_SEL_SHIFT, HRM_SHOW,                        KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
        KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,   KC_TRNS,    HRM_RESET, LCAG(KC_N),       KC_TRNS,           KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS,
                                    KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,  KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS
    ),
};

#ifdef RGB_MATRIX_ENABLE
// Light the keys that do something on the held layer and blank the rest. On
// Adjust the rest keeps the running effect so you can see what you're
// adjusting. The slave half needs SPLIT_LAYER_STATE_ENABLE for this.
bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer = get_highest_layer(layer_state);
    if (layer == _BASE) {
        return true;
    }
    uint8_t hue;
    switch (layer) {
        case _LOWER:  hue = 128; break; // cyan
        case _UPPER:  hue = 85;  break; // green
        default:      hue = 21;  break; // orange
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

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    // Base: brightness (macOS maps F14/F15 to it) and volume. On the layers
    // the knob sits opposite the hand holding the layer; on Adjust the left
    // knob steps the selected home row mod's tapping term.
    [_BASE]   = { ENCODER_CCW_CW(KC_F14, KC_F15),     ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [_LOWER]  = { ENCODER_CCW_CW(KC_TRNS, KC_TRNS),   ENCODER_CCW_CW(A(KC_LEFT), A(KC_RIGHT)) },
    [_UPPER]  = { ENCODER_CCW_CW(G(KC_MINS), G(KC_EQL)), ENCODER_CCW_CW(KC_TRNS, KC_TRNS) },
    [_ADJUST] = { ENCODER_CCW_CW(HRM_KNOB_DN, HRM_KNOB_UP), ENCODER_CCW_CW(KC_MPRV, KC_MNXT) },
};
#endif
