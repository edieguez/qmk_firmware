# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

`keyboards/lily58cat/` is a personal QMK keyboard for the user's physically owned **stock Lily58** (rev1 PCB, ATmega32u4 Pro Micro with the Caterina bootloader, 6+6 underglow LEDs, two 128x32 OLEDs, no encoders). It is a port of `keyboards/soflecat/` (the user's Sofle on macOS), not a copy: macOS shortcuts were translated or dropped, and several things were redesigned after testing on the real board. `keyboard.json` started from `keyboards/lily58/rev1/`; its `keyboard_name`/`manufacturer`/`maintainer` ("Lily58"/"liliums") stay upstream's on purpose. Don't attribute the hardware to the user.

**The keyboard-level source file name is load-bearing.** `builddefs/build_keyboard.mk` only compiles a keyboard-level `.c` whose name matches the folder, and gives no error when it doesn't. Without `lily58cat.c`, the OLED status screen, the bongocat, the keylog and the RGB effect keys would silently stop working. If the folder is ever renamed, rename the file in the same commit. See `keyboards/soflecat/CLAUDE.md` for the time this bit the Sofle.

## Build & flash

Two keymaps from one source. Since 2026-12-09 the layout is the **Sofle's Miryoku layout** (`keyboards/soflecat/keymaps/miryoku`, the source of truth; its `miryoku-guide.html` describes it): traditional QWERTY, Miryoku's vi layers (Nav, Num, Sym, Fun, Media), home row mods Option/Alt, Ctrl, Cmd/Super, Shift from the pinky (the same keycodes on both OSes), Right Alt held on X and `.`, `` ` ~ `` and `= +` on the outer left column, Nav's Shift+Enter and word-delete thumbs, Backspace repeat, Mute/Play on the inner keys, the Sofle's Miryoku status screen. Left out from the Sofle: macros, the Adjust layer (fixed tapping terms, underglow from Media), the knob actions and the Mouse layer's Inertia mode. The Mouse layer itself (Miryoku vi, Miryoku's speeds, `MOUSEKEY_ENABLE` in both keymaps' `rules.mk`) was added on 2026-12-09, paid for by keeping only plain colour and rainbow mood on the underglow. The Sofle's outer thumbs become Screenshot on `4,1` (a tap dance on macOS, Print Screen on Linux) and Globe on `9,1` (Super on Linux). `default` is for Linux with US International; `macos` is for a Mac whose input source is U.S. International – PC: `keymaps/macos/keymap.c` only defines `LILY58CAT_MACOS` and includes `../default/keymap.c`, and every OS-specific key is a macro in the single `#ifdef LILY58CAT_MACOS` block at the top of it (clipboard, Home/End, brightness, screenshot, Globe/Super, word delete, zoom reset, Emoji/Insert, Mission Control, Launchpad, Lock/Scroll Lock, Pause, Menu), plus the macOS-only code: the screenshot dance, Globe, the Spanish sequences (Linux gets ñ ü ¿ ¡ from AltGr natively) and a slower Caps Lock release. `keymaps/macos/config.h` includes `../default/config.h`, because only the building keymap's own config is read. The earlier layouts are in git history. `keymaps/default/readme.md` is the user's guide. Its `config.h` sets `QUICK_TAP_TERM_PER_KEY` for `get_quick_tap_term()` (layer thumbs except Backspace, Miryoku's `QUICK_TAP_TERM 0`), guarded by an `#error` in `keymap.c` because a missing define fails silently. The keyboard-level `config.h`, `rules.mk`, `lily58cat.c` and `lib/` are shared.

```bash
qmk compile -kb lily58cat -km default   # Linux
qmk compile -kb lily58cat -km macos     # macOS
qmk flash   -kb lily58cat -km default   # press reset on the half when avrdude waits; repeat for the other half
```

If `qmk flash` waits forever although the bootloader shows up (`1b4f:9205` in `journalctl -k`) and no `ttyACM` appears, the running kernel's modules are missing after a system update (`uname -r` not in `/lib/modules`): `cdc_acm` can't load. Reboot.

No `CONVERT_TO`: this is a real AVR Pro Micro. The user flashes the board themselves. Compile and hand over the command, then wait for their test result. Bootmagic: hold `0,0` (`` ` ~ ``) while plugging in the left half, or `5,0` (`-`) for the right half. There's no `QK_BOOT` key on purpose.

## Flash budget (28,672 B, 97–100% used depending on the compiler)

Every feature has to earn its bytes. Measure before and after each change. `qmk compile` prints the size, and `avr-size .build/lily58cat_default.elf` gives RAM (data+bss, about 1.3 KB of 2.5 KB; the OLED buffer is 512 B of that). Only a few hundred bytes are left, so any new feature has to replace something.

**The size depends on which avr-gcc builds it.** With the Sofle layout and the Lily58 logo instead of the bongocat (2026-12-09), measured on the Mac with Homebrew `avr-gcc@8` 8.5.0, the biggest-output compiler: Linux 27,302 B (1,370 free), macOS 27,684 B (988 free); RAM 1.3 KB. With the Mouse layer, the stock logo and only plain colour and mood: **Linux 28,184 B (488 free), macOS 28,554 B (118 free)**. Then trimmed to **macOS 27,486 B (1,186 free), Linux 27,140 B (1,532 free)** with no behaviour change: `LAYER_STATE_8BIT` and `NO_ACTION_ONESHOT` (keymap `config.h`; adding a one-shot key or an 8th layer means removing them) and the font cut to glyphs 0x20-0xd0 (`OLED_FONT_START`/`OLED_FONT_END`; a glyph above 0xd0 means restoring it from git history). Kept in reserve: `override CIE1931_CURVE := no` in `rules.mk` saves 268 B but makes the underglow's brightness steps linear. That's the build machine now; anything that fits with avr-gcc 8 fits with the Linux machine's avr-gcc 16. Older figures: The Miryoku layout measured 28,102 B (570 free) for Linux and 28,144 B (528 free) for macOS on 2026-12-06 with avr-gcc 16.2.0 on the Linux machine, where the old Linux layout measured 27,914 B; with the OLED redesign (layer names, Miryoku logo, keylog moved 2 px, about +210 B) it is 28,312 B (360 free) and 28,354 B (318 free). Older figures, for the old layouts: Measured on 2026-11-15 (the toolchain the user normally builds with): Linux 27,914 B, macOS 28,184 B. Measured on 2026-11-17 on the Mac with Homebrew `avr-gcc@8` 8.5.0 (keg-only; it has to be put on `PATH` with `export PATH="/opt/homebrew/opt/avr-gcc@8/bin:/opt/homebrew/opt/avr-binutils/bin:$PATH"`): Linux 28,562 B (110 free), **macOS 28,834 B, 162 B over, the build fails `check-size`**. Compare sizes only between builds from the same compiler, and don't flash a Lily58 hex from a build that failed the size check.

Approximate costs measured on this build:

| Feature | Flash |
|---|---|
| Home row mod tuning (Chordal/Permissive/Flow Tap/Speculative Hold) | ~2.2 KB |
| Tap dance + Caps Word | ~1.5 KB |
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

- **Underglow:** a strip of 6 WS2812 per half, each on its own half's D3. It isn't chained through the TRRS cable. Config: `led_count: 12`, `split_count: [6, 6]`. On this checkout that needs upstream's rgblight fix #26481 (`Fix out-of-range LED writes on split keyboards in rgblight`, cherry-picked from `develop`). Without it the right half writes past its LED buffer and the halves misbehave. When rebasing onto an upstream `master` that already contains the fix, drop the cherry-pick.
- **Upstream files stay untouched; workarounds for QMK bugs live in this folder.** The only exception is the #26481 cherry-pick above, which is upstream's own commit.
  - **Boot colour sync** (`housekeeping_task_kb` in `lily58cat.c`): the USB half is USB-suspended at power-up, so its first sync says "off". The other half drops colour updates while off, and turning on only syncs the mode, so it woke with its own stale colour. Fix: on every off-to-on change, the USB half also flags the colour as changed. It reads QMK's internal `rgblight_status`, so a rename upstream would break the build.
  - **AVR shared-memory lock** (`split_lock.c`, enabled from `rules.mk` with `PLATFORM_SUPPORTS_SYNCHRONIZATION`): on AVR `split_shared_memory_lock()` is a no-op, so a sync arriving between a slave handler's copy and its flag clear was lost.
- **rgblight speed:** the speed setting does nothing for breathing/mood/swirl (only plain colour and rainbow mood are enabled now; the effect tables in `lily58cat.c` follow `keyboard.json`'s animations). Each effect is several modes that differ only in speed (and in direction for swirl). `lily58cat.c` takes over `UG_NEXT/UG_PREV` (jump between effects) and `UG_SPDU/UG_SPDD` (step through that effect's variants) in `process_record_kb`.
- **Host layout is US International** (`setxkbmap`: `us`, variant `intl`):
  - **Right Alt is AltGr**, so the Alt home row mod on `;` sends **Left Alt** (`HM_SCLN`). Otherwise RAlt+Tab is a plain Tab. AltGr itself is held on X and `.` (`AG_X`, `AG_DOT`).
  - **`` ` `` and `~` are dead keys**, so the `0,0` key (`GRV_TILD`: `` ` ``, `~` with Shift) and Alt+`'` send the symbol followed by a space (`tap_dead_key()` in `keymap.c`). Key Overrides can't send two keys, which is why they were dropped. On Num/Sym, `` ` ``, `~` and `^` are plain Miryoku keys on purpose (the user chose that): they wait for Space.
  - **ñ/¿/¡/ü** come from AltGr (hold X or `.`) + N, /, 1, Y.
  - `'` is still a dead key on BASE, so á é í ó ú work natively.
- **Second OLED:** the stock Lily58 logo, as the stock firmware shows it (glyphs 0x80-0xd4 of `keyboards/lily58/lib/glcdfont_lily.c`, rows 0-2) but stored as a raw 3x126 bitmap (378 B), since this font uses those glyph slots for the status icons; written with `oled_write_raw_P()` under `OLED_ROTATION_180`. The bongocat and WPM are gone. The font's 0x80+ glyphs hold the status-screen icons (from splitkb/aurora/sofle_v2) and Miryoku's seal (0x80-0x84, 0xa0-0xa4, 0xc0-0xc4, 0x94-0x98); 0x99-0x9c (the old WORD) are unused.
- **Master OLED:** the Sofle's Miryoku status screen, laid out on 8 px rows so most of it is plain text and needs no frame buffer (the Sofle composes into a 512 B one; the Lily can't spare the RAM): seal or layer icon on rows 0-3 (icons drawn pixel by pixel from `layer_icons`, same drawings as the Sofle's), Cmd/Alt and Ctrl/Shift icons on rows 5-8, Caps Lock/Caps Word icons on rows 9-10 (raw 12x16 bitmaps in the Lily's Ctrl/Shift icon shapes), the 20-character keylog on rows 12-15. Rows 4 and 11 blank: 10 px gaps, 2 px between the icon pairs.

## Editing the layout

- **Key references use matrix `[row,col]`** from `keyboard.json`. Left rows are 0–4, right rows 5–9, and column 0 is the outer edge on both halves. Row 4/9 holds the inner key (`col 5`) and the thumbs (`col 4` = big resting key, out to `col 1`; the Lily has no `4,0`/`9,0`). The user reviews and requests changes in this notation.

  ```
  │ 0,0 │ 0,1 │ 0,2 │ 0,3 │ 0,4 │ 0,5 │             │ 5,5 │ 5,4 │ 5,3 │ 5,2 │ 5,1 │ 5,0 │
  │ 1,0 │ 1,1 │ 1,2 │ 1,3 │ 1,4 │ 1,5 │             │ 6,5 │ 6,4 │ 6,3 │ 6,2 │ 6,1 │ 6,0 │
  │ 2,0 │ 2,1 │ 2,2 │ 2,3 │ 2,4 │ 2,5 │             │ 7,5 │ 7,4 │ 7,3 │ 7,2 │ 7,1 │ 7,0 │
  │ 3,0 │ 3,1 │ 3,2 │ 3,3 │ 3,4 │ 3,5 │ 4,5 │ │ 9,5 │ 8,5 │ 8,4 │ 8,3 │ 8,2 │ 8,1 │ 8,0 │
                    │ 4,1 │ 4,2 │ 4,3 │ 4,4 │ │ 9,4 │ 9,3 │ 9,2 │ 9,1 │
  BASE today:       │Shot │Esc/ │Spc/ │ Tab │ │Ent/ │Bsp/ │Del/ │Globe│
                    │     │Media│ Nav │     │ │ Sym │ Num │ Fun │     │
  ```
- Keep the ASCII-art comment above each layer in `keymap.c` in sync with the `LAYOUT(...)`.
- `chordal_hold_layout` marks every thumb and inner key `'*'`. Keep it that way, or same-side chords like Ctrl+Space settle as taps.
- Per-key tap-hold exceptions (`get_tapping_term`, `get_permissive_hold`, `get_flow_tap_term`, `get_speculative_hold`) apply to Shift and Cmd/Super (`HM_F`, `HM_J`, `HM_D`, `HM_K`). Permissive Hold on them only counts after `PERMISSIVE_HOLD_MIN_MS` (120 ms, keymap `config.h`), so a fast "fi" stays "fi". Measured additions that would fit the freed flash, and other home row mod options, are under "To review later" in `keyboards/soflecat/miryoku-plan.md`.
- Layers: Base, Nav (`4,3`), Num (`9,3`), Media (`4,2`), Sym (`9,4`), Fun (`9,2`). The master OLED shows the layer's icon (`layer_icons` in `lily58cat.c`, which must follow the `enum layers` order). The Sofle keymap is the source of truth: port its changes here, then keep `readme.md` in sync. No layer colours on the underglow: a strip can't show per-key hints, so they were removed.
