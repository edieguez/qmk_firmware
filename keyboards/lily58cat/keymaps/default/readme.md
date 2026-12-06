# Lily58 Miryoku (QWERTY): a guide to getting used to it

This is the Lily58's layout: Miryoku with ordinary QWERTY letters. Each thumb
key does one thing when tapped and switches to a layer when held. The other keys
(number row, outer columns, inner keys, outer thumbs) stay as they were in the
earlier layout, which was removed (it's still in git history). If you get stuck
you can always reach for them, but try to use the layers.

```bash
qmk flash -kb lily58cat -km default   # Linux; press reset on the half when it waits, then do the other half
qmk flash -kb lily58cat -km macos     # macOS, see "macOS version" below
```

## The one rule

**Hold a thumb on one hand, and the layer appears under the other hand.**

| Hold (left thumb) | Layer under the right hand | Hold (right thumb) | Layer under the left hand |
|---|---|---|---|
| Esc thumb `4,2` | **MEDIA**: underglow, volume, tracks | Enter thumb `9,4` | **SYM**: symbols |
| Space thumb `4,3` | **NAV**: arrows, clipboard, Home/End | Backspace thumb `9,3` | **NUM**: numpad |
| Tab thumb `4,4` | (plain Tab, no layer) | Delete thumb `9,2` | **FUN**: F1 to F12 |

A quick tap is still the key printed on the thumb (Esc, Space, Tab, Enter, Backspace, Delete).
As in Miryoku, the hand holding the thumb gets plain modifiers: Super, Alt, Ctrl, Shift on the
home row (they act at once, no hold needed) and AltGr on X or `.`. So Ctrl+arrow, Shift+Home and so
on work with both hands. The other keys of the 3x5 block that aren't on the layer do nothing (blank
in the diagrams). Keys outside Miryoku's 36 (number row, outer columns, inner keys, outer thumbs)
work on every layer.

Tapping a thumb and then holding it again always opens its layer; thumbs never auto-repeat. For
repeated Backspace or Delete, hold Space (NAV) and hold the Backspace or Delete thumb.

## Base

```
┌──────┬──────┬──────┬──────┬──────┬──────┐                    ┌──────┬──────┬──────┬──────┬──────┬──────┐
│ Esc  │  1   │  2   │  3   │  4   │  5   │                    │  6   │  7   │  8   │  9   │  0   │  -   │
├──────┼──────┼──────┼──────┼──────┼──────┤                    ├──────┼──────┼──────┼──────┼──────┼──────┤
│ Tab  │  Q   │  W   │  E   │  R   │  T   │                    │  Y   │  U   │  I   │  O   │  P   │  \   │
├──────┼──────┼──────┼──────┼──────┼──────┤                    ├──────┼──────┼──────┼──────┼──────┼──────┤
│CW/Cap│  A   │  S   │  D   │  F   │  G   ├──────┐    ┌──────┤  H   │  J   │  K   │  L   │  ;   │  '   │
│      │Super │ Alt  │ Ctrl │Shift │      │      │    │      │      │Shift │ Ctrl │ Alt  │Super │      │
├──────┼──────┼──────┼──────┼──────┼──────┤  =   │    │ Play ├──────┼──────┼──────┼──────┼──────┼──────┤
│  [   │  Z   │  X   │  C   │  V   │  B   │      │    │      │  N   │  M   │  ,   │  .   │  /   │  ]   │
│      │      │AltGr │      │      │      │      │    │      │      │      │      │AltGr │      │      │
└──────┴──────┴──────┼──────┼──────┼──────┼──────┤    ├──────┼──────┼──────┼──────┼──────┴──────┴──────┘
                     │PrtSc │ Esc  │Space │ Tab  │    │Enter │ Bspc │ Del  │Super │
                     │      │MEDIA │ NAV  │      │    │ SYM  │ NUM  │ FUN  │      │
                     └──────┴──────┴──────┴──────┘    └──────┴──────┴──────┴──────┘
                       4,1    4,2    4,3    4,4        9,4    9,3    9,2    9,1
```

The lower line on a key is what it does when held. Compared with the earlier layout:

- **Space moved** from `4,4` to `4,3` (hold it for NAV), and **Enter** stays on `9,4`. `4,4` is now a plain Tab.
- Backspace is on `9,3` (it used to be Backspace/Upper there), and Delete is on `9,2`, where `=` used to be.
- **Home row mods follow Miryoku:** Super, Alt, Ctrl, Shift from the pinky in, the
  same on both hands. Compared with the earlier layout, **Alt and Super swap**: Alt is
  now on S and L, Super on A and `;`. Ctrl (D, K) and Shift (F, J) don't move.
- **AltGr on X and `.`** (hold): AltGr+N = ñ, AltGr+/ = ¿, AltGr+1 = ¡, AltGr+Y = ü.
- Lower, Upper and Adjust are gone. Their keys now live in NAV, FUN and MEDIA.

## NAV: hold Space (left thumb `4,3`)

```
 left hand: mods + AltGr                      right hand
┌──────┬──────┬──────┬──────┬──────┐   ┌──────┬──────┬──────┬──────┬──────┐
│      │      │      │      │      │   │ Redo │Paste │ Copy │ Cut  │ Undo │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│Super │ Alt  │ Ctrl │Shift │      │   │  ←   │  ↓   │  ↑   │  →   │CapsWd│
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│      │AltGr │      │      │      │   │ Home │ PgDn │ PgUp │ End  │ Ins  │
└──────┴──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┴──────┘
              │      │▓NAV▓▓│      │   │Enter │ Bspc │ Del  │
              └──────┴──────┴──────┘   └──────┴──────┴──────┘
```

The arrows are on H J K L, like Vim but **in a row**: ← ↓ ↑ →.
Home/PgDn/PgUp/End sit right under them, in the same order: Home under ←, End under →.

- Word jump: hold Space + hold D (Ctrl) + ←/→.
- Select a word: Space + D (Ctrl) + F (Shift) + ←/→.
- The clipboard row reads backwards from the index finger: **Paste Copy Cut Undo** on U I O P, Redo (Ctrl+Y) on Y.

## NUM: hold Backspace (right thumb `9,3`)

```
 left hand                                    right hand: mods + AltGr
┌──────┬──────┬──────┬──────┬──────┐   ┌──────┬──────┬──────┬──────┬──────┐
│  [   │  7   │  8   │  9   │  ]   │   │      │      │      │      │      │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│  ;   │  4   │  5   │  6   │  =   │   │      │Shift │ Ctrl │ Alt  │Super │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│  `   │  1   │  2   │  3   │  \   │   │      │      │      │AltGr │      │
└──────┴──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┴──────┘
              │  .   │  0   │  -   │   │      │▓NUM▓▓│      │
              └──────┴──────┴──────┘   └──────┴──────┴──────┘
```

A numpad under the left index, middle and ring fingers: 4 5 6 sit on S D F.
**0 is on the Space thumb**, `.` on the Esc thumb, `-` on the Tab thumb.
`` ` `` is a dead key on US International: press Space after it.

## SYM: hold Enter (right thumb `9,4`)

```
 left hand                                    right hand: mods + AltGr
┌──────┬──────┬──────┬──────┬──────┐   ┌──────┬──────┬──────┬──────┬──────┐
│  {   │  &   │  *   │  (   │  }   │   │      │      │      │      │      │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│  :   │  $   │  %   │  ^   │  +   │   │      │Shift │ Ctrl │ Alt  │Super │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│  ~   │  !   │  @   │  #   │  |   │   │      │      │      │AltGr │      │
└──────┴──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┴──────┘
              │  (   │  )   │  _   │   │▓SYM▓▓│      │      │
              └──────┴──────┴──────┘   └──────┴──────┴──────┘
```

**SYM is NUM with Shift.** Every symbol is the shifted version of the key in the
same spot on NUM: 7→&, 8→*, 9→(, 4→$, 5→%, 6→^, 1→!, 2→@, 3→#, [→{, ]→}, ;→:, =→+, \→|, `→~, 0→), -→_.
Learn NUM and you get SYM for free. Two exceptions: `(` is on the Esc thumb as well as on 9,
and `)` is on the Space thumb.

- **`~` and `^` are dead keys** (US International), so press Space after them.

## FUN: hold Delete (right thumb `9,2`)

```
 left hand                                    right hand: mods + AltGr
┌──────┬──────┬──────┬──────┬──────┐   ┌──────┬──────┬──────┬──────┬──────┐
│ F12  │  F7  │  F8  │  F9  │PrtSc │   │      │      │      │      │      │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│ F11  │  F4  │  F5  │  F6  │ScrLk │   │      │Shift │ Ctrl │ Alt  │Super │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│ F10  │  F1  │  F2  │  F3  │Pause │   │      │      │      │AltGr │      │
└──────┴──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┴──────┘
              │ Menu │Space │ Tab  │   │      │      │▓FUN▓▓│
              └──────┴──────┴──────┘   └──────┴──────┴──────┘
```

F-keys use the same numpad shape as NUM: F1 to F9 where 1 to 9 are, then F10, F11
and F12 up the pinky column. Alt+F4 = hold Delete, hold L (Alt), tap S (F4).

## MEDIA: hold Esc (left thumb `4,2`)

```
 left hand: mods + AltGr                      right hand
┌──────┬──────┬──────┬──────┬──────┐   ┌──────┬──────┬──────┬──────┬──────┐
│      │      │      │      │      │   │Mode+ │ Hue+ │ Sat+ │ LED+ │RGBTog│
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│Super │ Alt  │ Ctrl │Shift │      │   │ Prev │ Vol- │ Vol+ │ Next │ Bri+ │
├──────┼──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┼──────┤
│      │AltGr │      │      │      │   │      │      │      │      │ Bri- │
└──────┴──────┼──────┼──────┼──────┤   ├──────┼──────┼──────┼──────┴──────┘
              │▓MED▓▓│      │      │   │ Stop │ Play │ Mute │
              └──────┴──────┴──────┘   └──────┴──────┴──────┘
```

This is Miryoku's vi Media layer. Prev Vol- Vol+ Next sit where ← ↓ ↑ → are on NAV.
Screen brightness on `;` and `/` is an addition (Miryoku has none). The underglow has no Mode-.

## macOS version

`-km macos` is the same layout with Mac keys. The diagrams in this guide show the Linux keys;
on the Mac these change (the Mac's input source must be **U.S. International – PC**, so the dead
keys and AltGr behave as on Linux):

| Key | Linux | macOS |
|---|---|---|
| A / `;` held, pinky mod on layers | Super | **Ctrl** |
| D / K held, middle-finger mod on layers | Ctrl | **Cmd** (Cmd+C/V/Z use the same fingers as Ctrl on Linux) |
| NAV clipboard row | Ctrl+Y/V/C/X/Z | Cmd+Shift+Z, Cmd+V/C/X/Z |
| NAV N / `.` | Home / End | Cmd+← / Cmd+→ (line start / end) |
| MEDIA `;` / `/` | screen brightness | F15 / F14 (what macOS uses for brightness) |
| `4,1`, FUN T | PrtSc | Cmd+Shift+4 (area screenshot) |
| `9,1` | Super | Globe (input sources, emoji, fn shortcuts) |
| X / `.` held | AltGr | Right Option, which US International – PC uses as AltGr |

## Where did it go?

| I want | Earlier layout | Miryoku |
|---|---|---|
| Arrows | Lower + H J K L | **Space** + H J K L |
| Word jump | Lower + Y / O | Space + Ctrl (D) + ← / → |
| Home / End | Lower + outer column | Space + N / `.` |
| PgUp / PgDn | Lower + outer column | Space + `,` / M |
| Copy / Paste / Undo | Ctrl + C / V / Z | the same, or Space + I / U / P |
| Delete | inner key `4,5` | **Delete thumb** `9,2` |
| Delete a word | Lower + Backspace | Ctrl (D) + Backspace thumb |
| Shift + Enter | Lower + Enter | Shift (F) + Enter thumb |
| ñ ü ¿ ¡ | Lower + N / U / `/` / 1 | hold X (AltGr) + N / Y / `/` / 1 |
| ` and ~ | Lower + Esc, Shift + Esc | Backspace + Z, Enter + Z, then Space (Shift + Esc still works) |
| Numbers | number row | number row, or **Backspace** + numpad |
| `= + - _` | `=` thumb, `-` outer key | `=` on the inner key `4,5`, or Backspace + G; `+` Enter + G; `-` / `_` Backspace / Enter + Tab thumb |
| `( ) { } [ ]` | Shift + 9 / 0, `[` `]` outer keys | Enter + Esc/Space thumbs, Enter + Q / T, Backspace + Q / T |
| F1 to F12 | Upper + left hand | **Delete** + left hand |
| Volume / tracks | Adjust + right hand | **Esc** + right hand |
| Underglow | Adjust + right hand | **Esc** + right hand, top row |
| Caps Word / Caps Lock | outer key `2,0` | the same, or Space + `;` (Caps Word only) |

## Tips for the first weeks

1. **Week 1: thumbs only.** Get used to Space on `4,3`, Tab on `4,4` and Delete on `9,2`, and to using NAV
   for arrows. Keep using the number row and outer keys for everything else.
2. **Week 2: NUM.** Type every number with Backspace + left hand, even though the number row
   is still there. The 4 5 6 home position makes it quick once it sticks.
3. **Week 3: SYM.** Think "Enter = Shift on NUM". Brackets and operators come from here instead
   of the outer columns.
4. **Hold the thumb first, then press the key, then let go of the thumb.** Rolling the thumb and the
   key at the same time is the most common source of wrong letters.
5. **If Space types a space instead of opening NAV:** you pressed it less than 150 ms after a
   letter (Flow Tap treats that as typing). Pause a beat before holding it.
6. **Tap then hold opens the layer.** Holding Backspace right after tapping it gives NUM, not
   repeated deletes. Repeat from NAV's Backspace/Delete thumbs instead.
7. The top of the left screen shows the Miryoku logo on BASE, and a lit block with the layer's
   name (NAV, NUM, SYM, FUN or MEDIA) while a thumb is held.

## Left out on purpose

Full Miryoku also has a Mouse layer (on the Tab thumb) and a Button layer (hold Z or /).
Mouse keys need about 1.2 KB, and the Lily58 doesn't have that much flash to spare, so `4,4` is a plain Tab and Z and / are normal keys.
