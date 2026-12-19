// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later

// Keyboard-level hooks (the stock rev1 has none of its own), compiled from the
// keymap's rules.mk.
#include <string.h>
#include "quantum.h"

#ifdef RGBLIGHT_ENABLE
// rgblight's speed setting doesn't change these effects; each one instead
// comes as a few modes that differ only in speed (and swirl in direction).
// On 6 LEDs that read as duplicates, so Mode+/- jumps between effects and
// Speed+/- steps through an effect's variants.
// The tables follow the animations enabled in keyboard.json, in mode order.
static const uint8_t rgb_effect_base[] = {
    RGBLIGHT_MODE_STATIC_LIGHT,
#    ifdef RGBLIGHT_EFFECT_BREATHING
    RGBLIGHT_MODE_BREATHING,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_MOOD
    RGBLIGHT_MODE_RAINBOW_MOOD,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_SWIRL
    RGBLIGHT_MODE_RAINBOW_SWIRL,
#    endif
};
#    define RGB_EFFECT_COUNT ARRAY_SIZE(rgb_effect_base)
static const uint8_t rgb_effect_speeds[] = {
    1,
#    ifdef RGBLIGHT_EFFECT_BREATHING
    4,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_MOOD
    3,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_SWIRL
    3,
#    endif
};
static const uint8_t rgb_effect_step[] = { // swirl alternates direction
    1,
#    ifdef RGBLIGHT_EFFECT_BREATHING
    1,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_MOOD
    1,
#    endif
#    ifdef RGBLIGHT_EFFECT_RAINBOW_SWIRL
    2,
#    endif
};

static uint8_t rgb_effect(uint8_t mode) {
    uint8_t effect = RGB_EFFECT_COUNT - 1;
    while (effect > 0 && mode < rgb_effect_base[effect]) {
        effect--;
    }
    return effect;
}

// 0 is the slowest.
static uint8_t rgb_effect_speed(uint8_t mode) {
    uint8_t effect = rgb_effect(mode);
    return (mode - rgb_effect_base[effect]) / rgb_effect_step[effect];
}

static void step_rgb_effect(int8_t delta) {
    uint8_t mode   = rgblight_get_mode();
    uint8_t effect = (rgb_effect(mode) + RGB_EFFECT_COUNT + delta) % RGB_EFFECT_COUNT;
    uint8_t speed  = MIN(rgb_effect_speed(mode), rgb_effect_speeds[effect] - 1); // keep the speed across effects
    rgblight_mode(rgb_effect_base[effect] + speed * rgb_effect_step[effect]);
}

// The other half ignores colour updates while its LEDs are off, and turning
// them on only syncs the mode. At power-up the USB half is USB-suspended, so
// its first sync says "off" and the colour is dropped; the other half then
// wakes with its own saved colour. Resend the colour on every off-to-on.
extern rgblight_status_t rgblight_status;

void housekeeping_task_kb(void) {
    static bool was_enabled = false;
    bool        enabled     = rgblight_is_enabled();
    if (is_keyboard_master() && enabled && !was_enabled) {
        rgblight_status.change_flags |= RGBLIGHT_STATUS_CHANGE_HSVS;
    }
    was_enabled = enabled;
    housekeeping_task_user();
}

static void step_rgb_speed(int8_t delta) {
    uint8_t mode   = rgblight_get_mode();
    uint8_t effect = rgb_effect(mode);
    int8_t  speed  = rgb_effect_speed(mode) + delta;
    if (speed < 0 || speed >= rgb_effect_speeds[effect]) {
        return;
    }
    uint8_t direction = (mode - rgb_effect_base[effect]) % rgb_effect_step[effect];
    rgblight_mode(rgb_effect_base[effect] + speed * rgb_effect_step[effect] + direction);
}
#endif

#ifdef OLED_ENABLE

#    ifdef RGBLIGHT_ENABLE
#        define RGB_STATUS_DISPLAY_MS 1500

// Label and value of the last RGB change, shown for a moment instead of the
// status screen. No snprintf: on AVR it pulls in ~1.5 KB of vfprintf.
static const char *rgb_status_label = NULL; // in flash
static char        rgb_status_value[6];     // in RAM
static uint32_t    rgb_status_shown_until = 0;
// Bumped per message. oled_write() only touches the cells it draws, so
// render_status() clears the screen when this changes.
static uint8_t rgb_status_version = 0;

// Sat/val/speed stop changing at their limits, so the diff below misses
// those presses. process_record_kb() flags them.
static bool sat_key_pressed   = false;
static bool val_key_pressed   = false;
static bool speed_key_pressed = false;

// "2/3" style.
static const char *rgb_speed_text(uint8_t mode) {
    static char text[4];
    text[0] = '1' + rgb_effect_speed(mode);
    text[1] = '/';
    text[2] = '0' + rgb_effect_speeds[rgb_effect(mode)];
    return text;
}

static void show_rgb_status(const char *label, const char *value) {
    rgb_status_label = label;
    strncpy(rgb_status_value, value, sizeof(rgb_status_value) - 1);
    rgb_status_shown_until = timer_read32() + RGB_STATUS_DISPLAY_MS;
    rgb_status_version++;
}

// Five characters fit across the portrait screen. Order follows
// rgb_effect_base.
static const char *rgb_mode_name(uint8_t mode) {
    static const char *const names[] = {
        "SOLID",
#        ifdef RGBLIGHT_EFFECT_BREATHING
        "BRTHE",
#        endif
#        ifdef RGBLIGHT_EFFECT_RAINBOW_MOOD
        "MOOD",
#        endif
#        ifdef RGBLIGHT_EFFECT_RAINBOW_SWIRL
        "SWIRL",
#        endif
    };
    return names[rgb_effect(mode)];
}

// Show whichever RGB setting changed last, briefly.
static void poll_rgb_status(void) {
    static bool    initialized  = false;
    static bool    last_enabled = true;
    static uint8_t last_hue     = 0;
    static uint8_t last_sat     = 0;
    static uint8_t last_val     = 0;
    static uint8_t last_mode    = 0;

    bool    enabled = rgblight_is_enabled();
    uint8_t hue     = rgblight_get_hue();
    uint8_t sat     = rgblight_get_sat();
    uint8_t val     = rgblight_get_val();
    uint8_t mode    = rgblight_get_mode();

    // The first call only seeds the baseline, or boot flashes a bogus message.
    if (!initialized) {
        initialized = true;
    } else if (enabled != last_enabled) {
        show_rgb_status(PSTR("RGB"), enabled ? "ON" : "OFF");
    } else if (mode != last_mode && rgb_effect(mode) != rgb_effect(last_mode)) {
        show_rgb_status(PSTR("MODE"), rgb_mode_name(mode));
    } else if (mode != last_mode || speed_key_pressed) {
        show_rgb_status(PSTR("SPEED"), rgb_speed_text(mode));
    } else if (hue != last_hue) {
        show_rgb_status(PSTR("HUE"), get_u8_str(hue, ' '));
    } else if (sat != last_sat || sat_key_pressed) {
        show_rgb_status(PSTR("SAT"), get_u8_str(sat, ' '));
    } else if (val != last_val || val_key_pressed) {
        show_rgb_status(PSTR("BRI"), get_u8_str(val, ' '));
    }

    last_enabled      = enabled;
    last_hue          = hue;
    last_sat          = sat;
    last_val          = val;
    last_mode         = mode;
    sat_key_pressed   = false;
    val_key_pressed   = false;
    speed_key_pressed = false;
}

// False once the message has expired.
static bool rgb_status_active(void) {
    poll_rgb_status();
    return !timer_expired32(timer_read32(), rgb_status_shown_until);
}

#    endif

// Last 20 typed characters, bottom of the master OLED. Only keys with an
// obvious single character are logged. Cleared after 30 s idle so a
// password doesn't linger.
#    define KEYLOG_LEN 20 // 4 rows of 5
#    define KEYLOG_CLEAR_MS 30000
static char     keylog[KEYLOG_LEN + 1];
static uint32_t keylog_written_at = 0;

static char keycode_to_char(uint16_t keycode) {
    if (keycode >= KC_A && keycode <= KC_Z) {
        return 'a' + (keycode - KC_A);
    }
    if (keycode >= KC_1 && keycode <= KC_9) {
        return '1' + (keycode - KC_1);
    }
    switch (keycode) {
        case KC_0:
            return '0';
        case KC_SPACE:
            return ' ';
        case KC_MINUS:
            return '-';
        case KC_EQUAL:
            return '=';
        case KC_LBRC:
            return '[';
        case KC_RBRC:
            return ']';
        case KC_BSLS:
            return '\\';
        case KC_SCLN:
            return ';';
        case KC_QUOTE:
            return '\'';
        case KC_COMMA:
            return ',';
        case KC_DOT:
            return '.';
        case KC_SLASH:
            return '/';
        default:
            return 0;
    }
}

static void clear_keylog(void) {
    memset(keylog, ' ', KEYLOG_LEN);
    keylog[KEYLOG_LEN] = '\0';
}

static void update_keylog(uint16_t keycode, const keyrecord_t *record) {
    // Mod-tap and layer-tap keycodes arrive raw. Log the tap keycode, and
    // only when it was a tap.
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
    }

    char c = keycode_to_char(keycode);
    if (c == 0) {
        return;
    }
    memmove(keylog, keylog + 1, KEYLOG_LEN - 1);
    keylog[KEYLOG_LEN - 1] = c;
    keylog_written_at      = timer_read32();
}

void keyboard_post_init_kb(void) {
    clear_keylog();
    keyboard_post_init_user();
}

void post_process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        update_keylog(keycode, record);
    }
    post_process_record_user(keycode, record);
}

// The master OLED is portrait, 5 columns x 16 rows of 8 px; the Sofle's
// Miryoku status screen, laid out on those rows so most of it is plain text:
//   rows 0-3   Miryoku's seal on Base, or the held layer's icon (pixels 0-29)
//   rows 5-6   Cmd/Alt icons, rows 7-8 Ctrl/Shift, rows 9-10 Caps Lock/Caps
//              Word (icon ink 14 px, so the pairs are 2 px apart)
//   rows 12-15 the keylog, 20 characters
// Rows 4 and 11 stay blank: 10 px gaps around the icons. Icon glyphs are at
// 0x80+ in lib/glcdfont.c, from splitkb/aurora/sofle_v2; the seal is
// miryoku-roa-32.png from the Miryoku repository.

// One 8 px row of raw pixels, bit 0 at the top. The portrait buffer is 32
// columns wide, one byte per 8 vertical pixels.
static void write_raw_column(uint8_t row, uint8_t x, uint8_t bits) {
    oled_write_raw_byte(bits, row * 32 + x);
}

// Layer icons drawn like the seal: a 15x15 grid of 2 px cells, the border
// and an 11x11 drawing lit (cells 2-12). One row per entry, the leftmost
// cell in bit 10. Same drawings as the Sofle's (keyboards/sofle_choc/keymaps/miryoku/miryoku_kb.c);
// the order follows enum layers in keymap.c, from layer 1.
#    define ICON_CELLS 11
static const uint16_t PROGMEM layer_icons[][ICON_CELLS] = {
    { // Nav: four arrows
        0b00000100000, // .....#.....
        0b00001110000, // ....###....
        0b00010101000, // ...#.#.#...
        0b00000100000, // .....#.....
        0b01000100010, // .#...#...#.
        0b11111111111, // ###########
        0b01000100010, // .#...#...#.
        0b00000100000, // .....#.....
        0b00010101000, // ...#.#.#...
        0b00001110000, // ....###....
        0b00000100000, // .....#.....
    },
    { // Num: 1 2 3 over 4 5 6
        0b01001110111, // .#..###.###
        0b11000010001, // ##....#...#
        0b01001110111, // .#..###.###
        0b01001000001, // .#..#.....#
        0b11101110111, // ###.###.###
        0b00000000000, // ...........
        0b10101110111, // #.#.###.###
        0b10101000100, // #.#.#...#..
        0b11101110111, // ###.###.###
        0b00100010101, // ..#...#.#.#
        0b00101110111, // ..#.###.###
    },
    { // Media: play/pause
        0b10000000101, // #.......#.#
        0b11000000101, // ##......#.#
        0b11100000101, // ###.....#.#
        0b11110000101, // ####....#.#
        0b11111000101, // #####...#.#
        0b11111100101, // ######..#.#
        0b11111000101, // #####...#.#
        0b11110000101, // ####....#.#
        0b11100000101, // ###.....#.#
        0b11000000101, // ##......#.#
        0b10000000101, // #.......#.#
    },
    { // Sym: { * } over + ! %
        0b01101010110, // .##.#.#.##.
        0b01000100010, // .#...#...#.
        0b11001110011, // ##..###..##
        0b01000100010, // .#...#...#.
        0b01101010110, // .##.#.#.##.
        0b00000000000, // ...........
        0b00000100101, // .....#..#.#
        0b01000100001, // .#...#....#
        0b11100100010, // ###..#...#.
        0b01000000010, // .#.......#.
        0b00000100101, // .....#..#.#
    },
    { // Fun: F1 over F2
        0b00111001000, // ..###..#...
        0b00100011000, // ..#...##...
        0b00110001000, // ..##...#...
        0b00100001000, // ..#....#...
        0b00100011100, // ..#...###..
        0b00000000000, // ...........
        0b00111011100, // ..###.###..
        0b00100000100, // ..#.....#..
        0b00110011100, // ..##..###..
        0b00100010000, // ..#...#....
        0b00100011100, // ..#...###..
    },
    { // Mouse: a mouse
        0b00011111000, // ...#####...
        0b00100100100, // ..#..#..#..
        0b01000100010, // .#...#...#.
        0b01000100010, // .#...#...#.
        0b01111111110, // .#########.
        0b01000000010, // .#.......#.
        0b01000000010, // .#.......#.
        0b01000000010, // .#.......#.
        0b01000000010, // .#.......#.
        0b00100000100, // ..#.....#..
        0b00011111000, // ...#####...
    },
};

static bool icon_pixel(uint8_t icon, uint8_t x, uint8_t y) {
    if (x >= 30 || y >= 30) {
        return false;
    }
    if (x < 2 || x >= 28 || y < 2 || y >= 28) {
        return true; // border
    }
    if (x < 4 || x >= 26 || y < 4 || y >= 26) {
        return false; // margin
    }
    return pgm_read_word(&layer_icons[icon][(y - 4) / 2]) & (1 << (ICON_CELLS - 1 - (x - 4) / 2));
}

static void render_layer(uint8_t layer) {
    static const char PROGMEM base_logo[] = {0x80, 0x81, 0x82, 0x83, 0x84, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0x94, 0x95, 0x96, 0x97, 0x98, 0};
    if (layer == 0 || layer > ARRAY_SIZE(layer_icons)) {
        oled_set_cursor(0, 0);
        oled_write_P(base_logo, false);
        return;
    }
    for (uint8_t row = 0; row < 4; row++) {
        for (uint8_t x = 0; x < 30; x++) {
            uint8_t bits = 0;
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (icon_pixel(layer - 1, x, row * 8 + bit)) {
                    bits |= 1 << bit;
                }
            }
            write_raw_column(row, x, bits);
        }
    }
}

// Fillers between two icons so the pair reads as one shape. Rows 1 and 2.
static const char PROGMEM filler_off_off[] = {0xc5, 0xc6};
static const char PROGMEM filler_on_off[]  = {0xc7, 0xc8};
static const char PROGMEM filler_off_on[]  = {0xc9, 0xca};
static const char PROGMEM filler_on_on[]   = {0xcb, 0xcc};

static const char *icon_filler(bool left_on, bool right_on) {
    return left_on && right_on ? filler_on_on : left_on ? filler_on_off : right_on ? filler_off_on : filler_off_off;
}

// Two 2x2 icons with a filler between them. Each icon is four glyphs: top
// left, top right, bottom left, bottom right. The GUI icon means Cmd/Super.
static void render_icon_pair(const char *left, const char *right, bool left_on, bool right_on) {
    const char *filler = icon_filler(left_on, right_on);
    for (uint8_t row = 0; row < 2; row++) {
        oled_write_char(pgm_read_byte(left + row * 2), false);
        oled_write_char(pgm_read_byte(left + row * 2 + 1), false);
        oled_write_char(pgm_read_byte(filler + row), false);
        oled_write_char(pgm_read_byte(right + row * 2), false);
        oled_write_char(pgm_read_byte(right + row * 2 + 1), false);
    }
}

// `modifiers` is get_mods() | get_speculative_mods().
static void render_mod_icons(uint8_t modifiers) {
    static const char PROGMEM gui_off[]   = {0x85, 0x86, 0xa5, 0xa6};
    static const char PROGMEM gui_on[]    = {0x8d, 0x8e, 0xad, 0xae};
    static const char PROGMEM alt_off[]   = {0x87, 0x88, 0xa7, 0xa8};
    static const char PROGMEM alt_on[]    = {0x8f, 0x90, 0xaf, 0xb0};
    static const char PROGMEM ctrl_off[]  = {0x89, 0x8a, 0xa9, 0xaa};
    static const char PROGMEM ctrl_on[]   = {0x91, 0x92, 0xb1, 0xb2};
    static const char PROGMEM shift_off[] = {0x8b, 0x8c, 0xab, 0xac};
    static const char PROGMEM shift_on[]  = {0xcd, 0xce, 0xcf, 0xd0};

    bool gui   = modifiers & MOD_MASK_GUI;
    bool alt   = modifiers & MOD_MASK_ALT;
    bool ctrl  = modifiers & MOD_MASK_CTRL;
    bool shift = modifiers & MOD_MASK_SHIFT;

    render_icon_pair(gui ? gui_on : gui_off, alt ? alt_on : alt_off, gui, alt);
    render_icon_pair(ctrl ? ctrl_on : ctrl_off, shift ? shift_on : shift_off, ctrl, shift);
}

// Caps Lock (an arrow over a bar) and Caps Word (AB over an underline), in
// the shapes of the Ctrl and Shift icons so the pair matches the modifier
// pairs; lit when on. 12x16 each, two 8 px rows.
static const uint8_t PROGMEM icon_caps_off[2][12] = {
    {0x00, 0xfc, 0x02, 0x41, 0x61, 0xd1, 0x09, 0x05, 0x09, 0xd1, 0x61, 0x41},
    {0x00, 0x0f, 0x10, 0x20, 0x20, 0x25, 0x25, 0x25, 0x25, 0x25, 0x20, 0x20},
};
static const uint8_t PROGMEM icon_caps_on[2][12] = {
    {0x00, 0xfc, 0xfe, 0xbf, 0x9f, 0x2f, 0xf7, 0xfb, 0xf7, 0x2f, 0x9f, 0xbf},
    {0x00, 0x0f, 0x1f, 0x3f, 0x3f, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3f, 0x3f},
};
static const uint8_t PROGMEM icon_word_off[2][12] = {
    {0x01, 0xf1, 0x29, 0xf1, 0x01, 0x01, 0xf9, 0xa9, 0x51, 0x02, 0xfc, 0x00},
    {0x20, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x20, 0x10, 0x0f, 0x00},
};
static const uint8_t PROGMEM icon_word_on[2][12] = {
    {0xff, 0x0f, 0xd7, 0x0f, 0xff, 0xff, 0x07, 0x57, 0xaf, 0xfe, 0xfc, 0x00},
    {0x3f, 0x3d, 0x3d, 0x3d, 0x3d, 0x3d, 0x3d, 0x3d, 0x3f, 0x1f, 0x0f, 0x00},
};

static void write_caps_icon(uint8_t x, const uint8_t bmp[2][12]) {
    for (uint8_t half = 0; half < 2; half++) {
        for (uint8_t col = 0; col < 12; col++) {
            write_raw_column(9 + half, x + col, pgm_read_byte(&bmp[half][col]));
        }
    }
}

static void render_caps_icons(bool caps, bool word) {
    const char *filler = icon_filler(caps, word);
    write_caps_icon(0, caps ? icon_caps_on : icon_caps_off);
    oled_set_cursor(2, 9);
    oled_write_char(pgm_read_byte(filler), false);
    oled_set_cursor(2, 10);
    oled_write_char(pgm_read_byte(filler + 1), false);
    write_caps_icon(18, word ? icon_word_on : icon_word_off);
}

static void render_status(void) {
#    ifdef RGBLIGHT_ENABLE
    // oled_write() leaves cells it doesn't draw alone, so clear when
    // switching between the RGB message and the status screen, and when the
    // message changes.
    static bool    last_was_rgb_message = false;
    static uint8_t drawn_rgb_version    = 0;
    bool           is_rgb_message       = rgb_status_active();
    if (is_rgb_message != last_was_rgb_message || (is_rgb_message && drawn_rgb_version != rgb_status_version)) {
        oled_clear();
        last_was_rgb_message = is_rgb_message;
        drawn_rgb_version    = rgb_status_version;
    }
    if (is_rgb_message) {
        oled_set_cursor(0, 0);
        oled_write_P(rgb_status_label, false);
        oled_set_cursor(0, 1);
        oled_write(rgb_status_value, false);
        return;
    }
#    endif

    render_layer(get_highest_layer(layer_state));

    oled_set_cursor(0, 5);
    render_mod_icons(get_mods() | get_speculative_mods());

    render_caps_icons(host_keyboard_led_state().caps_lock, is_caps_word_on());

    if (timer_elapsed32(keylog_written_at) > KEYLOG_CLEAR_MS) {
        clear_keylog();
    }
    oled_set_cursor(0, 12);
    oled_write(keylog, false);
}

// The other half shows the stock Lily58 logo: the stock firmware draws it
// with glyphs 0x80-0x94, 0xa0-0xb4 and 0xc0-0xd4 of
// keyboards/lily58/lib/glcdfont_lily.c on rows 0-2; this font uses those
// slots for the status icons, so here it's the same pixels as a raw bitmap.
static void render_lily58_logo(void) {
    static const char PROGMEM lily58_logo[3][126] = {
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xe0, 0x70, 0x18, 0x0c, 0x18, 0x30, 0xe0, 0x80, 0x00, 0x00, 0x10, 0xf8, 0x90, 0x10, 0x30, 0x78, 0x30, 0x10, 0xb8, 0xfc, 0x38, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0xfc, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x9c, 0x1c, 0x00, 0x00, 0x00, 0x00, 0xf8, 0xfc, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0xfc, 0xf8, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xe0, 0xf8, 0x7c, 0x1c, 0x00, 0x00, 0x00, 0xf0, 0xfc, 0xfc, 0xfc, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0xf0, 0xf8, 0x38, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x3c, 0xf8, 0xf0, 0xe0, 0x00},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0xbc, 0xe0, 0x81, 0x81, 0x81, 0x83, 0x83, 0x82, 0x87, 0x0c, 0x18, 0x30, 0x60, 0xc0, 0x00, 0x00, 0x1f, 0xfe, 0x90, 0xb9, 0xff, 0xbb, 0x91, 0x98, 0x3c, 0x18, 0x11, 0x13, 0x3f, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x0f, 0x7f, 0xf8, 0xe0, 0x80, 0xf0, 0xfc, 0x3f, 0x0f, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x3f, 0x1c, 0x1c, 0x1c, 0x1c, 0x1c, 0x3c, 0x78, 0xf8, 0xf0, 0xe0, 0x80, 0x00, 0x00, 0x00, 0x00, 0xc3, 0xe7, 0xff, 0x7e, 0x3c, 0x38, 0x78, 0x78, 0x70, 0x70, 0xf8, 0xff, 0xdf, 0x87, 0x00},
        {0x18, 0x3c, 0x24, 0x66, 0x63, 0x41, 0xc1, 0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x81, 0xc1, 0x41, 0x62, 0x38, 0x6c, 0x4c, 0xc6, 0x81, 0x81, 0x80, 0x80, 0x80, 0x80, 0x80, 0x81, 0xc1, 0x43, 0x62, 0x36, 0x1c, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x80, 0x00, 0x00, 0x00, 0x7f, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x00, 0x7f, 0xff, 0xff, 0xc0, 0x80, 0x00, 0x00, 0x00, 0xe0, 0xe0, 0xc0, 0xc0, 0xc0, 0xe0, 0xf9, 0x7f, 0x1f, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0xf0, 0xe0, 0xe0, 0xc0, 0xc0, 0xc0, 0xc0, 0xe0, 0xf0, 0xf8, 0x7f, 0x3f, 0x0f, 0x00, 0x00, 0x00, 0x0f, 0x3f, 0x7f, 0xf9, 0xe0, 0xe0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xe0, 0xf9, 0x7f, 0x3f, 0x1f},
    };
    for (uint8_t row = 0; row < 3; row++) {
        oled_set_cursor(0, row);
        oled_write_raw_P(lily58_logo[row], sizeof(lily58_logo[row]));
    }
}

oled_rotation_t oled_init_kb(oled_rotation_t rotation) {
    if (is_keyboard_master()) {
        return OLED_ROTATION_270; // portrait status screen
    }
    return OLED_ROTATION_180;
}

bool oled_task_kb(void) {
    if (!oled_task_user()) {
        return false;
    }
    if (is_keyboard_master()) {
        render_status();
    } else {
        render_lily58_logo();
    }
    return false;
}

#endif

// Runs before rgblight's own key handling, so the effect keys can be taken
// over here.
bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (!process_record_user(keycode, record)) {
        return false;
    }
#ifdef RGBLIGHT_ENABLE
    bool pressed = record->event.pressed;
#    ifdef OLED_ENABLE
    // rgblight consumes UG_* keys, so post_process_record_kb() never sees
    // them. Flag the ones the OLED message can't detect at their limits.
    if (pressed) {
        switch (keycode) {
            case UG_SATU:
            case UG_SATD:
                sat_key_pressed = true;
                break;
            case UG_VALU:
            case UG_VALD:
                val_key_pressed = true;
                break;
            case UG_SPDU:
            case UG_SPDD:
                speed_key_pressed = true;
                break;
        }
    }
#    endif
    switch (keycode) {
        case UG_NEXT:
        case UG_PREV:
            if (pressed) {
                step_rgb_effect(keycode == UG_NEXT ? 1 : -1);
            }
            return false;
        case UG_SPDU:
        case UG_SPDD:
            if (pressed) {
                step_rgb_speed(keycode == UG_SPDU ? 1 : -1);
            }
            return false;
    }
#endif
    return true;
}
