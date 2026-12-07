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

#pragma once

#include "quantum.h"

// Show a message on the master OLED, replacing the status screen, the way
// RGB changes are shown. The screen is 5 columns wide; oled_show_value()
// puts `label` over `value`, oled_show_message() takes preformatted text
// with newlines. Both last 1.5 s (the RGB mode name 3 s); a sticky message
// stays until dismissed or replaced by another message. oled_keylog_pause(true) stops logging keys
// until it's called with false (the keymap pauses it while recording a
// macro).
#ifdef OLED_ENABLE
// The keymap can draw the master OLED's layer area itself (rows 0-2, 5
// columns): return true to replace the keyboard's layer icons, which only
// know the default keymap's four layers. `layer` is the highest active
// layer, the default layer included.
bool oled_render_layer_user(uint8_t layer);
void oled_show_value(const char *label, uint16_t value);
void oled_show_message(const char *text);
void oled_show_message_sticky(const char *text);
void oled_dismiss_message(void);
void oled_keylog_pause(bool paused);
#else
static inline void oled_show_value(const char *label, uint16_t value) {}
static inline void oled_show_message(const char *text) {}
static inline void oled_show_message_sticky(const char *text) {}
static inline void oled_dismiss_message(void) {}
static inline void oled_keylog_pause(bool paused) {}
#endif
