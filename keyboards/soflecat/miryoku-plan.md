# Miryoku on the Sofle

Plan for a Miryoku keymap on the Sofle, started 2026-12-06. It's a **second keymap**
(`keymaps/miryoku`); the current layout (`keymaps/default`) stays as it is and keeps
building. Positions are matrix `[row,col]`, as in `CLAUDE.md`.

## Where it stands

- **Done and tested:** steps 1 and 2 (plain Miryoku, `e1faef303d`).
- **Done and committed:** step 3, the Lily58's macOS layout plus the default Sofle
  keymap's keys around it (`1b454adeb5`, home row order `95f3a9a14f`). The home row
  order isn't tested on the board yet.
- **Done, not yet tested on the board:** steps 4–10.
- Still to do: see "Pending".
- The Mac's input source is **U.S. International – PC** (checked 2026-12-06): `` ` `` `~`
  `'` `"` `^` are dead keys.

## Steps

One step at a time: implement, compile, flash, test, commit.

1. **Board settings shared by both keymaps** — done. `lib/` (bongocat, font), the split,
   OLED and RGB defines (`config.h`) and `CONVERT_TO`, `WPM_ENABLE` and the bongocat
   source (`rules.mk`) moved from `keymaps/default/` to the keyboard folder. The default
   keymap's `.uf2` was byte-identical before and after. `soflecat.c` got a weak
   `oled_render_layer_user()` hook so a keymap can draw its own layer indicator, and
   the indicator now counts the default layer (`layer_state | default_layer_state`);
   neither changes the default keymap's behaviour.
2. **Plain Miryoku** — done, tested.
   - `qmk compile -kb soflecat -km miryoku`, flash `soflecat_miryoku.uf2` on both halves.
   - Miryoku QMK (`manna-harbour/miryoku_qmk`, branch `miryoku`, `a014046`) with
     `MIRYOKU_ALPHAS=QWERTY`, `MIRYOKU_TAP=QWERTY`, `MIRYOKU_CLIPBOARD=MAC`; everything
     else is Miryoku's default.
   - Keys where Miryoku's own Sofle mapping puts them: the 3x5 blocks on columns 1–5
     of rows 1–3 and 6–8, thumbs on `4,2`–`4,4` and `9,4`–`9,2`. The number row, the
     outer columns, the knob clicks and the outer thumbs `4,0`, `4,1`, `9,1`, `9,0`
     do nothing.
   - Only changes from Miryoku's source: QMK's renamed keycodes (`RGB_*` → `RM_*`,
     `KC_MS_*`/`KC_WH_*`/`KC_BTN*` → `MS_*`), the array form of `key_overrides`, and no
     `IGNORE_MOD_TAP_INTERRUPT` (now QMK's default; the define is rejected).
   - Verified by building Miryoku's real source as a throwaway keymap and comparing the
     compiled `keymaps` array: identical.
   - The board-level features keep working: OLED status (layer names instead of icons,
     mods, Caps/Word, keylog, RGB messages), bongocat, RGB effects, sleep, stuck-suspend
     recovery. The knobs fall back to QMK's default, volume on both.
   - Not in this keymap: everything listed under "Features to bring over".
3. **The Lily58's macOS layout** — done.
   - The 3x5 blocks, the inner thumbs and the layers Nav, Num, Media, Sym and Fun are
     lily58cat's `macos` keymap: traditional QWERTY, home row mods (changed later, see below),
     Right Option on X and `.`, Miryoku's vi layers, plain Tab on `4,4` (no Mouse), no
     Button, Extra or Tap layers, no layer locks, no Boot key. Checked against the
     compiled Lily58 `macos` keymap position by position: identical except Media's RGB
     keys (`UG_*` there, `RM_*` here for RGB Matrix).
   - The keys Miryoku leaves blank on BASE get the default Sofle keymap's: number row,
     outer columns (Caps dance, `[`, `]`, `\`, `'`, `-`), Mute/Play on the knob clicks,
     macro slots on `4,0`/`4,1`, Screenshot dance on `9,1`, Adjust on `9,0`. The
     Adjust layer is the default keymap's (RGB, Mission Control, Dictation, DND,
     tapping-term tuning). The knobs do what they do there on Base and Adjust.
   - From the Lily58 too: Shift+Esc → `~` and Option+' → `` ` `` followed by a Space
     (dead keys), the Caps dance, the tap-hold tuning with `QUICK_TAP_TERM 0` on the
     layer thumbs only.
   - Spanish as on the Lily58: hold Right Option (X or `.`) + N, Y, `/`, 1 for ñ ü ¿ ¡.
     The Mac layout's Option keys are Mac-style (Option+N dead, Option+Y ¥, Option+/ ÷),
     so the keymap sends `~`+n, `"`+u and Option+Shift+/; Option+1 is ¡ natively.
   - Home row mods switched to Miryoku's default order, then to Option Ctrl Cmd Shift
     (step 8).
   - Mouse layer added on the Tab thumb `4,4` (`MOU_TAB`): Miryoku's vi Mouse layer with the
     Lily58's dead left-hand keys, and Miryoku's mouse-key speed settings. Not on the Lily58.
   - Backspace thumb: tap, then hold to auto-repeat, as in the earlier layouts (the
     other layer thumbs keep Miryoku's `QUICK_TAP_TERM 0`).
   - Key repeat on letters needs macOS's accent popup off:
     `defaults write -g ApplePressAndHoldEnabled -bool false`.
   - From the default keymap: the tapping terms are per modifier and runtime, in the
     same EEPROM block, so both keymaps share the saved terms and macros.
   - Not on BASE any more: Globe (the Lily58 has it on `9,1`, the Sofle's Screenshot
     is there) and the Lily58's `=` on the inner key (Mute here; `=` is on Num).
4. **Knob actions per layer** — done, to be tested. The knob opposite the thumb holding
   the layer: Nav's right knob jumps by word (Option+Left/Right), Mouse's right knob
   scrolls (clockwise down), Fun's left knob zooms (Cmd+- / Cmd+=) and its click
   resets the zoom (Cmd+0). Base and Adjust as before; the other layers fall through
   to Base (brightness, volume).
5. **Customizations**, picked one at a time from "Pending".
6. **Globe on `9,0`** — done, to be tested. Tap for Globe, hold for Adjust
   (`GLB_ADJ`, `LT(_ADJUST, KC_F24)`; the tap is replaced by the Globe consumer usage,
   F24 is never sent, macros skip it). Permissive Hold on it, so an Adjust key pressed
   and released while it's held counts without waiting the tapping term.
7. **Status screen and layer lights** — done, to be tested.
   - Master OLED (`render_status_miryoku()` in `soflecat.c`, on with
     `SOFLECAT_OLED_MIRYOKU` in the keymap's `config.h`): Miryoku's logo on Base (30x30,
     the Lily58's glyphs as a bitmap), or the held layer's name centred on a lit block
     of the same size (`oled_layer_name_user()` in the keymap); Cmd/Alt and Ctrl/Shift
     icons; CAPS, WORD; a 20-character keylog on 4 rows. Composed pixel by pixel, so
     the gaps are even: 6 px between blocks, 4 between CAPS and WORD. The default
     keymap's screen is unchanged (its `.uf2` is byte-identical to before the Miryoku
     work).
   - RGB: the keys that do something on the held layer lit, one colour per layer (Nav
     cyan, Mouse yellow, Media magenta, Num blue, Sym purple, Fun green, Adjust orange),
     the rest dark; Adjust keeps the running effect around its keys.
8. **Home row mods Option Ctrl Cmd Shift** from the pinky — done, to be tested. The
   default Sofle keymap's order (replaces Miryoku's, step 3). The Shift/Cmd tuning is
   back on F J D K, Adjust's selectors on A S D F are Alt/Ctrl/Cmd/Shift again, and the
   layers' plain mods follow. `;` sends Left Option, so Right Option stays the Spanish
   key on X and `.` only.
9. **Nav's right thumbs** — done, to be tested. Shift+Enter, Option+Backspace and
   Option+Delete instead of Miryoku's plain Enter, Backspace and Delete: the default
   keymap's Lower keys (backlog item 11), plus word delete forward. Plain Backspace
   repeats from Base (tap, then hold).
10. **Mac keys for PC ones; smoother mouse** — done, to be tested.
    - Nav's Insert is the emoji picker (Ctrl+Cmd+Space); Fun's Scroll Lock and Pause
      are Mission Control and Launchpad; Fun's Menu thumb `4,2` locks the screen
      (Ctrl+Cmd+Q).
    - Mouse keys in QMK's Inertia mode (the pointer accelerates on a curve and glides
      to a stop) instead of Miryoku's settings: delay 150 ms, 16 ms frames, max speed
      24, 32 frames to full speed, friction 24. Starting points; tune in `config.h`.
      The wheel keeps no delay.
11. **Interactive guide** — `miryoku-guide.html` (open it in a browser): every layer on a
    clickable board, key details, search, knobs, the Spanish keys, macros and the
    screen. Generated from `keymap.c` and `keyboard.json` by `guide/gen_guide.py`
    (template in `guide/template.html`); rerun it after a keymap change.

## Pending

1. ~~Globe key~~ — done (step 6): tap `9,0`.
2. ~~Outer thumbs~~ — decided 2026-12-06: they stay as they are (macros `4,0`/`4,1`,
   Screenshot `9,1`, Globe/Adjust `9,0`). Option A below is dropped.
3. ~~Adjust folded into Media and Fun~~ — dropped 2026-12-06: Adjust stays its own layer,
   held on `9,0`. The Media extras and the Media/Fun knob proposals below don't apply.
4. ~~Layer lights~~ — done (step 7).
5. ~~Miryoku logo on Base~~ — done (step 7).
6. ~~Shift+Enter and Option+Backspace on Nav's thumbs~~ — done (step 9).
7. **Make Miryoku the only Sofle keymap**: drop `keymaps/default`, rewrite
   `cheatsheet.md` for this layout.
8. **One firmware for Mac and Linux** — backlog item 9 in `lessons-from-lily58cat.md`.
9. ~~Lily58 alignment~~ — dropped 2026-12-06: the Lily58 keeps its order and has no
   Backspace repeat.
10. **To review later** (suggested 2026-12-06 for the MacBook, not decided):
    - **Stuck-sleep recovery** (backlog item 15 in `lessons-from-lily58cat.md`): every
      Mac sleep over 60 s resets the board once and the Mac half-wakes for about 45 s
      (`USB2_plug` DarkWake), battery drain on a laptop. Reset only when USB is really
      stuck, judging from the ChibiOS USB driver state. Shared by both keymaps.
    - **Dead keys while coding**: on U.S. International – PC, `'` and `"` wait for the
      next letter (`'e'` gives `é'`). Options: keep it; make the outer `'` send `'` +
      Space like Shift+Esc does for `~`, with á é í ó ú moved to Right Option + vowel;
      or switch the Mac to plain U.S. (ABC) and get all Spanish characters from Right
      Option.
    - **Boot key on Adjust**, double tap to enter the bootloader, so a half can be
      flashed without the reset button.
    - **Window tiling**: macOS 15's tiling shortcuts mostly need Globe held as a
      modifier, which the Globe tap on `9,0` likely can't do. Test on the Mac first.

## Target layout (proposal)

The goal is the same layout as the Lily58's Miryoku (`keyboards/lily58cat/`, the `macos`
keymap), so both boards share muscle memory, with the Sofle's extra keys keeping its own
features.

### Base

```text
│ Esc │  1  │  2  │  3  │  4  │  5  │             │  6  │  7  │  8  │  9  │  0  │  -  │
│ Tab │  Q  │  W  │  E  │  R  │  T  │             │  Y  │  U  │  I  │  O  │  P  │  \  │
│CW/Cp│A/Opt│S/Ctl│D/Cmd│F/Sft│  G  │             │  H  │J/Sft│K/Cmd│L/Ctl│;/Opt│  '  │
│  [  │  Z  │X/ROp│  C  │  V  │  B  │Mute │ │Play │  N  │  M  │  ,  │./ROp│  /  │  ]  │
            │Mac1 │Shot │Esc/ │Spc/ │Tab/ │ │Ent/ │Bsp/ │Del/ │Globe│Mac2 │
            │     │     │Media│ Nav │Mouse│ │ Sym │ Num │ Fun │     │     │
```

- Miryoku's thumbs on the same positions as on the Lily.
- Home row mods Option Ctrl Cmd Shift from the pinky (chosen 2026-12-06, the default
  Sofle keymap's order).
- Traditional QWERTY: `;` on the home row and `'` on the outer column, as on the Lily.
  Plain Miryoku has `'` on the home row.
- Number row, outer columns, `2,0` Caps tap dance and knob clicks as in the default
  keymap.
- Outer thumbs, option A (as on the Lily): `4,1` Screenshot, `9,1` Globe, `4,0`/`9,0`
  macro slots. Option B (as on the Sofle today): `4,0`/`4,1` macros, `9,1` Screenshot,
  `9,0` Globe.

### Layers

| Layer (thumb) | Keys | Sofle extras |
| --- | --- | --- |
| Nav (`4,3`) | Miryoku vi: clipboard, arrows on H J K L, Caps Word, line start, PgDn, PgUp, line end, Ins | Right knob jumps by word; Shift+Enter, Option+Backspace, Option+Delete on the right thumbs |
| Mouse (`4,4`) | Miryoku vi: clipboard, pointer, wheel, buttons | Right knob scrolls |
| Media (`4,2`) | RGB, Prev/Vol/Next, Stop/Play/Mute, screen brightness on `;` and `/` | Takes over Adjust (below) |
| Num (`9,3`) | Miryoku | — |
| Sym (`9,4`) | Miryoku | — |
| Fun (`9,2`) | Miryoku | Left knob zooms, click resets; Mission Control, Launchpad, Dictation, DND on `0,1`–`0,4` |

Media's extras: RGB decrements on `8,5`–`8,2` under the increments, speed on `6,0`/`8,0`;
tapping-term tuning with the selectors on the number row above each home row mod
(`5,4` Shift, `5,3` Ctrl, `5,2` Opt, `5,1` Cmd), `5,5` show, `5,0` reset, right knob
steps. Lower, Upper and Adjust go away in this keymap: Lower's keys move to Nav, the
thumbs and ñ ü ¿ ¡ (item 7 below), Upper's to Fun, Adjust's to Media and Fun.

### Knobs

| Layer | Left knob | Right knob |
| --- | --- | --- |
| Base | Screen brightness (F14/F15) | Volume |
| Nav | — | Word jump |
| Mouse | — | Scroll |
| Media | — | Selected tapping term (only if Adjust is folded in, pending 3) |
| Fun | Zoom | — |

## Features to bring over

Features of the default keymap (and the Lily58) that plain Miryoku lacks:

| # | Feature | Fit in Miryoku |
| --- | --- | --- |
| 1 | Tap-hold tuning: Chordal Hold; Permissive Hold, Flow Tap exemption and Speculative Hold on Shift/Cmd; +150 ms on those | F J (Shift) and D K (Cmd) |
| 2 | Tapping term per modifier, set with the knob and saved to EEPROM | Media + right knob; the EEPROM block can stay as is |
| 3 | Two recorded macro slots | Outer thumbs |
| 4 | Caps Word / Caps Lock tap dance | `2,0`; Miryoku's Caps Word on Nav stays too |
| 5 | Screenshot tap dance | Outer thumb |
| 6 | Globe key | Outer thumb |
| 7 | ñ ü ¿ ¡ | Hold X (Right Option) + N, Y, `/`, or hold `.` + 1: the Lily's Linux AltGr gesture, sent with the Option dead-key code |
| 8 | Shift+Esc → `~`, Option+' → `` ` `` | Outer Esc and `'` only |
| 9 | Knob actions per layer | See Knobs |
| 10 | Layer light overlay | One colour per layer; `U_NA` keys dark |
| 11 | OLED layer display | Layer names done in step 2; Miryoku logo on Base as on the Lily |
| 12 | Line start/end as Cmd+Left/Right | Nav's Home/End |
| 13 | Mission Control, Dictation, Do Not Disturb | Fun's number row |
| 14 | Lower's one-handed Shift+Enter and Option+Backspace | Optional, on Nav's thumbs |
| 15 | Number row, outer columns, extra thumbs | Outside Miryoku's 36 keys |

## Open questions

None.

Answered: Nav's thumbs are Shift+Enter, Option+Backspace, Option+Delete; the Mac's input source is U.S. International – PC; Miryoku's Button, Extra
and Tap layers, layer locks and Boot key are dropped (Auto Shift too); the work goes on
the `miryoku` branch.
