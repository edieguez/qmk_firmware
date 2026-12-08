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

#include <string.h>
#include "soflecat.h"
#include "lib/bongocat.h"

#ifdef OLED_ENABLE

// A short message that replaces the status screen on the master OLED for a
// moment, or until dismissed for a sticky one. RGB changes use it, and so
// does the keymap (see soflecat.h).
#define OLED_MESSAGE_BUF_LEN 48
#define OLED_MESSAGE_DISPLAY_MS 1500
#define OLED_MODE_NAME_DISPLAY_MS 3000 // long names take a moment to read

static char     oled_message[OLED_MESSAGE_BUF_LEN] = "";
static uint32_t oled_message_shown_until = 0;
// Bumped per message. oled_write() only touches the cells it draws, so
// render_status() clears the screen when this changes.
static uint8_t oled_message_version = 0;
static bool    oled_message_sticky  = false;

// Any new message, sticky or not, replaces the current one.
static void oled_message_posted(void) {
    oled_message_sticky      = false;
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

static void oled_show_text(const char *label, const char *text) {
    snprintf(oled_message, sizeof(oled_message), "%s\n%s", label, text);
    oled_message_posted();
}

void oled_show_value(const char *label, uint16_t value) {
    snprintf(oled_message, sizeof(oled_message), "%s\n%u", label, value);
    oled_message_posted();
}

#ifdef RGB_MATRIX_ENABLE
// Sat/val/speed stop changing at their limits, so the diff below misses
// those presses. process_record_kb() flags them.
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
    } else if (hue != last_hue) {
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

// Icon glyphs are at 0x80+ in lib/glcdfont.c, taken from
// splitkb/aurora/sofle_v2. The master OLED is portrait, 5 columns x 16 rows.

// Layer numbers follow enum layers in the default keymap.
static void render_layer_icon(uint8_t layer) {
    static const char PROGMEM base_layer[]   = {0x20, 0x94, 0x95, 0x96, 0x20, 0x20, 0xb4, 0xb5, 0xb6, 0x20, 0x20, 0xd4, 0xd5, 0xd6, 0x20, 0};
    static const char PROGMEM lower_layer[]  = {0x20, 0x9a, 0x9b, 0x9c, 0x20, 0x20, 0xba, 0xbb, 0xbc, 0x20, 0x20, 0xda, 0xdb, 0xdc, 0x20, 0};
    static const char PROGMEM upper_layer[]  = {0x20, 0x97, 0x98, 0x99, 0x20, 0x20, 0xb7, 0xb8, 0xb9, 0x20, 0x20, 0xd7, 0xd8, 0xd9, 0x20, 0};
    static const char PROGMEM adjust_layer[] = {0x20, 0x9d, 0x9e, 0x9f, 0x20, 0x20, 0xbd, 0xbe, 0xbf, 0x20, 0x20, 0xdd, 0xde, 0xdf, 0x20, 0};

    switch (layer) {
        case 1:
            oled_write_P(lower_layer, false);
            break;
        case 2:
            oled_write_P(upper_layer, false);
            break;
        case 3:
            oled_write_P(adjust_layer, false);
            break;
        default:
            oled_write_P(base_layer, false);
    }
}

// `modifiers` is get_mods() | get_oneshot_mods() | get_speculative_mods().
static void render_mod_icons_gui_alt(uint8_t modifiers) {
    static const char PROGMEM gui_off_1[] = {0x85, 0x86, 0};
    static const char PROGMEM gui_off_2[] = {0xa5, 0xa6, 0};
    static const char PROGMEM gui_on_1[]  = {0x8d, 0x8e, 0};
    static const char PROGMEM gui_on_2[]  = {0xad, 0xae, 0};

    static const char PROGMEM alt_off_1[] = {0x87, 0x88, 0};
    static const char PROGMEM alt_off_2[] = {0xa7, 0xa8, 0};
    static const char PROGMEM alt_on_1[]  = {0x8f, 0x90, 0};
    static const char PROGMEM alt_on_2[]  = {0xaf, 0xb0, 0};

    // Fillers between the two icons so the pair reads as one shape.
    static const char PROGMEM off_off_1[] = {0xc5, 0};
    static const char PROGMEM off_off_2[] = {0xc6, 0};
    static const char PROGMEM on_off_1[]  = {0xc7, 0};
    static const char PROGMEM on_off_2[]  = {0xc8, 0};
    static const char PROGMEM off_on_1[]  = {0xc9, 0};
    static const char PROGMEM off_on_2[]  = {0xca, 0};
    static const char PROGMEM on_on_1[]   = {0xcb, 0};
    static const char PROGMEM on_on_2[]   = {0xcc, 0};

    bool gui = modifiers & MOD_MASK_GUI;
    bool alt = modifiers & MOD_MASK_ALT;

    oled_write_P(gui ? gui_on_1 : gui_off_1, false);
    oled_write_P(gui && alt ? on_on_1 : gui ? on_off_1 : alt ? off_on_1 : off_off_1, false);
    oled_write_P(alt ? alt_on_1 : alt_off_1, false);

    oled_write_P(gui ? gui_on_2 : gui_off_2, false);
    oled_write_P(gui && alt ? on_on_2 : gui ? on_off_2 : alt ? off_on_2 : off_off_2, false);
    oled_write_P(alt ? alt_on_2 : alt_off_2, false);
}

static void render_mod_icons_ctrl_shift(uint8_t modifiers) {
    static const char PROGMEM ctrl_off_1[] = {0x89, 0x8a, 0};
    static const char PROGMEM ctrl_off_2[] = {0xa9, 0xaa, 0};
    static const char PROGMEM ctrl_on_1[]  = {0x91, 0x92, 0};
    static const char PROGMEM ctrl_on_2[]  = {0xb1, 0xb2, 0};

    static const char PROGMEM shift_off_1[] = {0x8b, 0x8c, 0};
    static const char PROGMEM shift_off_2[] = {0xab, 0xac, 0};
    static const char PROGMEM shift_on_1[]  = {0xcd, 0xce, 0};
    static const char PROGMEM shift_on_2[]  = {0xcf, 0xd0, 0};

    static const char PROGMEM off_off_1[] = {0xc5, 0};
    static const char PROGMEM off_off_2[] = {0xc6, 0};
    static const char PROGMEM on_off_1[]  = {0xc7, 0};
    static const char PROGMEM on_off_2[]  = {0xc8, 0};
    static const char PROGMEM off_on_1[]  = {0xc9, 0};
    static const char PROGMEM off_on_2[]  = {0xca, 0};
    static const char PROGMEM on_on_1[]   = {0xcb, 0};
    static const char PROGMEM on_on_2[]   = {0xcc, 0};

    bool ctrl  = modifiers & MOD_MASK_CTRL;
    bool shift = modifiers & MOD_MASK_SHIFT;

    oled_write_P(ctrl ? ctrl_on_1 : ctrl_off_1, false);
    oled_write_P(ctrl && shift ? on_on_1 : ctrl ? on_off_1 : shift ? off_on_1 : off_off_1, false);
    oled_write_P(shift ? shift_on_1 : shift_off_1, false);

    oled_write_P(ctrl ? ctrl_on_2 : ctrl_off_2, false);
    oled_write_P(ctrl && shift ? on_on_2 : ctrl ? on_off_2 : shift ? off_on_2 : off_off_2, false);
    oled_write_P(shift ? shift_on_2 : shift_off_2, false);
}

#ifdef SOFLECAT_OLED_MIRYOKU
// The Miryoku keymap's status screen (SOFLECAT_OLED_MIRYOKU in its
// config.h). Text rows are 8 px apart, which can't space five blocks
// evenly, so the screen is composed pixel by pixel in `frame` and copied to
// the driver's buffer; oled_write_raw_byte() only marks what changed.
// Pixels from the top (ink):
//   0-29   Miryoku logo, or the held layer's icon in the same seal style
//   40-85  three icon pairs, 2 px apart: Cmd/Alt, Ctrl/Shift, Caps Lock/Caps Word
//   96-127 keylog, 20 characters on 4 rows
// Gaps of 10 px between the blocks.
extern const unsigned char font[];
extern uint8_t             oled_buffer[];

#    define FRAME_WIDTH 32 // portrait: 32 px across, one byte per 8 px down
#    define FRAME_HEIGHT 128
static uint8_t frame[FRAME_HEIGHT / 8 * FRAME_WIDTH];

static void frame_pixel(uint8_t x, uint8_t y, bool on) {
    if (x >= FRAME_WIDTH || y >= FRAME_HEIGHT) {
        return;
    }
    uint8_t *byte = &frame[(y / 8) * FRAME_WIDTH + x];
    uint8_t  bit  = 1 << (y % 8);
    *byte         = on ? *byte | bit : *byte & ~bit;
}

// One 6x8 font cell with its top-left corner at (x, y). Every pixel of the
// cell is written, so inverted text shows on a lit background.
static void frame_glyph(uint8_t x, uint8_t y, uint8_t c, bool invert) {
    for (uint8_t col = 0; col < 6; col++) {
        uint8_t bits = pgm_read_byte(&font[c * 6 + col]);
        if (invert) {
            bits = ~bits;
        }
        for (uint8_t row = 0; row < 8; row++) {
            frame_pixel(x + col, y + row, bits & (1 << row));
        }
    }
}

static void frame_text(uint8_t x, uint8_t y, const char *text, bool invert) {
    for (; *text; text++, x += 6) {
        frame_glyph(x, y, (uint8_t)*text, invert);
    }
}

// Miryoku's seal (miryoku-roa-32.png from the Miryoku repository), 30x30,
// in 8 px bands as in the font, bit 0 at the top. Same picture as the
// Lily58's glyphs.
static const uint8_t PROGMEM miryoku_logo[4][30] = {
    {0xff, 0xff, 0x03, 0x03, 0xf3, 0xf3, 0x33, 0x33, 0xf3, 0xf3, 0x33, 0x33, 0xf3, 0xf3, 0x03, 0x03, 0xf3, 0xf3, 0xc3, 0xc3, 0xf3, 0xf3, 0xc3, 0xc3, 0xf3, 0xf3, 0x03, 0x03, 0xff, 0xff},
    {0xff, 0xff, 0x00, 0x00, 0x3f, 0x3f, 0x33, 0x33, 0xff, 0xff, 0x33, 0x33, 0x3f, 0x3f, 0x00, 0x00, 0x3c, 0x3c, 0x30, 0x30, 0xff, 0xff, 0x30, 0x30, 0x3c, 0x3c, 0x00, 0x00, 0xff, 0xff},
    {0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x03, 0x03, 0xff, 0xff, 0x33, 0x33, 0x3f, 0x3f, 0x00, 0x00, 0xff, 0xff, 0x03, 0x03, 0xff, 0xff, 0x03, 0x03, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff},
    {0x3f, 0x3f, 0x30, 0x30, 0x33, 0x33, 0x30, 0x30, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x30, 0x30, 0x33, 0x33, 0x30, 0x30, 0x33, 0x33, 0x30, 0x30, 0x3f, 0x3f},
};
#    define LOGO_SIZE 30

// Layer icons in the seal's design: Miryoku's logo is a 15x15 grid of 2 px
// cells, a one-cell border, a one-cell margin and an 11x11 drawing with
// one-cell strokes. Each icon is that drawing, one row per entry, the
// leftmost cell in bit 10, shown like the seal: border and drawing lit on
// black.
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
    [OLED_LAYER_ICON_ADJUST] = { // three sliders
        0b01000100010, // .#...#...#.
        0b01000100111, // .#...#..###
        0b11100100010, // ###..#...#.
        0b01000100010, // .#...#...#.
        0b01000100010, // .#...#...#.
        0b01001110010, // .#..###..#.
        0b01000100010, // .#...#...#.
        0b01000100010, // .#...#...#.
        0b01000100010, // .#...#...#.
        0b01000100111, // .#...#..###
        0b01000100010, // .#...#...#.
    },
};

// Weak: the keymap maps its layers to icons.
__attribute__((weak)) oled_layer_icon_t oled_layer_icon_user(uint8_t layer) {
    return OLED_LAYER_ICON_LOGO;
}

static void frame_layer(uint8_t layer) {
    oled_layer_icon_t icon = oled_layer_icon_user(layer);
    if (icon == OLED_LAYER_ICON_LOGO || icon >= OLED_LAYER_ICON_COUNT) {
        for (uint8_t band = 0; band < 4; band++) {
            for (uint8_t x = 0; x < LOGO_SIZE; x++) {
                uint8_t bits = pgm_read_byte(&miryoku_logo[band][x]);
                for (uint8_t row = 0; row < 8; row++) {
                    if (bits & (1 << row)) {
                        frame_pixel(x, band * 8 + row, true);
                    }
                }
            }
        }
        return;
    }
    // Drawn like the seal itself: the two-pixel border and the drawing in
    // lit cells on black (cells 2-12, pixels 4-25).
    for (uint8_t i = 0; i < LOGO_SIZE; i++) {
        for (uint8_t t = 0; t < 2; t++) {
            frame_pixel(i, t, true);
            frame_pixel(i, LOGO_SIZE - 1 - t, true);
            frame_pixel(t, i, true);
            frame_pixel(LOGO_SIZE - 1 - t, i, true);
        }
    }
    for (uint8_t cy = 0; cy < ICON_CELLS; cy++) {
        uint16_t bits = pgm_read_word(&layer_icons[icon][cy]);
        for (uint8_t cx = 0; cx < ICON_CELLS; cx++) {
            if (bits & (1 << (ICON_CELLS - 1 - cx))) {
                for (uint8_t d = 0; d < 4; d++) {
                    frame_pixel(4 + cx * 2 + (d & 1), 4 + cy * 2 + (d >> 1), true);
                }
            }
        }
    }
}

// Two 2x2 icons with a filler glyph between them, the pair 16 px tall.
static void frame_icon_pair(uint8_t y, const uint8_t left[4], const uint8_t right[4], bool left_on, bool right_on) {
    uint8_t filler = left_on && right_on ? 0xcb : left_on ? 0xc7 : right_on ? 0xc9 : 0xc5;
    for (uint8_t row = 0; row < 2; row++) {
        frame_glyph(0, y + row * 8, left[row * 2], false);
        frame_glyph(6, y + row * 8, left[row * 2 + 1], false);
        frame_glyph(12, y + row * 8, filler + row, false);
        frame_glyph(18, y + row * 8, right[row * 2], false);
        frame_glyph(24, y + row * 8, right[row * 2 + 1], false);
    }
}

static void frame_mod_icons(uint8_t y, uint8_t modifiers) {
    static const uint8_t gui_off[]   = {0x85, 0x86, 0xa5, 0xa6};
    static const uint8_t gui_on[]    = {0x8d, 0x8e, 0xad, 0xae};
    static const uint8_t alt_off[]   = {0x87, 0x88, 0xa7, 0xa8};
    static const uint8_t alt_on[]    = {0x8f, 0x90, 0xaf, 0xb0};
    static const uint8_t ctrl_off[]  = {0x89, 0x8a, 0xa9, 0xaa};
    static const uint8_t ctrl_on[]   = {0x91, 0x92, 0xb1, 0xb2};
    static const uint8_t shift_off[] = {0x8b, 0x8c, 0xab, 0xac};
    static const uint8_t shift_on[]  = {0xcd, 0xce, 0xcf, 0xd0};

    bool gui   = modifiers & MOD_MASK_GUI;
    bool alt   = modifiers & MOD_MASK_ALT;
    bool ctrl  = modifiers & MOD_MASK_CTRL;
    bool shift = modifiers & MOD_MASK_SHIFT;

    frame_icon_pair(y, gui ? gui_on : gui_off, alt ? alt_on : alt_off, gui, alt);
    frame_icon_pair(y + 16, ctrl ? ctrl_on : ctrl_off, shift ? shift_on : shift_off, ctrl, shift);
}

// Caps Lock (an arrow over a bar) and Caps Word (AB over an underline),
// drawn in the shapes of the Shift and Ctrl icons so the pair matches the
// modifier pairs; lit (inverted) when on. 12x16 each, two 8 px bands.
static const uint8_t PROGMEM icon_caps_off[2][12] = {
    {0x00, 0xf8, 0x04, 0x82, 0xc2, 0xa2, 0x12, 0x0a, 0x12, 0xa2, 0xc2, 0x82},
    {0x00, 0x1f, 0x20, 0x40, 0x40, 0x4b, 0x4a, 0x4a, 0x4a, 0x4b, 0x40, 0x40},
};
static const uint8_t PROGMEM icon_caps_on[2][12] = {
    {0x00, 0xf8, 0xfc, 0x7e, 0x3e, 0x5e, 0xee, 0xf6, 0xee, 0x5e, 0x3e, 0x7e},
    {0x00, 0x1f, 0x3f, 0x7f, 0x7f, 0x74, 0x75, 0x75, 0x75, 0x74, 0x7f, 0x7f},
};
static const uint8_t PROGMEM icon_word_off[2][12] = {
    {0x02, 0xe2, 0x52, 0xe2, 0x02, 0x02, 0xf2, 0x52, 0xa2, 0x04, 0xf8, 0x00},
    {0x40, 0x45, 0x44, 0x45, 0x44, 0x44, 0x45, 0x45, 0x40, 0x20, 0x1f, 0x00},
};
static const uint8_t PROGMEM icon_word_on[2][12] = {
    {0xfe, 0x1e, 0xae, 0x1e, 0xfe, 0xfe, 0x0e, 0xae, 0x5e, 0xfc, 0xf8, 0x00},
    {0x7f, 0x7a, 0x7b, 0x7a, 0x7b, 0x7b, 0x7a, 0x7a, 0x7f, 0x3f, 0x1f, 0x00},
};

static void frame_bitmap(uint8_t x, uint8_t y, const uint8_t bmp[2][12]) {
    for (uint8_t band = 0; band < 2; band++) {
        for (uint8_t col = 0; col < 12; col++) {
            uint8_t bits = pgm_read_byte(&bmp[band][col]);
            for (uint8_t row = 0; row < 8; row++) {
                frame_pixel(x + col, y + band * 8 + row, bits & (1 << row));
            }
        }
    }
}

static void frame_caps_icons(uint8_t y, bool caps, bool word) {
    uint8_t filler = caps && word ? 0xcb : caps ? 0xc7 : word ? 0xc9 : 0xc5;
    frame_bitmap(0, y, caps ? icon_caps_on : icon_caps_off);
    frame_glyph(12, y, filler, false);
    frame_glyph(12, y + 8, filler + 1, false);
    frame_bitmap(18, y, word ? icon_word_on : icon_word_off);
}

static void render_status_miryoku(void) {
    memset(frame, 0, sizeof(frame));

    frame_layer(get_highest_layer(layer_state));
    // The icons leave their top pixel row empty, so ink starts at 40.
    frame_mod_icons(39, get_mods() | get_oneshot_mods() | get_speculative_mods());
    frame_caps_icons(71, host_keyboard_led_state().caps_lock, is_caps_word_on());

    if (timer_elapsed32(keylog_written_at) > KEYLOG_CLEAR_MS) {
        memset(keylog, ' ', KEYLOG_LEN);
    }
    char line[6] = {0};
    for (uint8_t row = 0; row < KEYLOG_LEN / 5; row++) {
        memcpy(line, keylog + row * 5, 5);
        frame_text(0, 96 + row * 8, line, false);
    }

    for (uint16_t i = 0; i < sizeof(frame); i++) {
        oled_write_raw_byte(frame[i], i);
    }
}
#endif

// Rows: 0-2 layer icon, 4-5 GUI/Alt, 6-7 Ctrl/Shift, 9 CAPS, 10 WORD,
// 12-15 keylog. 3, 8 and 11 are spacers.
static void render_status(void) {
    const char *message = oled_message_current();

    // oled_write() leaves cells it doesn't draw alone, so clear when switching
    // between a message and the status screen, and when the message text
    // changes.
    static bool    last_was_message      = false;
    static uint8_t drawn_message_version = 0;
    bool           is_message            = message != NULL;
    if (is_message != last_was_message) {
        oled_clear();
        last_was_message = is_message;
    }

    oled_set_cursor(0, 0);

    if (message != NULL) {
        if (drawn_message_version != oled_message_version) {
            oled_clear();
            drawn_message_version = oled_message_version;
        }
        oled_write(message, false);
        return;
    }

#ifdef SOFLECAT_OLED_MIRYOKU
    render_status_miryoku();
    return;
#endif

    uint8_t mods = get_mods() | get_oneshot_mods() | get_speculative_mods();

    render_layer_icon(get_highest_layer(layer_state));

    oled_set_cursor(0, 3);
    oled_write_P(PSTR("     "), false);

    oled_set_cursor(0, 4);
    render_mod_icons_gui_alt(mods);
    render_mod_icons_ctrl_shift(mods);

    oled_set_cursor(0, 8);
    oled_write_P(PSTR("     "), false);

    led_t led_usb_state = host_keyboard_led_state();
    oled_set_cursor(0, 9);
    oled_write_P(PSTR("CAPS "), led_usb_state.caps_lock);

    oled_set_cursor(0, 10);
    oled_write_P(PSTR("WORD "), is_caps_word_on());

    oled_set_cursor(0, 11);
    oled_write_P(PSTR("     "), false);

    if (timer_elapsed32(keylog_written_at) > KEYLOG_CLEAR_MS) {
        memset(keylog, ' ', KEYLOG_LEN);
    }
    oled_set_cursor(0, 12);
    oled_write(keylog, false);
}

oled_rotation_t oled_init_kb(oled_rotation_t rotation) {
    if (is_keyboard_master()) {
        return OLED_ROTATION_270; // right side up for how the master screen is mounted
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
        render_bongocat();
        char buf[8];
        snprintf(buf, sizeof(buf), "WPM:%3d", get_current_wpm());
        oled_set_cursor(14, 0);
        oled_write(buf, false);
    }

    return false;
}


// Master only: SPLIT_OLED_ENABLE copies its on/off state to the slave, so
// both screens sleep and wake at the same moment.
void housekeeping_task_kb(void) {
#    ifdef OLED_IDLE_TIMEOUT_MS
    if (is_keyboard_master()) {
        if (last_input_activity_elapsed() > OLED_IDLE_TIMEOUT_MS) {
            oled_off();
        } else {
            oled_on();
        }
    }
#    endif
    housekeeping_task_user();
}

#endif

// If USB stays suspended with no bus reset (it happens after a host
// restart), QMK's suspend loop never exits and only a replug helps. After a
// minute of suspend, reset the MCU once so it re-enumerates. The token lives
// in RAM that isn't cleared on reset, so a long real sleep doesn't reset
// every minute; a real wake clears it.
#define STUCK_SUSPEND_TIMEOUT_MS 60000
#define STUCK_SUSPEND_RECOVERED_TOKEN 0x5C0FFEE5

static volatile uint32_t __attribute__((section(".ram0.stuck_suspend_recovered"))) stuck_suspend_recovered;

static bool     suspend_timer_armed = false;
static uint32_t suspend_started_at  = 0;

void suspend_power_down_kb(void) {
    if (!suspend_timer_armed) {
        suspend_timer_armed = true;
        suspend_started_at  = timer_read32();
    } else if (stuck_suspend_recovered != STUCK_SUSPEND_RECOVERED_TOKEN && timer_elapsed32(suspend_started_at) > STUCK_SUSPEND_TIMEOUT_MS) {
        stuck_suspend_recovered = STUCK_SUSPEND_RECOVERED_TOKEN;
        mcu_reset();
    }
    suspend_power_down_user();
}

void suspend_wakeup_init_kb(void) {
    suspend_timer_armed     = false;
    stuck_suspend_recovered = 0;
    suspend_wakeup_init_user();
}
