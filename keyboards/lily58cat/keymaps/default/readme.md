# Lily58 Miryoku (QWERTY): a guide

This is the Sofle's Miryoku layout (`keyboards/soflecat/keymaps/miryoku`, the source of
truth) on the Lily58. Its interactive guide, `keyboards/soflecat/miryoku-guide.html`,
describes this board too, except for the differences listed at the end. Each thumb key
does one thing when tapped and switches to a layer when held.

```bash
qmk flash -kb lily58cat -km default   # Linux; press reset on the half when it waits, then do the other half
qmk flash -kb lily58cat -km macos     # macOS
```

## The one rule

**Hold a thumb on one hand, and the layer appears under the other hand.**

| Hold (left thumb) | Layer under the right hand | Hold (right thumb) | Layer under the left hand |
| --- | --- | --- | --- |
| Esc thumb `4,2` | **MEDIA**: underglow, volume, tracks | Enter thumb `9,4` | **SYM**: symbols |
| Space thumb `4,3` | **NAV**: arrows, clipboard, line start/end | Backspace thumb `9,3` | **NUM**: numpad |
| Tab thumb `4,4` | **MOUSE**: pointer, wheel, clicks | Delete thumb `9,2` | **FUN**: F1 to F12 |

A tap is the key printed on the thumb. The hand holding the thumb gets plain modifiers on
its home row (Option/Alt, Ctrl, Cmd/Super, Shift from the pinky) and Right Option/AltGr on X
or `.`. Keys outside Miryoku's 36 work on every layer.

## Base

```text
│ ` ~ │  1  │  2  │  3  │  4  │  5  │               │  6  │  7  │  8  │  9  │  0  │  -  │
│ = + │  Q  │  W  │  E  │  R  │  T  │               │  Y  │  U  │  I  │  O  │  P  │  \  │
│Caps │A/Opt│S/Ctl│D/Cmd│F/Sft│  G  │               │  H  │J/Sft│K/Cmd│L/Ctl│;/Opt│  '  │
│  [  │  Z  │X/ROp│  C  │  V  │  B  │Mute │   │Play │  N  │  M  │  ,  │./ROp│  /  │  ]  │
                  │Shot │Esc/ │Spc/ │Tab/ │   │Ent/ │Bsp/ │Del/ │Globe│
                  │     │Media│ Nav │Mouse│   │ Sym │ Num │ Fun │     │
```

- **Home row mods:** hold A S D F (and J K L ;) for Option, Ctrl, Cmd, Shift; on Linux Alt,
  Ctrl, Super, Shift. Shift and Cmd/Super are tuned for fast chords and instant clicks.
- **`` ` ~ ``** (`0,0`): backtick, with Shift tilde, typed at once with a Space after it (they
  are dead keys on US International). Option/Alt+`'` is a backtick too.
- **`= +`** (`1,0`), **Caps** (`2,0`): tap for Caps Word, double tap for Caps Lock.
- **Shot** (`4,1`): on macOS tap for an area, double tap for the whole screen, hold for the
  capture panel. Print Screen on Linux.
- **Globe** (`9,1`): Super on Linux.
- **Backspace** repeats on tap, then hold. The other layer thumbs open their layer instead.

## Spanish

Hold X or `.` (Right Option, AltGr on Linux) and tap N for ñ, Y for ü, `/` for ¿, 1 for ¡;
add Shift or Caps Word for capitals. Accents: `'` then a vowel gives á é í ó ú.

## Layers

| Layer | Keys |
| --- | --- |
| **NAV** | Clipboard on the top row, arrows on H J K L, Caps Word on `;`, line start/PgDn/PgUp/line end on the bottom row and the emoji picker (Insert on Linux). Right thumbs: Shift+Enter, word delete back, word delete forward. |
| **NUM** | `[789]`, `;456=`, `` `123\ ``, with `. 0 -` on the left thumbs. |
| **SYM** | The shifted Num layer, `( ) _` on the thumbs. `` ` ``, `~`, `^` are dead keys here: Space after them. |
| **FUN** | F1–F12 in the numpad shape; area screenshot, Mission Control, Launchpad beside them (Print Screen, Scroll Lock, Pause on Linux); Lock screen (Menu on Linux), Space, Tab on the thumbs; the left inner key resets the zoom. |
| **MOUSE** | Pointer on H J K L, wheel below, clicks on the right thumbs (right click, click, middle), clipboard on the top row. |
| **MEDIA** | Underglow on the top row (Mode+, Hue+, Sat+, Brightness+, on/off), previous/volume/next on H J K L, screen brightness on `;` and `/`, Stop/Play/Mute on the thumbs. |

## Screens and lights

- **Left screen:** Miryoku's seal on Base, the held layer's icon otherwise; Cmd/Option,
  Ctrl/Shift and Caps Lock/Caps Word icons; the last 20 typed characters. Underglow changes
  show briefly in its place.
- **Right screen:** the Lily58 logo.
- **Underglow:** plain colour and rainbow mood (Mode+ switches; breathing and swirl were dropped to make room for the Mouse layer).

## Differences from the Sofle

- Four thumbs a side: Screenshot on `4,1`, Globe on `9,1`; no macro slots.
- No knobs: no knob actions; Mute and Play are on the inner keys.
- Mouse layer with Miryoku's mouse speeds; the Sofle's smoother Inertia mode doesn't fit.
- No Adjust layer: the tapping terms are fixed (200 ms, 350 ms for Shift and Cmd); no
  Dictation or Do Not Disturb keys; the underglow is controlled from Media.
- Underglow instead of per-key lights: no layer lights.
- Linux keymap: the Mac keys become Linux ones (Ctrl clipboard, Home/End, Print Screen,
  Super, Ctrl+Backspace/Delete, Insert, Scroll Lock, Pause, Menu, brightness keys); Spanish
  comes from AltGr natively.
