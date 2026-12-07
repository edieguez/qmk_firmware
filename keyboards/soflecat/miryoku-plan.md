# Miryoku on the Sofle

Plan for a Miryoku keymap on the Sofle, started 2026-12-06. It's a **second keymap**
(`keymaps/miryoku`); the current layout (`keymaps/default`) stays as it is and keeps
building. Positions are matrix `[row,col]`, as in `CLAUDE.md`.

## Where it stands

- **Done and tested:** steps 1 and 2 (plain Miryoku, committed as `e1faef303d`).
- **Done, not yet flashed:** step 3, the Lily58's macOS layout plus the default Sofle
  keymap's keys around it.
- Everything after step 3 is a proposal. Decide each customization before building it.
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
2. **Plain Miryoku** — done, to be tested.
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
3. **The Lily58's macOS layout** — done, to be tested.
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
   - Home row mods switched to Miryoku's default order, Cmd Opt Ctrl Shift from the pinky
     (the Lily58 keeps Ctrl Opt Cmd Shift). The Shift/Cmd tuning follows the modifiers to
     A and `;`; Adjust's term selectors on A S D F follow the new order.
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
4. **Customizations**, picked one at a time from the lists below.

## Target layout (proposal)

The goal is the same layout as the Lily58's Miryoku (`keyboards/lily58cat/`, the `macos`
keymap), so both boards share muscle memory, with the Sofle's extra keys keeping its own
features.

### Base

```text
│ Esc │  1  │  2  │  3  │  4  │  5  │             │  6  │  7  │  8  │  9  │  0  │  -  │
│ Tab │  Q  │  W  │  E  │  R  │  T  │             │  Y  │  U  │  I  │  O  │  P  │  \  │
│CW/Cp│A/Cmd│S/Opt│D/Ctl│F/Sft│  G  │             │  H  │J/Sft│K/Ctl│L/Opt│;/Cmd│  '  │
│  [  │  Z  │X/ROp│  C  │  V  │  B  │Mute │ │Play │  N  │  M  │  ,  │./ROp│  /  │  ]  │
            │Mac1 │Shot │Esc/ │Spc/ │Tab/ │ │Ent/ │Bsp/ │Del/ │Globe│Mac2 │
            │     │     │Media│ Nav │Mouse│ │ Sym │ Num │ Fun │     │     │
```

- Miryoku's thumbs on the same positions as on the Lily.
- Home row mods in Miryoku's default order, Cmd Opt Ctrl Shift from the pinky (chosen
  2026-12-06; the Lily's macOS keymap swaps Cmd and Ctrl).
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
| Nav (`4,3`) | Miryoku vi: clipboard, arrows on H J K L, Caps Word, line start, PgDn, PgUp, line end, Ins | Right knob jumps by word |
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
| Media | — | Selected tapping term |
| Fun | Zoom | — |

## Features to bring over

Features of the default keymap (and the Lily58) that plain Miryoku lacks:

| # | Feature | Fit in Miryoku |
| --- | --- | --- |
| 1 | Tap-hold tuning: Chordal Hold; Permissive Hold, Flow Tap exemption and Speculative Hold on Shift/Cmd; +150 ms on those | Follows the modifiers: F J (Shift) and A ; (Cmd) |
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

Plain Miryoku things to reconsider when customizing:

- **Auto Shift** is on (numbers and symbols, not letters). Auto Shift was set aside for
  the default keymap (`qmk-ideas-survey.md`).
- **`QUICK_TAP_TERM 0`** applies to every key, home row mods too. The Lily limits it to
  the layer thumbs.
- **No per-key tap-hold tuning**: the home row mods are plain 200 ms mod-taps, without
  Chordal Hold or Permissive Hold.
- **Button layer** on Z and `/` held: more tap-holds on letters.
- **Extra** is QWERTY, the same as Base; **Tap** has no way back but unplugging.
- **Out Auto** on Media does nothing on a wired board.

## Open questions

1. Outer thumbs: option A or B?
2. The Mac's input source: U.S. (ABC) or U.S. International – PC? It decides how Sym's
   `` ` `` `~` `^` and the `~`/`` ` `` overrides behave.
3. Keep or drop Miryoku's Button layer, layer locks and Boot key?
4. Keep Shift+Enter and Option+Backspace on Nav's thumbs?
5. Which branch the work goes on (see the hand-off notes in the repository's `CLAUDE.md`).
