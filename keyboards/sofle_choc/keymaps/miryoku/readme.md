# Sofle Choc Miryoku (QWERTY): a guide

Miryoku with traditional QWERTY letters on a Sofle Choc, for macOS with the U.S.
International – PC input source. The same layout as `keyboards/lily58/keymaps/miryoku`, plus
the Sofle's knobs, fifth thumbs, macros and per-key lights. Only Miryoku's layers. Each thumb key does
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

A tap is the key printed on the thumb. The hand holding the thumb gets plain modifiers on
its home row (Option, Ctrl, Cmd, Shift from the pinky) and Right Option on X or `.`. Keys
outside Miryoku's 36 work on every layer.

## Base

```text
│ ` ~ │  1  │  2  │  3  │  4  │  5  │               │  6  │  7  │  8  │  9  │  0  │  -  │
│ = + │  Q  │  W  │  E  │  R  │  T  │               │  Y  │  U  │  I  │  O  │  P  │  \  │
│Caps │A/Opt│S/Ctl│D/Cmd│F/Sft│  G  │               │  H  │J/Sft│K/Cmd│L/Ctl│;/Opt│  '  │
│  [  │  Z  │X/ROp│  C  │  V  │  B  │Mute │   │Play │  N  │  M  │  ,  │./ROp│  /  │  ]  │
            │Mac1 │Mac2 │Esc/ │Spc/ │Tab/ │   │Ent/ │Bsp/ │Del/ │Shot │Globe│
            │     │     │Media│ Nav │Mouse│   │ Sym │ Num │ Fun │     │     │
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
  panel. **Globe** (`9,0`).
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
| **FUN** | Miryoku's: F1–F12 in the numpad shape; PrtSc, ScrLk, Pause beside them; Menu, Space, Tab on the thumbs. |
| **MOUSE** | Pointer on H J K L (accelerates and glides), wheel below, clicks on the right thumbs (right click, click, middle), clipboard on the top row. |
| **MEDIA** | Lights: Effect+, Hue+, Sat+, Brightness+ on the number row above Effect−, Hue−, Sat−, Brightness− (top row), on/off at the end of the top row, speed +/− on the outer column; previous/volume/next on H J K L, Stop/Play/Mute on the thumbs. After pressing a modifier the right knob tunes its tapping term (see below). |

## Knobs

| Layer | Left knob | Right knob |
| --- | --- | --- |
| Base | Screen brightness; click Mute | Volume; click Play/pause |
| Nav | — | Word jump |
| Mouse | — | Zoom; click resets it |
| Media | — | Previous/next track; after a modifier, its tapping term |

The knob opposite the thumb holding the layer does the layer's job. Where a layer has no
action, the knob does its Base job.

## Tuning the home row mods

How long a home row key must be held to act as a modifier, per modifier: Option/Ctrl 200 ms
and Cmd/Shift 300 ms by default. Hold Media (Esc thumb), press one of its plain modifiers on
the left home row (Option, Ctrl, Cmd, Shift; the screen shows all four terms with the picked
one lit), then turn the right knob: 10 ms a click, from 50 to 350 ms. Releasing Media ends
it. Saved on the board once the knob rests. Shorter turns the modifier on sooner but makes
accidental modifiers likelier.

## Screens and lights

- **Left screen:** Miryoku's seal on Base, the held layer's icon otherwise; Cmd/Option,
  Ctrl/Shift and Caps Lock/Caps Word icons; the last 20 typed characters. Light changes and
  macro states show briefly in its place. The same screen as the Lily58.
- **Right screen:** the bongo cat, typing along with your speed.
- **Lights:** 22 effects (Effect+ steps through them, the name shows on the screen). While a
  layer is held, only its keys light, in the layer's colour.
- Screens and lights sleep after 5 minutes.
