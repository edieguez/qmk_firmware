# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

`keyboards/lily58/keymaps/miryoku/` is the user's keymap for their physically owned **stock Lily58** (rev1 PCB, ATmega32u4 Pro Micro with the Caterina bootloader, 6+6 underglow LEDs, two 128x32 OLEDs, no encoders), on macOS. It is the **Sofle's Miryoku layout** (`keyboards/sofle_choc/keymaps/miryoku`, the source of truth; its `miryoku-guide.html` describes it): traditional QWERTY, Miryoku's vi layers (Nav, Mouse, Num, Sym, Fun, Media), home row mods Option, Ctrl, Cmd, Shift from the pinky, Right Option held on X and `.` (the Spanish key), `` ` ~ `` and `= +` on the outer left column, Nav's Shift+Enter and word-delete thumbs, Backspace repeat, Mute/Play on the inner keys, the Sofle's Miryoku status screen. Left out from the Sofle: macros, the Adjust layer (fixed tapping terms, underglow from Media), the knob actions and the Inertia mouse. The Sofle's outer thumbs become Screenshot on `4,1` (tap area, double tap screen, hold panel) and Globe on `9,1`. The Mac's input source is U.S. International – PC.

Everything is in this one folder, so the stock `keyboards/lily58/rev1` stays untouched and the layout can live as a single commit on top of upstream. Until 2026-12-14 it was its own keyboard, `keyboards/lily58cat/`, with a Linux keymap too (both in git history). What used to be board-level is now here:

- `rules.mk` turns on what rev1 leaves off (underglow, Bootmagic, media keys, LTO) and compiles `miryoku_kb.c` and `split_lock.c`.
- `config.h` sets the underglow (6+6 LEDs, rainbow mood, max brightness 120, sleep) and swaps the stock Lily font for `lib/glcdfont.c`.
- `miryoku_kb.c` holds the keyboard-level hooks (`*_kb()`: screens, underglow keys and messages, keylog, boot colour sync). The stock rev1 defines none of its own, so they link without clashing. If upstream ever adds a `lily58.c` or `rev1.c` with those hooks, the build fails with duplicate symbols: rename ours to `*_user` then.

The move was checked against the last `lily58cat` macOS build: same size, same `keymaps`, `font`, `layer_icons` and `chordal_hold_layout` tables, same strings.

## Build & flash

```bash
qmk compile -kb lily58/rev1 -km miryoku
qmk flash   -kb lily58/rev1 -km miryoku   # press reset on the half when avrdude waits; repeat for the other half
```

Output: `lily58_rev1_miryoku.hex`. Homebrew's `avr-gcc@8` is keg-only: put it on `PATH` first (`export PATH="/opt/homebrew/opt/avr-gcc@8/bin:/opt/homebrew/opt/avr-binutils/bin:$PATH"`).

The user flashes the board themselves. Compile and hand over the command, then wait for their test result. Bootmagic: hold `0,0` (`` ` ~ ``) while plugging in the left half, or `5,0` (`-`) for the right half. There's no `QK_BOOT` key on purpose.

## Flash budget (28,672 B, 97–100% used depending on the compiler)

Every feature has to earn its bytes. Measure before and after each change. `qmk compile` prints the size, and `avr-size .build/lily58_rev1_miryoku.elf` gives RAM (data+bss, about 1.3 KB of 2.5 KB; the OLED buffer is 512 B of that). Only a few hundred bytes are left, so any new feature has to replace something.

**The size depends on which avr-gcc builds it.** Measured on the Mac with Homebrew `avr-gcc@8` 8.5.0, the biggest-output compiler (anything that fits with it fits with newer ones): **27,692 B (980 free)** on 2026-12-14, on upstream `8c04f471f6`, RAM 1.3 KB. The Caps and Screenshot keys are plain custom keys (`caps_key()`, `shot_key()` and `housekeeping_task_user()` in `keymap.c`), not tap dances: dropping Tap Dance saved 490 B net, Caps Word starts on the first tap, and the 100 ms Caps Lock hold macOS needs is released in the background instead of `wait_ms()`. `DEBOUNCE_TYPE = asym_eager_defer_pk` (`rules.mk`) registers presses as soon as the switch closes, about 5 ms sooner, for 396 B. Already trimmed with no behaviour change: `LAYER_STATE_8BIT` and `NO_ACTION_ONESHOT` (`config.h`; adding a one-shot key or an 8th layer means removing them) and the font cut to glyphs 0x20-0xd0 (`OLED_FONT_START`/`OLED_FONT_END`; a glyph above 0xd0 means restoring it from git history). Kept in reserve: `override CIE1931_CURVE := no` in `rules.mk` saves 268 B but makes the underglow's brightness steps linear. Compare sizes only between builds from the same compiler, and don't flash a hex from a build that failed the size check.

Approximate costs measured on this build:

| Feature | Flash |
| --- | --- |
| Home row mod tuning (Chordal/Permissive/Flow Tap/Speculative Hold) | ~2.2 KB |
| Tap dance (removed 2026-12-14) + Caps Word | ~1.5 KB |
| rgblight | ~2.9 KB |
| OLED status screen + keylog + RGB messages | ~5.5 KB |
| Lite bongocat (3 frames) + WPM, slave OLED (removed 2026-12-09 for the Lily58 logo, 378 B) | ~2.1 KB |
| Lily58 logo bitmap (removed; going back frees ~1.5 KB) | ~0.5 KB |
| Breathing (removed 2026-12-09) | ~0.36 KB |
| Rainbow mood + swirl (swirl removed 2026-12-09; they share most code) | ~1.1 KB |
| Mouse layer, Miryoku's settings (added 2026-12-09) | ~1.5 KB |
| Key Overrides (removed) | ~1.4 KB |
| Bongocat, full Sofle version (8 frames) | ~5.2 KB, doesn't fit |

`snprintf` is avoided on purpose, because on AVR it pulls in about 1.5 KB of vfprintf. Use `get_u8_str()`. Floats are avoided too: the bongocat timing uses integer maths so the soft-float library stays out.

## Hardware and host facts learned on the board

- **Underglow:** a strip of 6 WS2812 per half, each on its own half's D3. It isn't chained through the TRRS cable. Config: 12 LEDs (rev1's `keyboard.json`), `RGBLED_SPLIT {6, 6}` (this `config.h`). That needs upstream's rgblight fix #26481 (`Fix out-of-range LED writes on split keyboards in rgblight`, in upstream `master` since December 2026). Without it the right half writes past its LED buffer and the halves misbehave.
- **Upstream files stay untouched; workarounds for QMK bugs live in this folder.**
  - **Boot colour sync** (`housekeeping_task_kb` in `miryoku_kb.c`): the USB half is USB-suspended at power-up, so its first sync says "off". The other half drops colour updates while off, and turning on only syncs the mode, so it woke with its own stale colour. Fix: on every off-to-on change, the USB half also flags the colour as changed. It reads QMK's internal `rgblight_status`, so a rename upstream would break the build.
  - **AVR shared-memory lock** (`split_lock.c`, enabled from `rules.mk` with `PLATFORM_SUPPORTS_SYNCHRONIZATION`): on AVR `split_shared_memory_lock()` is a no-op, so a sync arriving between a slave handler's copy and its flag clear was lost.
- **rgblight speed:** the speed setting does nothing for breathing/mood/swirl (only plain colour and rainbow mood are enabled now; the effect tables in `miryoku_kb.c` follow the `RGBLIGHT_EFFECT_*` defines in `config.h`). Each effect is several modes that differ only in speed (and in direction for swirl). `miryoku_kb.c` takes over `UG_NEXT/UG_PREV` (jump between effects) and `UG_SPDU/UG_SPDD` (step through that effect's variants) in `process_record_kb`.
- **Host layout is U.S. International – PC on macOS:**
  - **`` ` `` and `~` are dead keys**, so the `0,0` key (`GRV_TILD`: `` ` ``, `~` with Shift) and Option+`'` send the symbol followed by a space (`tap_dead_key()` in `keymap.c`). Key Overrides can't send two keys. On Num/Sym, `` ` ``, `~` and `^` are plain Miryoku keys on purpose: they wait for the next key.
  - **Option keys are Mac-style** (Option+N is a dead key, Option+Y is ¥), so Right Option (held X or `.`) + N, Y, `/` send macOS sequences for ñ, ü, ¿ (`~`+n, `"`+u, Option+Shift+/); Option+1 is ¡ natively. `;` sends Left Option so Right Option stays the Spanish key.
  - `'` is a dead key on BASE, so á é í ó ú work natively.
  - Natural scrolling flips the wheel, so the Mouse layer's wheel keys are swapped (`OS_WHL*`).
- **Second OLED:** the stock Lily58 logo, as the stock firmware shows it (glyphs 0x80-0xd4 of `keyboards/lily58/lib/glcdfont_lily.c`, rows 0-2) but stored as a raw 3x126 bitmap (378 B), since this font uses those glyph slots for the status icons; written with `oled_write_raw_P()` under `OLED_ROTATION_180`. The bongocat and WPM are gone. The font's 0x80+ glyphs hold the status-screen icons (from splitkb/aurora/sofle_v2) and Miryoku's seal (0x80-0x84, 0xa0-0xa4, 0xc0-0xc4, 0x94-0x98); 0x99-0x9c (the old WORD) are unused.
- **Master OLED:** the Sofle's Miryoku status screen, laid out on 8 px rows so most of it is plain text and needs no frame buffer (the Sofle composes into a 512 B one; the Lily can't spare the RAM): seal or layer icon on rows 0-3 (icons drawn pixel by pixel from `layer_icons`, same drawings as the Sofle's), Cmd/Alt and Ctrl/Shift icons on rows 5-8, Caps Lock/Caps Word icons on rows 9-10 (raw 12x16 bitmaps in the Lily's Ctrl/Shift icon shapes), the 20-character keylog on rows 12-15. Rows 4 and 11 blank: 10 px gaps, 2 px between the icon pairs.

## Editing the layout

- **Key references use matrix `[row,col]`** from `keyboard.json`. Left rows are 0–4, right rows 5–9, and column 0 is the outer edge on both halves. Row 4/9 holds the inner key (`col 5`) and the thumbs (`col 4` = big resting key, out to `col 1`; the Lily has no `4,0`/`9,0`). The user reviews and requests changes in this notation.

  ```text
  │ 0,0 │ 0,1 │ 0,2 │ 0,3 │ 0,4 │ 0,5 │             │ 5,5 │ 5,4 │ 5,3 │ 5,2 │ 5,1 │ 5,0 │
  │ 1,0 │ 1,1 │ 1,2 │ 1,3 │ 1,4 │ 1,5 │             │ 6,5 │ 6,4 │ 6,3 │ 6,2 │ 6,1 │ 6,0 │
  │ 2,0 │ 2,1 │ 2,2 │ 2,3 │ 2,4 │ 2,5 │             │ 7,5 │ 7,4 │ 7,3 │ 7,2 │ 7,1 │ 7,0 │
  │ 3,0 │ 3,1 │ 3,2 │ 3,3 │ 3,4 │ 3,5 │ 4,5 │ │ 9,5 │ 8,5 │ 8,4 │ 8,3 │ 8,2 │ 8,1 │ 8,0 │
                    │ 4,1 │ 4,2 │ 4,3 │ 4,4 │ │ 9,4 │ 9,3 │ 9,2 │ 9,1 │
  BASE today:       │Shot │Esc/ │Spc/ │Tab/ │ │Ent/ │Bsp/ │Del/ │Globe│
                    │     │Media│ Nav │Mouse│ │ Sym │ Num │ Fun │     │
  ```

- Keep the ASCII-art comment above each layer in `keymap.c` in sync with the `LAYOUT(...)`.
- `chordal_hold_layout` marks every thumb and inner key `'*'`. Keep it that way, or same-side chords like Ctrl+Space settle as taps.
- Per-key tap-hold exceptions (`get_tapping_term`, `get_permissive_hold`, `get_flow_tap_term`, `get_speculative_hold`) apply to Shift and Cmd/Super (`HM_F`, `HM_J`, `HM_D`, `HM_K`). The 2026-12-09 gates on their Permissive Hold (minimum hold times) were a misread of the problem: the user wants I and was getting fi, and the gates made it worse; removed. Instead (test, Lily58 only), `get_hold_on_other_key_press()` settles them as held as soon as a punctuation or digit key on the other hand is pressed, so F+/ F+; F+' give ? : " at any speed; letters, `,` `.` `-` and the thumbs keep Permissive Hold, because rolls like "for", "of," and "half-" start or end with f. The pressed key comes from `pre_process_record_user()`. Port to the Sofle if it works. Measured additions that would fit the freed flash, and other home row mod options, are under "To review later" in `keyboards/sofle_choc/keymaps/miryoku/miryoku-plan.md`.
- Layers: Base, Nav (`4,3`), Num (`9,3`), Media (`4,2`), Sym (`9,4`), Fun (`9,2`). The master OLED shows the layer's icon (`layer_icons` in `miryoku_kb.c`, which must follow the `enum layers` order). The Sofle keymap is the source of truth: port its changes here, then keep `readme.md` in sync. No layer colours on the underglow: a strip can't show per-key hints, so they were removed.
