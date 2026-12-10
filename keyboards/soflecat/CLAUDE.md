# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

`keyboards/soflecat/` is a QMK keyboard definition for a personal, physically-owned **Sofle Choc** split keyboard: RP2040 Pro Micro clone, 29+29 WS2812 per-key RGB LEDs, one 128x32 OLED and one rotary encoder per half, TRRS split link (`soflecat-specs.md` has the hardware writeup; its firmware half is historical). The user is customizing the layout, not authoring the board — don't attribute maintainership of the Sofle Choc design to the user, and don't rename `keyboard.json`'s `manufacturer`/`keyboard_name` without being asked.

The directory was bootstrapped as a clone of upstream `keyboards/sofle_choc/`, so `keyboard.json`'s "Brian Low" and the readme's build guide links still match upstream; that's expected. It was renamed twice: `soflecat-macos` → `soflecat_macos`, because QMK requires keyboard folder names to match `^[0-9a-z][0-9a-z_/]*$` (hyphens broke `qmk compile` outright), then → `soflecat` in November 2026, because the layout is meant to become OS-adaptive (roadmap item 9 in `lessons-from-lily58cat.md`). The Vial export was renamed with it, to `soflecat.vil`.

The keymap is **macOS-only today**. Linux lives on the sibling board `keyboards/lily58cat/`, and the plan is to merge the two into one firmware that picks the OS at runtime.

**Keyboard-level source file naming is load-bearing.** `builddefs/build_keyboard.mk` only auto-compiles a keyboard-level `.c` whose name exactly matches the folder (`keyboards/<kb>/<kb>.c`), gated by a `wildcard` check — no match, no compile, no error. After the clone the file was still `sofle_choc.c` and was silently excluded from every build: the generic OLED driver still initialised the displays (they flashed on power-up), but `oled_init_kb()`/`oled_task_kb()` were never linked, so the screens went dark right after. The same rule picks up `soflecat.h` as the keyboard header behind `QMK_KEYBOARD_H`. If this directory is renamed again, rename `soflecat.c` and `soflecat.h` in the same commit.

## Build & flash

Run from the repo root. `rules.mk` sets `CONVERT_TO = rp2040_ce`, so no `-e CONVERT_TO=...` is needed; the output is `soflecat_default.uf2` in the repo root.

```bash
qmk compile -kb soflecat -km default
make soflecat:default      # equivalent
```

Flashing is UF2 drag-and-drop, not a QMK-driven flash. The user flashes the boards themselves; hand over the command, never copy onto the bootloader drive.

1. Double-tap the reset button on one half. It mounts as a USB drive named `RPI-RP2` (`/Volumes/RPI-RP2` on macOS).
2. `cp soflecat_default.uf2 /Volumes/RPI-RP2/` — the half reboots into the new firmware.
3. Repeat for the other half.

Flash size doesn't matter here (RP2040, ~2 MB). It does on the Lily58.

## Files

- `keyboard.json` — matrix, encoder, split, 22 RGB Matrix animations (one per look; plain colour makes 23, see backlog item 5), per-key LED positions (`rgb_matrix.layout`, keyed by matrix position; Esc, Tab, Caps and the ten thumbs are flagged as modifiers, `flags: 1`, so `alphas_mods` has two colours), the `LAYOUT` macro.
- `soflecat.c` — keyboard-level hooks: both OLEDs, the OLED message (RGB changes and the keymap's `oled_show_value()`), keylog, and a stuck-USB-suspend recovery (see below).
- `soflecat.h` — the keyboard header; declares `oled_show_value()`, `oled_show_message()`, `oled_show_message_sticky()` and `oled_dismiss_message()` for the keymap.
- `keymaps/default/keymap.c` — layers, custom keycodes, tap dances (Caps, screenshots), tap-hold tuning callbacks, key overrides, Chordal Hold layout, layer-overlay RGB indicator, encoder map.
- `config.h` / `rules.mk` (keyboard level) — board settings shared by every keymap: split/OLED/RGB defines and the font (`config.h`); `CONVERT_TO = rp2040_ce`, `WPM_ENABLE` and `SRC += lib/bongocat.c` (`rules.mk`). Moved out of `keymaps/default/` on 2026-12-06 (the default `.uf2` stayed byte-identical).
- `keymaps/default/config.h` — the tap-hold constants and the user EEPROM block (`EECONFIG_USER_DATA_SIZE 204`, version 3) that holds the tapping terms and the two macro slots (`user_config_t` in `keymap.c`).
- `keymaps/default/rules.mk` — `ENCODER_MAP_ENABLE`, `TAP_DANCE_ENABLE`, `CAPS_WORD_ENABLE`, `KEY_OVERRIDE_ENABLE`.
- `keymaps/miryoku/` — a second, separate layout, started 2026-12-06: the Lily58's macOS Miryoku (lily58cat `macos` keymap) with the default keymap's keys on the blank BASE keys and its Adjust layer on `9,0`. Additions over the Lily58: home row mods Option Ctrl Cmd Shift from the pinky (Permissive Hold on Shift/Cmd only after `PERMISSIVE_HOLD_MIN_MS`, 120 ms, so a fast "fi" stays "fi"; the default keymap's order; `;` sends Left Option so Right Option stays the Spanish key), per-layer knobs, Globe on a tap of `9,0`, layer lights, Miryoku's vi Mouse layer on the Tab thumb, tap-then-hold repeat on the Backspace thumb, and Right Option + N/Y/`/` sent as macOS sequences for ñ ü ¿ (the Mac's U.S. International – PC layout has Mac-style Option keys). It doesn't replace `default`; both share the user EEPROM block (same `user_config_t`). Plan, status and customization backlog in `miryoku-plan.md`. Its master OLED is `render_status_miryoku()` in `soflecat.c` (on with `SOFLECAT_OLED_MIRYOKU` in its `config.h`; the keymap maps layers to icons with `oled_layer_icon_user()`): Miryoku logo or the held layer's icon in the seal's style, mod icons, Caps Lock/Caps Word icons and a 20-character keylog, composed pixel by pixel for even gaps. The default keymap's screen is unchanged. Build with `-km miryoku`; output `soflecat_miryoku.uf2`.
- `miryoku-guide.html` — interactive guide to the Miryoku keymap, generated by `guide/gen_guide.py` (run from the repo root) from `keymaps/miryoku/keymap.c` and `keyboard.json`; regenerate it after changing that keymap.
- `lib/` — `bongocat.c/.h` (slave OLED animation, from HorrorTroll) and `glcdfont.c` (stock font plus layer/modifier icons at 0x80+, from splitkb/aurora/sofle_v2; selected through `OLED_FONT_H` in `config.h`).
- Notes: `cheatsheet.md` is the user's how-to for every layer, gesture and setting; update it with any key change. `lessons-from-lily58cat.md` is the **backlog** (items 1–21, with status markers; Part 5 holds the 2026-11-26 code review findings). `qmk-ideas-survey.md` and `qmk-features-reference.md` are research, several items marked done. `soflecat.vil` is not read by the build.

## Key positions

Keys are named by matrix `[row,col]` from `keyboard.json`. Left rows 0–4, right rows 5–9, column 0 is the outer edge on both halves. Row 4/9 holds the knob click at column 5 and the thumbs at columns 4 → 0 (column 4 is the big resting key).

```
│ 0,0 │ 0,1 │ 0,2 │ 0,3 │ 0,4 │ 0,5 │             │ 5,5 │ 5,4 │ 5,3 │ 5,2 │ 5,1 │ 5,0 │
│ 1,0 │ 1,1 │ 1,2 │ 1,3 │ 1,4 │ 1,5 │             │ 6,5 │ 6,4 │ 6,3 │ 6,2 │ 6,1 │ 6,0 │
│ 2,0 │ 2,1 │ 2,2 │ 2,3 │ 2,4 │ 2,5 │             │ 7,5 │ 7,4 │ 7,3 │ 7,2 │ 7,1 │ 7,0 │
│ 3,0 │ 3,1 │ 3,2 │ 3,3 │ 3,4 │ 3,5 │ 4,5 │ │ 9,5 │ 8,5 │ 8,4 │ 8,3 │ 8,2 │ 8,1 │ 8,0 │
            │ 4,0 │ 4,1 │ 4,2 │ 4,3 │ 4,4 │ │ 9,4 │ 9,3 │ 9,2 │ 9,1 │ 9,0 │
BASE today: │ Lg1 │ Lg2 │Globe│Lower│Space│ │Enter│Bs/Up│  =  │Shot │ Adj │
```

## The layout today

Four layers: `_BASE`, `_LOWER`, `_UPPER`, `_ADJUST`. The ASCII diagram above each layer in `keymap.c` is the reference; keep it in sync with the array.

- **BASE:** QWERTY with home row mods — `LALT_T(A)`, `LCTL_T(S)`, `LGUI_T(D)`, `LSFT_T(F)` and the mirror on J K L ;. `2,0` is `TD(TD_CAPS)`: one tap Caps Word (or Caps Lock off if it's on), two taps Caps Lock. `3,0` is `[`, `8,0` is `]`. Thumbs as in the diagram; `9,0` is `MO(_ADJUST)`; `4,0`/`4,1` are `MACRO_1`/`MACRO_2` (see Macro slots); `9,1` is `SCREENSHOT` = `TD(TD_SHOT)`: tap Cmd+Shift+4 (area), double tap Cmd+Shift+3 (whole screen), hold Cmd+Shift+5 (capture panel); `9,3` is `UPP_BSPC` = `LT(_UPPER, KC_BSPC)`. Knob clicks: Mute (left), Play (right). `4,2` is `MACOS_GLOBE`, a custom keycode sending consumer usage `AC_NEXT_KEYBOARD_LAYOUT_SELECT` (QMK has no Globe keycode).
- **LOWER** (left thumb hold): arrows on H J K L, word jumps `A(KC_LEFT/RIGHT)` on Y and O, line start/end (`G(KC_LEFT)`/`G(KC_RIGHT)`), PgUp, PgDn down the outer column `5,0`–`8,0`. Plain Home/End were tried there first, but on macOS they only scroll the document. Delete on Esc, ¡ on 1, ü on U, ñ on N, ¿ on /. Enter sends Shift+Enter, Backspace sends Option+Backspace. Right knob jumps by word.
- **UPPER** (held Backspace): F1–F5 on the number row, F6–F10 on Q–T, F11/F12 on D/F. Left knob zooms (`G(-)`/`G(=)`), click `G(0)` resets.
- **ADJUST** (right outer thumb `9,0`): RGB toggle/mode/hue on the left number row, sat/bri/speed on the right. Mission Control on W, Dictation (`LCAG(KC_D)`) on R, Do Not Disturb (`LCAG(KC_N)`) on the left knob click; those two chords must be bound in System Settings. Right knob: previous/next track. Home row mod tapping terms: tap A S D F (`2,1`–`2,4`) to select Alt/Ctrl/Cmd/Shift (`HRM_SEL_*`), turn the left knob to step the selected term by 5 ms (`HRM_KNOB_UP/DN` in the encoder map), G `2,5` shows all four, B `3,5` resets them. The selection is RAM only and starts at Shift.
- **ñ / ü:** `ES_NTIL`/`ES_UDIA` custom keycodes. macOS Option+N / Option+U is a dead key, so `tap_mac_accent()` taps it with Shift removed, then the letter with Shift restored (or added if Caps Word is on). ¿ and ¡ are plain `A(S(KC_SLSH))` and `A(KC_1)`.
- **Key overrides:** Shift+Esc → `~` (Grave Escape was rejected: Cmd+Esc became Cmd+`, which macOS eats, so it couldn't cancel Cmd+Tab) and Option+' → `` ` ``.
- **Encoder map** per layer, in `keymap.c`. BASE: left knob F14/F15 (macOS screen brightness, confirmed working), right knob volume.

### Tap-hold tuning (hard-won, don't undo casually)

`config.h`: `TAPPING_TERM 200`, `PERMISSIVE_HOLD` (per key), `CHORDAL_HOLD`, `FLOW_TAP_TERM 150`, `SPECULATIVE_HOLD` with `SPECULATIVE_HOLD_FLOW_TERM 150`. The callbacks in `keymap.c` single out the four Shift/Cmd keys (`LSFT_T(F)`, `RSFT_T(J)`, `LGUI_T(D)`, `RGUI_T(K)`):

- `get_tapping_term()`: +150 ms for those four (chords at speed have almost no overlap; +80 wasn't enough; Hold On Other Key Press fired on bigrams like "fi"). All four terms are runtime values in `user_config.term[]` (defaults Alt/Ctrl 200, Cmd/Shift 350; range 100–500 in 5 ms steps), stored in the user EEPROM block (knob changes once the knob has rested 1 s, `HRM_SAVE_DELAY_MS`, from `housekeeping_task_user()`; reset saves at once) and restored in `keyboard_post_init_user()`; `eeconfig_init_user_datablock()` writes the defaults when the block is missing or its version changes. QMK's Dynamic Tapping Term wasn't used because it only moves the global term and isn't saved; the Speculative Hold flow term can't be made runtime without editing core.
- `get_permissive_hold()`: those four only. On Alt/Ctrl it turned cross-hand rolls into holds ("also" → "aso").
- `get_flow_tap_term()`: 0 for those four, otherwise Flow Tap settled them as taps before Chordal Hold saw the next key (broke fast Shift+/ and Cmd+V).
- `get_speculative_hold()`: those four only, so Shift/Cmd-click is instant. Ctrl stays out because Ctrl+click is right-click on macOS.
- `chordal_hold_layout`: thumbs and knob clicks are `*`, or Cmd+Space / Cmd+Enter settle as taps.
- `UPP_BSPC` is kept out of Permissive Hold so a backspace rolled into the next letter stays a tap.
- `caps_word_press_user()` returns true for `TD(TD_CAPS)` without breaking the word; otherwise the dance would cancel Caps Word and then turn it back on.
- A global `TAP_CODE_DELAY` was tried and removed: it stalled the knobs.

### Why Adjust is a plain thumb hold

Adjust used to be `LT(_ADJUST, KC_RBRC)` on `8,0` with Permissive Hold, which lost the `]` whenever it overlapped a key on the other hand that was pressed and released first (`a[i] = x` typed fast). It's now `MO(_ADJUST)` on the right outer thumb `9,0`, and `]` is a plain key.

## Macro slots

Two recorded key sequences in `user_config.macro[]`, 32 keys each, saved to the EEPROM block. Double tap `4,0`/`4,1` (second press within `MACRO_DOUBLE_TAP_MS` = `TAPPING_TERM` of the first release) to type one as fast as the host takes it; hold a home row Shift too to replay it at the recorded pace. It plays on the second press; a single tap only shows `2X` (from `housekeeping_task_user()` once the window has passed), so a stray press types nothing. The slots hold any key sequence, not only logins; Enter can be recorded (the gap before each key is stored in 10 ms units, capped at 2.5 s). Holding the thumb `MACRO_REC_HOLD_MS` (500 ms, timed from the press event so a mod-tap that delays the event doesn't add to it) starts recording that slot (`REC n` sticky on the OLED); a press of the same thumb stops and saves (`SAVED` + count). The slot is backed up first (`macro_backup`), and a recording stopped with no keys puts it back (`KEPT`), so a hold by mistake loses nothing. Adjust has no macro keys (the recording keys there were dropped on 2026-11-26). Recording stores basic keycodes with the modifiers held at the time (right mods folded onto left, plus the Shift that Caps Word or Caps Lock would give, since Caps Word adds it only after `process_record_user()` and Caps Lock is host state; the two key override chords are stored as their result, `~` and `` ` ``, because overrides run after `process_record_user()` and `tap_code16()` skips them), resolves mod-tap and layer-tap taps to their letter like the keylog does, folds in the mods built into `QK_MODS` keycodes (Lower's `S(KC_ENTER)`, `A(KC_BSPC)`, ¡, ¿), stores ñ/ü as their two taps (Option dead key, then the letter, shifted for a capital; both or neither, so a slot with one free key stops with `FULL`), and skips holds, layer keys, other custom keycodes and RGB keys; the keys still type while recording, but the OLED keylog is paused (`oled_keylog_pause()` in `soflecat.c`). The 32nd key stops the recording (`FULL`). Playback runs in the background, one key per `housekeeping_task_user()` call (`macro_play_task()`; paced keys wait for their gap), so the keyboard stays live. Any key press during playback stops it (`STOP`) and is swallowed; releases pass so held keys let go. The keylog is paused while playing and resumed from `post_process_record_user()`, because `post_process_record_kb()` still sees the swallowed press. A held Shift is removed around each key so the Shift that selected the paced mode doesn't capitalise anything. `HRM_RESET` resets the tapping terms only; the macros are cleared only by a version bump or EEPROM reset.

## OLEDs and RGB (`soflecat.c`)

- Master OLED is portrait (`OLED_ROTATION_270`, 5 columns × 16 rows): layer icon (rows 0–2), GUI/Alt and Ctrl/Shift icons (rows 4–7, lit from `get_mods() | get_oneshot_mods() | get_speculative_mods()`), `CAPS` and `WORD` flags (rows 9–10), and a 20-character keylog (rows 12–15) that only logs keys with an obvious single character, logs the tap keycode of mod-taps and layer-taps, and clears after 30 s idle (`KEYLOG_CLEAR_MS`). Slave OLED: bongocat with WPM (`SPLIT_WPM_ENABLE`).
- A short message (`oled_show_text()`/`oled_show_value()`/`oled_show_message()`) replaces the status screen for 1.5 s (the RGB mode name for 3 s, `OLED_MODE_NAME_DISPLAY_MS`, with `REACT` under it for effects that only show when typing: names containing `REACTIVE` or `SPLASH`, and `TYPING_HEATMAP`); `oled_show_message_sticky()` stays until `oled_dismiss_message()` or the next message. RGB changes (toggle, mode name, hue, sat, bri, speed) use it, and the keymap's tapping-term keys do too. `poll_rgb_status()` diffs the RGB state each frame; sat/val/speed at their limits don't change, so `process_record_kb()` flags the `RM_*` presses (they're consumed before `post_process_record_kb()`). `oled_write()` only touches the cells it draws, so the screen is cleared when switching between message and status and when the message text changes.
- `rgb_matrix_indicators_advanced_user()` in `keymap.c` lights the keys that do something on the held layer (Lower cyan, Upper green, Adjust orange) and blanks the rest, except on Adjust where the running effect stays visible. Needs `SPLIT_LAYER_STATE_ENABLE`; `SPLIT_TRANSPORT_MIRROR` lets the slave react to the master's presses.
- `RGB_MATRIX_TIMEOUT` is 5 minutes (2026-12-02, same as the OLEDs' `OLED_IDLE_TIMEOUT_MS`); an earlier try without a timeout was dropped. `RGB_MATRIX_MAXIMUM_BRIGHTNESS 100`: higher can brown out the controller.
- `OLED_FADE_OUT`, `SPLIT_OLED_ENABLE` and `SPLIT_ACTIVITY_ENABLE` keep both screens sleeping and waking together.

## Stuck USB suspend

If USB stays suspended with no bus reset (after a host restart), QMK's suspend loop never exits and only a replug helps. `suspend_power_down_kb()` resets the MCU once after 60 s of suspend. A token in a RAM section that survives reset (`.ram0.stuck_suspend_recovered`) stops it resetting every minute during a real long sleep; `suspend_wakeup_init_kb()` clears it.

## Working rules

- Only edit this folder (and `keyboards/lily58cat/`). QMK core is off limits even for real bugs; put workarounds in `soflecat.c`, `rules.mk` or new files here.
- One step at a time: implement, compile, hand over the flash command, wait for the test result, then commit. Commit messages are one plain subject line, changes joined with `;`, no body, no attribution line.
- clangd shows bogus errors here because it doesn't know QMK's include paths. Trust `qmk compile`.
- Stale build cache after moving files: delete `.build/obj_soflecat_default/`.
- Before changing a key, check `lessons-from-lily58cat.md`, which records decisions already made and the reasons; and `qmk-ideas-survey.md`'s "Looked at and set aside" list, so rejected ideas (Combos, Repeat Key, Unicode input, Grave Escape, Auto Shift) aren't re-proposed.
