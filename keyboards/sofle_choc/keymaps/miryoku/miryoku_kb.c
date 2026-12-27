/* Copyright 2022 Brian Low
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

// Keyboard-level code for the Miryoku keymap (the stock sofle_choc.c only
// draws a logo): both OLEDs, the messages, keylog, sleep and the stuck-USB
// recovery. Compiled from the keymap's rules.mk.
#include <string.h>
#include <hal.h>
#include "usb_util.h"
#include "miryoku_kb.h"
#include "os_keys.h"
#include "lib/bongocat.h"

#ifdef OLED_ENABLE

// A short message that replaces the status screen on the master OLED for a
// moment, or until dismissed for a sticky one. RGB changes use it, and so
// does the keymap (see miryoku_kb.h).
#define OLED_MESSAGE_BUF_LEN 48
#define OLED_MESSAGE_DISPLAY_MS 1500
#define OLED_MODE_NAME_DISPLAY_MS 3000 // long names take a moment to read

static char     oled_message[OLED_MESSAGE_BUF_LEN] = "";
static uint32_t oled_message_shown_until = 0;
// Bumped per message. oled_write() only touches the cells it draws, so
// render_status() clears the screen when this changes.
static uint8_t oled_message_version = 0;
static bool    oled_message_sticky  = false;
// The logo above the message: -1 none, or OS_LOGO_*, see oled_show_os().
static int8_t oled_message_logo = -1;

// Any new message, sticky or not, replaces the current one.
// The tapping-term panel (oled_show_terms()), drawn instead of the status
// screen for a moment. A message ends it and it ends a message.
#define OLED_TERMS_DISPLAY_MS 3000
static uint16_t    terms_shown[4];
static int8_t      terms_selected;
static const char *terms_hint;
static uint32_t    terms_shown_until = 0;
static bool        terms_active      = false;

static void oled_message_posted(void) {
    terms_active             = false;
    oled_message_sticky      = false;
    oled_message_logo        = -1;
    oled_message_shown_until = timer_read32() + OLED_MESSAGE_DISPLAY_MS;
    oled_message_version++;
}

void oled_show_message(const char *text) {
    snprintf(oled_message, sizeof(oled_message), "%s", text);
    oled_message_posted();
}

void oled_show_message_sticky(const char *text) {
    oled_show_message(text);
    oled_message_sticky = true;
}

void oled_dismiss_message(void) {
    oled_message_sticky      = false;
    oled_message_shown_until = timer_read32();
}

void oled_show_terms(const uint16_t terms[4], int8_t selected, const char *hint) {
    memcpy(terms_shown, terms, sizeof(terms_shown));
    terms_selected           = selected;
    terms_hint               = hint;
    terms_active             = true;
    terms_shown_until        = timer_read32() + OLED_TERMS_DISPLAY_MS;
    oled_message_sticky      = false;
    oled_message_shown_until = timer_read32(); // ends a message on screen
}

static void oled_show_text(const char *label, const char *text) {
    snprintf(oled_message, sizeof(oled_message), "%s\n%s", label, text);
    oled_message_posted();
}

void oled_show_value(const char *label, uint16_t value) {
    snprintf(oled_message, sizeof(oled_message), "%s\n%u", label, value);
    oled_message_posted();
}

#ifdef RGB_MATRIX_ENABLE
// Hue/sat/val/speed stop changing at their limits (hue in rgb_key_no_wrap()
// in keymap.c), so the diff below misses
// those presses. process_record_kb() flags them.
static bool hue_key_pressed   = false;
static bool sat_key_pressed   = false;
static bool val_key_pressed   = false;
static bool speed_key_pressed = false;

// Show whichever RGB setting changed last, briefly, whether by key or knob.
static void poll_rgb_status(void) {
    static bool     initialized  = false;
    static bool     last_enabled = true;
    static uint8_t  last_mode    = 0;
    static uint8_t  last_hue     = 0;
    static uint8_t  last_sat     = 0;
    static uint8_t  last_val     = 0;
    static uint8_t  last_speed   = 0;

    bool    enabled = rgb_matrix_is_enabled();
    uint8_t mode    = rgb_matrix_get_mode();
    uint8_t hue     = rgb_matrix_get_hue();
    uint8_t sat     = rgb_matrix_get_sat();
    uint8_t val     = rgb_matrix_get_val();
    uint8_t speed   = rgb_matrix_get_speed();

    // The first call only seeds the baseline, or boot flashes a bogus message.
    if (!initialized) {
        initialized = true;
    } else if (enabled != last_enabled) {
        oled_show_text("RGB", enabled ? "ON" : "OFF");
    } else if (mode != last_mode) {
        // REACT under the name marks the effects that only show something
        // when you type: the reactive ones, the splashes and the heatmap.
        const char *name  = rgb_matrix_get_mode_name(mode);
        bool        react = strstr(name, "REACTIVE") || strstr(name, "SPLASH") || strcmp(name, "TYPING_HEATMAP") == 0;
        snprintf(oled_message, sizeof(oled_message), "RGB MODE\n%s%s", name, react ? "\n\nREACT" : "");
        oled_message_posted();
        oled_message_shown_until = timer_read32() + OLED_MODE_NAME_DISPLAY_MS;
    } else if (hue != last_hue || hue_key_pressed) {
        oled_show_value("RGB HUE", hue);
    } else if (sat != last_sat || sat_key_pressed) {
        oled_show_value("RGB SAT", sat);
    } else if (val != last_val || val_key_pressed) {
        oled_show_value("RGB BRI", val);
    } else if (speed != last_speed || speed_key_pressed) {
        oled_show_value("RGB SPEED", speed);
    }

    last_enabled      = enabled;
    last_mode         = mode;
    last_hue          = hue;
    last_sat          = sat;
    last_val          = val;
    last_speed        = speed;
    hue_key_pressed   = false;
    sat_key_pressed   = false;
    val_key_pressed   = false;
    speed_key_pressed = false;
}

#endif

// NULL once the message has expired.
static const char *oled_message_current(void) {
#ifdef RGB_MATRIX_ENABLE
    poll_rgb_status();
#endif
    if (!oled_message_sticky && timer_expired32(timer_read32(), oled_message_shown_until)) {
        return NULL;
    }
    return oled_message;
}

// Last 20 typed characters, bottom of the master OLED. Only keys with an
// obvious single character are logged. Cleared after 30 s idle so a
// password doesn't linger.
#define KEYLOG_LEN 20
#define KEYLOG_CLEAR_MS 30000
static char     keylog[KEYLOG_LEN + 1];
static uint32_t keylog_written_at = 0;
static bool     keylog_paused     = false;

void oled_keylog_pause(bool paused) {
    keylog_paused = paused;
}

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

static void update_keylog(uint16_t keycode, const keyrecord_t *record) {
    static bool initialized = false;
    if (!initialized) {
        memset(keylog, ' ', KEYLOG_LEN);
        keylog[KEYLOG_LEN] = '\0';
        initialized         = true;
    }
    if (keylog_paused) {
        return;
    }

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

// process_rgb_matrix() consumes RM_* keys, so post_process_record_kb()
// never sees them.
bool process_record_kb(uint16_t keycode, keyrecord_t *record) {
#ifdef RGB_MATRIX_ENABLE
    if (record->event.pressed) {
        switch (keycode) {
            case RM_HUEU:
            case RM_HUED:
                hue_key_pressed = true;
                break;
            case RM_SATU:
            case RM_SATD:
                sat_key_pressed = true;
                break;
            case RM_VALU:
            case RM_VALD:
                val_key_pressed = true;
                break;
            case RM_SPDU:
            case RM_SPDD:
                speed_key_pressed = true;
                break;
        }
    }
#endif
    return process_record_user(keycode, record);
}

void post_process_record_kb(uint16_t keycode, keyrecord_t *record) {
    if (record->event.pressed) {
        update_keylog(keycode, record);
    }
    post_process_record_user(keycode, record);
}

// The master OLED is portrait, 5 columns x 16 rows of 8 px, with the Lily58's
// Miryoku status screen (keyboards/lily58/keymaps/miryoku/miryoku_kb.c, the
// same drawings), laid out on those rows so most of it is plain text:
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
// cell in bit 10. The same drawings as the Lily58's.
#    define ICON_CELLS 11
static const uint16_t PROGMEM layer_icons[OLED_LAYER_ICON_COUNT][ICON_CELLS] = {
    [OLED_LAYER_ICON_NAV] = { // four arrows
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
    [OLED_LAYER_ICON_MOUSE] = { // a mouse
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
    [OLED_LAYER_ICON_MEDIA] = { // play/pause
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
    [OLED_LAYER_ICON_NUM] = { // 1 2 3 over 4 5 6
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
    [OLED_LAYER_ICON_SYM] = { // { * } over + ! %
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
    [OLED_LAYER_ICON_FUN] = { // F1 over F2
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
};

// Weak: the keymap maps its layers to icons.
__attribute__((weak)) oled_layer_icon_t oled_layer_icon_user(uint8_t layer) {
    return OLED_LAYER_ICON_LOGO;
}

static bool icon_pixel(oled_layer_icon_t icon, uint8_t x, uint8_t y) {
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

// Miryoku's seal on Base (glyphs 0x80-0x84, 0xa0-0xa4, 0xc0-0xc4, 0x94-0x98
// of lib/glcdfont.c), or the held layer's icon, on rows 0-3.
static void render_layer(uint8_t layer) {
    static const char PROGMEM base_logo[] = {0x80, 0x81, 0x82, 0x83, 0x84, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0x94, 0x95, 0x96, 0x97, 0x98, 0};
    oled_layer_icon_t icon = oled_layer_icon_user(layer);
    if (icon == OLED_LAYER_ICON_LOGO || icon >= OLED_LAYER_ICON_COUNT) {
        oled_set_cursor(0, 0);
        oled_write_P(base_logo, false);
        return;
    }
    for (uint8_t row = 0; row < 4; row++) {
        for (uint8_t x = 0; x < 30; x++) {
            uint8_t bits = 0;
            for (uint8_t bit = 0; bit < 8; bit++) {
                if (icon_pixel(icon, x, row * 8 + bit)) {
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

// `modifiers` is get_mods() | get_oneshot_mods() | get_speculative_mods().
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

// A message (RGB change, tapping term, macro state) replaces the status
// screen while it lasts.
// The tapping-term panel, the whole portrait screen (5 columns x 16 rows):
//   row 0      TERMS, lit
//   rows 2-13  Option, Ctrl, Cmd, Shift (home row order from the pinky; on a
//              PC Super, Alt, Ctrl, Shift), 3 rows each: the name, the value
//              in ms, and a 5 px gauge from 50 to 350 ms; the picked one is
//              lit (name and value inverted)
//   rows 14-15 a hint (5 characters a row), or blank
#define TERMS_MIN 50
#define TERMS_MAX 350
static void render_terms(void) {
    static const char PROGMEM names[2][4][6] = {
        {" OPT ", "CTRL ", " CMD ", "SHIFT"}, // Mac
        {"SUPER", " ALT ", "CTRL ", "SHIFT"}, // PC
    };
    oled_set_cursor(0, 0);
    oled_write_P(PSTR("TERMS"), true);
    for (uint8_t mod = 0; mod < 4; mod++) {
        uint8_t row = 2 + mod * 3;
        bool    on  = terms_selected == mod;
        oled_set_cursor(0, row);
        oled_write_P(names[os_is_pc()][mod], on);
        char value[6];
        snprintf(value, sizeof(value), "%3ums", terms_shown[mod]);
        oled_set_cursor(0, row + 1);
        oled_write(value, on);
        // The gauge: the full 30 px width at the top of the next row, a
        // frame with the filled part solid.
        uint16_t v      = terms_shown[mod] < TERMS_MIN ? TERMS_MIN : terms_shown[mod] > TERMS_MAX ? TERMS_MAX : terms_shown[mod];
        uint8_t  filled = (uint32_t)(v - TERMS_MIN) * 28 / (TERMS_MAX - TERMS_MIN);
        for (uint8_t x = 0; x < 30; x++) {
            uint8_t bits = x == 0 || x == 29 || x - 1 < filled ? 0x3e : 0x22;
            write_raw_column(row + 2, x, bits);
        }
    }
    char hint[11] = "          ";
    if (terms_hint) {
        memcpy(hint, terms_hint, strnlen(terms_hint, 10));
    }
    oled_set_cursor(0, 14);
    oled_write(hint, false);
}

// The computer's logo, for oled_show_os(): 30x36 px, the leftmost pixel in bit
// 29. The apple is Font Awesome's (CC BY 4.0).
#    define OS_LOGO_WIDTH 30
#    define OS_LOGO_HEIGHT 36
enum { OS_LOGO_MAC, OS_LOGO_LINUX };
static const uint32_t PROGMEM os_logos[][OS_LOGO_HEIGHT] = {
    [OS_LOGO_MAC] = {
        0b000000000000000000001100000000, // ....................##........
        0b000000000000000000011100000000, // ...................###........
        0b000000000000000001111100000000, // .................#####........
        0b000000000000000011111100000000, // ................######........
        0b000000000000000011111000000000, // ................#####.........
        0b000000000000000111111000000000, // ...............######.........
        0b000000000000000111110000000000, // ...............#####..........
        0b000000000000000111100000000000, // ...............####...........
        0b000000000000000100000000000000, // ...............#..............
        0b000000111111100000111111110000, // ......#######.....########....
        0b000011111111111111111111111000, // ....#######################...
        0b000111111111111111111111111100, // ...#########################..
        0b001111111111111111111111111110, // ..###########################.
        0b011111111111111111111111111000, // .##########################...
        0b011111111111111111111111110000, // .#########################....
        0b011111111111111111111111110000, // .#########################....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111100000, // #########################.....
        0b111111111111111111111111110000, // ##########################....
        0b111111111111111111111111110000, // ##########################....
        0b011111111111111111111111111000, // .##########################...
        0b011111111111111111111111111100, // .###########################..
        0b011111111111111111111111111111, // .#############################
        0b001111111111111111111111111111, // ..############################
        0b001111111111111111111111111110, // ..###########################.
        0b000111111111111111111111111110, // ...##########################.
        0b000111111111111111111111111100, // ...#########################..
        0b000011111111111111111111111000, // ....#######################...
        0b000001111111111111111111111000, // .....######################...
        0b000001111111111111111111110000, // .....#####################....
        0b000000111111111111111111100000, // ......###################.....
        0b000000001111000000011111000000, // ........####.......#####......
    },
    [OS_LOGO_LINUX] = { // a terminal window; the user didn't like Tux at this size
        0b000000000000000000000000000000, // ..............................
        0b000000000000000000000000000000, // ..............................
        0b000000000000000000000000000000, // ..............................
        0b001111111111111111111111111100, // ..##########################..
        0b011111111111111111111111111110, // .############################.
        0b111111111111111111111111111111, // ##############################
        0b111001100110011111111111111111, // ###..##..##..#################
        0b111001100110011111111111111111, // ###..##..##..#################
        0b111111111111111111111111111111, // ##############################
        0b111111111111111111111111111111, // ##############################
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110001110000000000000000000011, // ##...###....................##
        0b110000111000000000000000000011, // ##....###...................##
        0b110000011100000000000000000011, // ##.....###..................##
        0b110000001110000000000000000011, // ##......###.................##
        0b110000000111000000000000000011, // ##.......###................##
        0b110000000011100000000000000011, // ##........###...............##
        0b110000000011100000000000000011, // ##........###...............##
        0b110000000111000000000000000011, // ##.......###................##
        0b110000001110000000000000000011, // ##......###.................##
        0b110000011100000000000000000011, // ##.....###..................##
        0b110000111000000111111111000011, // ##....###......#########....##
        0b110001110000000111111111000011, // ##...###.......#########....##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b110000000000000000000000000011, // ##..........................##
        0b011111111111111111111111111110, // .############################.
        0b001111111111111111111111111100, // ..##########################..
        0b000000000000000000000000000000, // ..............................
        0b000000000000000000000000000000, // ..............................
        0b000000000000000000000000000000, // ..............................
    },
};

static void render_os_logo(uint8_t first_row, uint8_t logo) {
    for (uint8_t row = 0; row * 8 < OS_LOGO_HEIGHT; row++) {
        uint8_t columns[OS_LOGO_WIDTH] = {0};
        for (uint8_t bit = 0; bit < 8 && row * 8 + bit < OS_LOGO_HEIGHT; bit++) {
            uint32_t pixels = pgm_read_dword(&os_logos[logo][row * 8 + bit]);
            for (uint8_t x = 0; x < OS_LOGO_WIDTH; x++) {
                if (pixels & (1UL << (OS_LOGO_WIDTH - 1 - x))) {
                    columns[x] |= 1 << bit;
                }
            }
        }
        for (uint8_t x = 0; x < OS_LOGO_WIDTH; x++) {
            write_raw_column(first_row + row, x, columns[x]);
        }
    }
}

// The logo on rows 2-6, the name on row 8 and `label` (5 characters, or "") on
// row 10: the 5 characters of the name already wrap to row 9.
void oled_show_os(bool pc, const char *label) {
    oled_show_text(pc ? "LINUX" : " MAC ", label);
    oled_message_logo = pc ? OS_LOGO_LINUX : OS_LOGO_MAC;
}

static void render_status(void) {
    const char *message = oled_message_current();
    if (terms_active && timer_expired32(timer_read32(), terms_shown_until)) {
        terms_active = false;
    }

    // oled_write() leaves cells it doesn't draw alone, so clear when switching
    // between a message and the status screen, and when the message text
    // changes.
    static uint8_t last_mode             = 0; // 0 status, 1 message, 2 terms
    static uint8_t drawn_message_version = 0;
    bool           is_message            = message != NULL;
    uint8_t        mode                  = terms_active ? 2 : is_message ? 1 : 0;
    if (mode != last_mode) {
        oled_clear();
        last_mode = mode;
    }

    if (terms_active) {
        render_terms();
        return;
    }

    if (message != NULL) {
        if (drawn_message_version != oled_message_version) {
            oled_clear();
            drawn_message_version = oled_message_version;
        }
        if (oled_message_logo >= 0) {
            render_os_logo(2, oled_message_logo);
            oled_set_cursor(0, 8);
        } else {
            oled_set_cursor(0, 0);
        }
        oled_write(message, false);
        return;
    }

    render_layer(get_highest_layer(layer_state));

    oled_set_cursor(0, 5);
    render_mod_icons(get_mods() | get_oneshot_mods() | get_speculative_mods());

    render_caps_icons(host_keyboard_led_state().caps_lock, is_caps_word_on());

#    ifdef DEBUG_MATRIX_SCAN_RATE
    // Measurement build (SCAN_RATE=yes): scans per second instead of the
    // keylog.
    char rate[21];
    snprintf(rate, sizeof(rate), "SCAN %-10lu     ", (unsigned long)get_matrix_scan_rate());
    oled_set_cursor(0, 12);
    oled_write(rate, false);
#    else
    if (timer_elapsed32(keylog_written_at) > KEYLOG_CLEAR_MS) {
        memset(keylog, ' ', KEYLOG_LEN);
    }
    oled_set_cursor(0, 12);
    oled_write(keylog, false);
#    endif
}

// The stock sofle_choc.c defines oled_init_kb() (landscape logos); the driver
// passes its result through oled_init_user(), so this sets the orientation.
oled_rotation_t oled_init_user(oled_rotation_t rotation) {
    if (is_keyboard_master()) {
        return OLED_ROTATION_270; // right side up for how the master screen is mounted
    }
    return OLED_ROTATION_180;
}

// The stock oled_task_kb() draws its logo only if this returns true.
bool oled_task_user(void) {
    if (is_keyboard_master()) {
        render_status();
    } else {
        render_bongocat();
        char buf[8];
#    ifdef DEBUG_MATRIX_SCAN_RATE
        snprintf(buf, sizeof(buf), "%5lu/s", (unsigned long)get_matrix_scan_rate());
#    else
        snprintf(buf, sizeof(buf), "WPM:%3d", get_current_wpm());
#    endif
        oled_set_cursor(14, 0);
        oled_write(buf, false);
    }

    return false;
}

#endif

#ifdef RGB_MATRIX_ENABLE
// Esc, Tab, Caps and the ten thumbs are modifiers for the effects that tell
// keys apart (alphas_mods gets two colours). The stock keyboard.json flags
// every LED as a key, so the flags are set here, by LED index.
static const uint8_t PROGMEM modifier_leds[] = {4, 5, 6, 15, 16, 25, 26, 27, 28, 33, 34, 35, 44, 45};

void keyboard_post_init_kb(void) {
    for (uint8_t i = 0; i < ARRAY_SIZE(modifier_leds); i++) {
        g_led_config.flags[pgm_read_byte(&modifier_leds[i])] = LED_FLAG_MODIFIER;
    }
    keyboard_post_init_user();
}
#endif

// Stuck USB suspend. QMK's suspend loop only ends when the Mac resumes or
// resets the bus; after a Mac restart that sometimes never happens and only
// a replug helped. Two ways out, neither of which touches a sleeping Mac:
// - The Mac is sending frames (SOF) again but the resume was missed: the
//   SOF interrupt, normally off while suspended, makes the USB driver wake
//   up on the first frame. No reset.
// - The bus is silent, which looks the same as a sleeping Mac: a key press
//   tells them apart, since it wakes a sleeping one. If USB is still
//   suspended STUCK_SUSPEND_KEY_WAIT_MS after it, reset the MCU so the
//   board enumerates again. A key already down when the Mac went to sleep
//   doesn't count until it's released.
// The token lives in RAM that isn't cleared on reset and allows one reset
// until USB has worked again. (Until 2026-12-27 a 60 s timer did the reset,
// which half-woke the Mac on every longer sleep.)
#define STUCK_SUSPEND_KEY_WAIT_MS 5000
#define STUCK_SUSPEND_RECOVERED_TOKEN 0x5C0FFEE5

static volatile uint32_t __attribute__((section(".ram0.stuck_suspend_recovered"))) stuck_suspend_recovered;

static bool     suspend_started       = false;
static bool     suspend_keys_released = false;
static bool     suspend_key_seen      = false;
static uint32_t suspend_key_seen_at   = 0;

// Runs about every 17 ms while suspended, between matrix scans.
void suspend_power_down_kb(void) {
    if (!suspend_started) {
        suspend_started       = true;
        suspend_keys_released = false;
        suspend_key_seen      = false;
        (void)USB->SOFRD; // drops the flag of the last frame before the suspend
        USB->SET.INTE = USB_INTE_DEV_SOF; // the driver turns it off again
    }

    matrix_row_t pressed = 0;
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        pressed |= matrix_get_row(row);
    }
    if (!pressed) {
        suspend_keys_released = true;
    } else if (suspend_keys_released && !suspend_key_seen) {
        suspend_key_seen    = true;
        suspend_key_seen_at = timer_read32();
    }

    if (suspend_key_seen && stuck_suspend_recovered != STUCK_SUSPEND_RECOVERED_TOKEN && timer_elapsed32(suspend_key_seen_at) > STUCK_SUSPEND_KEY_WAIT_MS) {
        stuck_suspend_recovered = STUCK_SUSPEND_RECOVERED_TOKEN;
        mcu_reset();
    }
    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
    suspend_started = false;
    suspend_wakeup_init_user();
}

// QMK calls housekeeping_task_user() itself, right after this.
void housekeeping_task_kb(void) {
    // The suspend loop never gets here, so the suspend is over. A bus reset
    // ends it without calling suspend_wakeup_init_kb().
    suspend_started = false;
    if (usb_connected_state()) {
        stuck_suspend_recovered = 0;
    }

#if defined(OLED_ENABLE) && defined(OLED_IDLE_TIMEOUT_MS)
    // Master only: SPLIT_OLED_ENABLE copies its on/off state to the slave, so
    // both screens sleep and wake at the same moment.
    if (is_keyboard_master()) {
        if (last_input_activity_elapsed() > OLED_IDLE_TIMEOUT_MS) {
            oled_off();
        } else {
            oled_on();
        }
    }
#endif
}
