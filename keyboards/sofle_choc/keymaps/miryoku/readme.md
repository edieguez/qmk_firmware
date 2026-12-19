# Sofle Choc Miryoku (QWERTY): a guide

Miryoku with traditional QWERTY letters on a Sofle Choc, for macOS with the U.S.
International – PC input source. The same layout as `keyboards/lily58/keymaps/miryoku`, plus
the Sofle's knobs, fifth thumbs, Adjust layer, macros and per-key lights. Each thumb key does
one thing when tapped and switches to a layer when held. The interactive guide,
`miryoku-guide.html` in this folder, shows every layer and key.

```bash
qmk compile -kb sofle_choc -km miryoku
cp sofle_choc_miryoku.uf2 /Volumes/RPI-RP2/   # on each half, after double-tapping reset
```

## The one rule

**Hold a thumb on one hand, and the layer appears under the other hand.**

| Hold (left thumb) | Layer under the right hand | Hold (right thumb) | Layer under the left hand |
| --- | --- | --- | --- |
| Esc thumb `4,2` | **MEDIA**: lights, volume, tracks | Enter thumb `9,4` | **SYM**: symbols |
| Space thumb `4,3` | **NAV**: arrows, clipboard, line start/end | Backspace thumb `9,3` | **NUM**: numpad |
| Tab thumb `4,4` | **MOUSE**: pointer, wheel, clicks | Delete thumb `9,2` | **FUN**: F1 to F12 |
| | | Globe thumb `9,0` | **ADJUST**: lights, Mac keys, tapping terms |

A tap is the key printed on the thumb. The hand holding the thumb gets plain modifiers on
its home row (Option, Ctrl, Cmd, Shift from the pinky) and Right Option on X or `.`. Keys
outside Miryoku's 36 work on every layer.

## Base

```text
│ ` ~ │  1  │  2  │  3  │  4  │  5  │               │  6  │  7  │  8  │  9  │  0  │  -  │
│ = + │  Q  │  W  │  E  │  R  │  T  │               │  Y  │  U  │  I  │  O  │  P  │  \  │
│Caps │A/Opt│S/Ctl│D/Cmd│F/Sft│  G  │               │  H  │J/Sft│K/Cmd│L/Ctl│;/Opt│  '  │
│  [  │  Z  │X/ROp│  C  │  V  │  B  │Mute │   │Play │  N  │  M  │  ,  │./ROp│  /  │  ]  │
            │Mac1 │Mac2 │Esc/ │Spc/ │Tab/ │   │Ent/ │Bsp/ │Del/ │Shot │Glb/ │
            │     │     │Media│ Nav │Mouse│   │ Sym │ Num │ Fun │     │ Adj │
```

- **Home row mods:** hold A S D F (and J K L ;) for Option, Ctrl, Cmd, Shift. Shift and Cmd
  are tuned for fast chords and instant clicks; Shift or Cmd plus a symbol or digit on the
  other hand acts at once.
- **`` ` ~ ``** (`0,0`): backtick, with Shift tilde, typed at once with a Space after it (they
  are dead keys on U.S. International). Option+`'` is a backtick too.
- **`= +`** (`1,0`), **Caps** (`2,0`): tap for Caps Word (on at once), double tap for Caps Lock.
- **Macro 1 and 2** (`4,0`, `4,1`): double tap to type the recorded macro (hold F or J too for
  the recorded pace); hold ½ s to record, press again to save. Any key stops playback.
- **Shot** (`9,1`): tap for an area, double tap for the whole screen, hold for the capture
  panel. **Globe** (`9,0`) on tap, Adjust on hold.
- **Backspace** repeats on tap, then hold. The other layer thumbs open their layer instead.

## Spanish

Hold X or `.` (Right Option) and tap N for ñ, Y for ü, `/` for ¿, 1 for ¡; add Shift or Caps
Word for capitals. Accents: `'` then a vowel gives á é í ó ú.

## Layers

| Layer | Keys |
| --- | --- |
| **NAV** | Clipboard on the top row, arrows on H J K L, Caps Word on `;`, line start/PgDn/PgUp/line end on the bottom row and the emoji picker. Right thumbs: Shift+Enter, word delete back, word delete forward. |
| **NUM** | `[789]`, `;456=`, `` `123\ ``, with `. 0 -` on the left thumbs. |
| **SYM** | The shifted Num layer, `( ) _` on the thumbs. `` ` ``, `~`, `^` are dead keys here: Space after them. |
| **FUN** | F1–F12 in the numpad shape; area screenshot, Mission Control, Launchpad beside them; Lock screen, Space, Tab on the thumbs. |
| **MOUSE** | Pointer on H J K L (accelerates and glides), wheel below, clicks on the right thumbs (right click, click, middle), clipboard on the top row. |
| **MEDIA** | Lights on the top row (Effect+, Hue+, Sat+, Brightness+, on/off), previous/volume/next on H J K L, screen brightness on `;` and `/`, Stop/Play/Mute on the thumbs. |
| **ADJUST** | Light controls (on/off, effect, hue, saturation, brightness, speed), Mission Control, Dictation; tapping terms: tap A S D F for Option/Ctrl/Cmd/Shift, turn the left knob, G shows all four, B resets. |

## Knobs

| Layer | Left knob | Right knob |
| --- | --- | --- |
| Base | Screen brightness; click Mute | Volume; click Play/pause |
| Nav | — | Word jump |
| Mouse | — | Scroll |
| Fun | Zoom; click resets it | — |
| Adjust | Selected tapping term; click Do Not Disturb | Previous/next track |

Where a layer has no action, the knob does its Base job.

## Screens and lights

- **Left screen:** Miryoku's seal on Base, the held layer's icon otherwise; Cmd/Option,
  Ctrl/Shift and Caps Lock/Caps Word icons; the last 20 typed characters. Light changes,
  tapping terms and macro states show briefly in its place. The same screen as the Lily58.
- **Right screen:** the bongo cat, typing along with your speed.
- **Lights:** 22 effects (Effect+ steps through them, the name shows on the screen). While a
  layer is held, only its keys light, in the layer's colour.
- Screens and lights sleep after 5 minutes.
