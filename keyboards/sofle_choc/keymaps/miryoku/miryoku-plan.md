# Miryoku on the Sofle

Since 2026-12-14 this keymap is `keyboards/sofle_choc/keymaps/miryoku` on the stock Sofle
Choc (step 16); earlier entries mention the old `keyboards/soflecat` paths.

Plan for a Miryoku keymap on the Sofle, started 2026-12-06 next to the old layout, which
is now only in git history (`keymaps/default` is the stock board's). Positions are matrix
`[row,col]`, as in `CLAUDE.md`.

## Where it stands

- All the steps below are committed. "To be tested" on a step means no test result was
  written down here. Later steps replace parts of earlier ones.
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
12. **Outer left column** — done, to be tested. Esc and Tab removed from `0,0`/`1,0`
    (they're the Media and Mouse thumb taps). `0,0` is `GRV_TILD`: backtick, with Shift
    tilde, each with a Space after it (dead keys on U.S. International – PC); it
    replaces Shift+Esc → `~`. `1,0` is `=`, `+` with Shift (Base had no `=`). Option+`'`
    still gives a backtick.
13. **Caps icons** — done, to be tested. On the Miryoku status screen, Caps Lock (an
    arrow over a bar) and Caps Word (AB over an underline) are an icon pair in the
    Ctrl/Shift icons' shapes instead of the CAPS and WORD text; lit when on. The
    blocks are re-spaced: logo 0–29, three icon pairs 40–85, keylog 96–127.
14. **Layer icons** — done, to be tested. A held layer shows an icon instead of its
    name, drawn like the seal itself (border and drawing lit on black, 15×15 cells
    of 2 px, 11×11 drawing, one-cell strokes; a lit-block version was tried first): four arrows (Nav), a mouse, play/pause
    (Media), 123/456 (Num), `{*}`/`+!%` (Sym), F1/F2 (Fun), three sliders (Adjust). The
    keymap maps layers to icons with `oled_layer_icon_user()`; the bitmaps are in
    `soflecat.c`. The guide's tabs and screen mock-up draw the same bitmaps.
15. **"fi" typed as "I"** — done, to be tested (2026-12-09), on the Sofle and the Lily58.
    Permissive Hold made F (Shift) a hold whenever I was pressed and released while F was
    still down, which a fast roll with a late-lifting index finger does. Now Permissive
    Hold on the Shift/Cmd home row mods only counts once the key has been held
    `PERMISSIVE_HOLD_MIN_MS` (120 ms, keymap `config.h`) when the other key is released;
    below that the full tapping term applies. If deliberate Shift chords start coming
    out lowercase, lower it; if "fi" still turns into "I", raise it.
16. **Moved to the stock Sofle Choc** — done, to be tested (2026-12-14). The keymap, the
    keyboard-level code (`miryoku_kb.c`), the bongocat and the board settings are now in
    `keyboards/sofle_choc/keymaps/miryoku`; `keyboards/soflecat` and its old `default`
    keymap and notes are in git history. The screen orientation is set from
    `oled_init_user()`; the 22 RGB effects and the modifier LED flags are restored from the
    keymap. At the same time, from the Lily58: its left screen (the Lily font and icons),
    the home row mod changes (no minimum holds, Shift/Cmd at once on punctuation and digits
    on the other hand, Flow Tap 100 ms), the Caps and Screenshot keys as custom keys (Caps
    Word on the first tap, no 100 ms freeze), eager debounce and the 8-bit layer state.
17. **Adjust layer removed** (2026-12-19): only Miryoku's layers, as on the Lily58. `9,0` is
    a plain Globe key; the tapping terms are fixed (200 ms, 350 ms for Shift/Cmd) and left
    the EEPROM block (version 4, 196 B: macros only); the RGB controls are Media's
    (Miryoku's Effect+, Hue+, Sat+, Brightness+, on/off; no minus or speed keys); Dictation,
    Do Not Disturb and Adjust's knobs are gone (Mission Control stays on Fun, track
    skipping on Media).
18. **Speed** (2026-12-19), to be tested: Shift/Cmd tapping term 350 → 300 ms; release
    debounce 5 → 3 ms; split link 230,400 → 460,800 baud; a measurement build
    (`-e SCAN_RATE=yes`) showing each half's matrix scans per second on its screen.
19. **Tapping terms tuned on Media** (2026-12-19), to be tested: no Adjust layer, keys outside
    Miryoku's 36 only. Hold Media, tap the number-row key above a modifier's Base key
    (Shift J, Cmd K, Ctrl L, Option `;`), turn the left knob: 10 ms a click, 50–350 ms.
    `5,5` shows all four, `5,0` resets (double tap, Miryoku's guard). Without a selection
    the left knob stays screen brightness. Saved in the EEPROM block, version 5 (macros
    cleared once). The effect-speed proposal moves from Media's right knob to `6,0`/`8,0`.
    The values show on a full-screen panel: each modifier's name, value and gauge, the picked
    one lit, with a hint underneath.
20. **Light controls back on Media** (2026-12-19), to be tested. Miryoku rule from here on:
    never replace a Miryoku key; adding to slots Miryoku leaves unused, or outside its 36,
    is OK with the user's approval. Added: Effect−, Hue−, Sat−, Brightness− in Media's
    unused bottom-row slots `8,5`–`8,2`, under their + keys; effect speed on the outer
    column (`6,0` +, `8,0` −). Shift reverses every light key too (QMK). Dictation and Do
    Not Disturb aren't coming back.
21. **Knobs reviewed** (2026-12-19, the user's proposal, to be tested): the knob opposite the
    holding thumb does the layer's job, everything else falls through to Base. Nav: right
    knob word jump. Mouse: right knob zoom (Cmd+-/Cmd+=), its click (`9,5`) resets the zoom
    (scrolling stays on the wheel keys). Media: right knob previous/next track; left knob
    tunes the tapping terms (the one exception). Fun lost its zoom knob and Reset zoom
    click.
22. **Media back to Miryoku's, with knob tuning** (2026-12-19, to be tested): Media is
    Miryoku's vi layer again (steps 19 and 20's selectors, Show/Reset, decrements and outer
    speed keys, and the screen brightness keys removed; Out Auto back on `8,1`), plus the
    effect speed in the unused slot `7,1` (approved). The right knob skips tracks; pressing
    one of Media's plain modifiers picks that tapping term for it (10 ms a click, 50–350 ms,
    the term panel), pressing a light key (effect, hue, sat, brightness, speed) picks that
    setting (either way). Releasing Media ends the pick. RGB on/off picks nothing; no reset.
23. **Media lights rearranged** (2026-12-19, to be tested; replaces step 22's light picking
    and the speed key on `7,1`): the right knob no longer changes lights, only tracks or (after
    a modifier) a tapping term. Miryoku's Effect+, Hue+, Sat+, Brightness+ moved up to the
    number row with Effect−, Hue−, Sat−, Brightness− in their place, each + above its −; RGB
    on/off stays in Miryoku's slot; speed +/− on the outer column `5,0`/`6,0`. Moving
    Miryoku's four keys is an approved exception to the never-replace rule.
24. **Only the effect keys cycle** (2026-12-19, to be tested): Hue± stops at 0 and 255
    instead of going round (`rgb_key_no_wrap()`), like saturation, brightness and speed;
    Effect± keeps cycling through the effects. Shift still reverses. At a limit the screen
    still shows the value.
25. **Consistency pass** (2026-12-19, to be tested): Media's unused keys around the light
    block (`5,1`, `7,0`, `8,0`) are off instead of typing `0`, `'` and `]`; Fun is Miryoku's
    again (PrtSc, ScrLk, Pause, Menu instead of screenshot, Mission Control, Launchpad, Lock;
    Mission Control is gone); Nav's thumbs and bottom row stay, recorded as approved
    exceptions with Media's lights; stale comments in `keymap.c` rewritten.
26. **Light keys together** (2026-12-27, tested): speed +/− moved one key in, to
    `5,1`/`6,1`, next to the other light keys; RGB on/off moved to `5,0`, next to Speed+;
    `6,0` is off (until step 29). On/off leaving Miryoku's slot is an approved exception.
27. **Stuck-sleep recovery without the timer** (2026-12-27, to be tested): the board no
    longer resets after 60 s of every Mac sleep. It wakes up by itself if the Mac sends USB
    frames, or resets if USB is still suspended 5 s after a key press. After a bad Mac
    restart: press a key and wait 5 s.
28. **OS detection and Linux home row mods** (2026-12-27, tested): the board detects the
    computer, shows it on the screen, and on Linux the home row mods and the layers' plain
    modifiers are Super, Alt, Ctrl, Shift from the pinky. First part of `os-detection-plan.md`.
29. **Linux shortcuts and the manual key** (2026-12-27, tested): clipboard, undo, zoom, line
    and word keys, emoji picker, brightness knob and wheel direction follow the computer. Media
    `6,0` cycles AUTO, always Mac, always Linux, and is remembered. Copy and Paste send Ctrl+C/V
    for now; that choice is still open.
30. **Timer and Pomodoro, removed** (2026-12-27): built, tested and working on `1,0`, but the user
    wasn't convinced by it. `1,0` is `=` again for now. The full version, with the lights alert and
    the napping bongocat, was in commit `53fe51d96c` (`focus_timer.c`), now only
    in the reflog of the Linux PC's clone. Don't propose it again.
31. **OS logos** (2026-12-27, tested on Linux): the detection screen and the Mac/Linux key show the
    Apple logo or a terminal window above the name, with `AUTO`, `FORCE` or `OS ?` below.
32. **Spanish keys on Linux** (2026-12-27, tested on both): ñ ü ¿ go out as plain AltGr keys, and only
    Left Alt+`'` types a backtick (AltGr+`'` is a plain `'`). Translating macros was dropped by the
    user.
33. **Hyper on `9,1`** (2026-12-27, to be tested): Ctrl, Shift, Option, Cmd (Super on Linux) at once,
    in place of the Screenshot key. Nothing on the tap: the user turned down the calculator.
34. **Accents on the Spanish key, Option on Z and `/`** (2026-12-27, to be tested): hold X or `.` and
    tap a vowel for á é í ó ú. On the Mac, Z and `/` held are Left Option; on Linux they stay plain
    keys. Sofle only for now.
35. **Standard outer columns** (2026-12-27, to be tested): plain Tab on `1,0` and Shift on `3,0`, `=` on
    `8,0`. `[` and `]` are only on Num now. A trial: Tab and Shift are duplicates, so the user may give
    `1,0` and `3,0` other jobs later. Sofle only.

## Pending

1. ~~Globe key~~ — done (step 6): tap `9,0`.
2. ~~Outer thumbs~~ — decided 2026-12-06: they stay as they are (macros `4,0`/`4,1`,
   Screenshot `9,1`, Globe/Adjust `9,0`). Option A below is dropped.
3. ~~Adjust folded into Media and Fun~~ — dropped 2026-12-06, then the Adjust layer was
   removed on 2026-12-19 (step 17); Media has the lights and the tapping terms (steps 22–23).
4. ~~Layer lights~~ — done (step 7).
5. ~~Miryoku logo on Base~~ — done (step 7).
6. ~~Shift+Enter and Option+Backspace on Nav's thumbs~~ — done (step 9).
7. ~~Make Miryoku the only Sofle keymap~~ — obsolete since step 16: `keymaps/default` is the
   stock board's, and the old layout and its cheatsheet are in git history.
8. **One firmware for Mac and Linux** — started 2026-12-27 (steps 28, 29 and 32), the rest is in
   `os-detection-plan.md`. Older notes: backlog item 9 in `lessons-from-lily58cat.md` (git
   history: `git show 29af362511:keyboards/soflecat/lessons-from-lily58cat.md`).
9. ~~Lily58 alignment~~ — dropped 2026-12-06: the Lily58 keeps its order and has no
   Backspace repeat.
10. **To review later** (suggested 2026-12-06 for the MacBook, not decided):
    - ~~Stuck-sleep recovery~~ (backlog item 15 in the same file) — replaced on the Sofle
      (step 27), to be tested. The Lily58 isn't changed.
    - **Dead keys while coding**: on U.S. International – PC, `'` and `"` wait for the
      next letter (`'e'` gives `é'`). Options: keep it; make the outer `'` send `'` +
      Space like Shift+Esc does for `~`, with á é í ó ú moved to Right Option + vowel;
      or switch the Mac to plain U.S. (ABC) and get all Spanish characters from Right
      Option.
    - **Boot key**, double tap to enter the bootloader, so a half can be flashed without
      the reset button. Now part of item 14, in Miryoku's own slots.
    - **Window tiling**: macOS 15's tiling shortcuts mostly need Globe held as a
      modifier, which the Globe tap on `9,0` likely can't do. Test on the Mac first.
    - **Home row mods, other fixes for "fi" → "I"** (suggested 2026-12-09, step 15 chose
      the minimum hold): Flow Tap on Shift after a letter (fixes it mid-word only, breaks
      fast camelCase); no Permissive Hold on Shift, plain Miryoku (no misfires, but Shift
      chords need the full 350 ms).
    - **Lily58 additions that fit** (macOS keymap measured 2026-12-09 with avr-gcc 8, 1,186 B
      free before step 15, 1,148 B after): Miryoku's double-tap Boot key on Nav 22 B;
      Permissive Hold on the Spanish key (X and `.`) 18 B; swirl effect back 158 B; Inertia
      mouse as on the Sofle 318 B; breathing effect back 336 B. All of them together fit.
      Also in reserve: no CIE brightness curve saves 268 B (linear brightness steps).
11. ~~Missing since the Adjust layer was removed~~ — closed 2026-12-19 (step 20). Dictation
    and Do Not Disturb dropped on purpose.
12. **Review the duplicated keys** — in progress. Outer left column done (step 12).
    See "Duplicated keys (to review)" below.
13. **Extra keys on Base** — under review since 2026-12-27. Built: Hyper on `9,1` (step 33). The aim is to stay
    close to Miryoku and use the Sofle's extra keys for what Miryoku lacks.
    - **Liked at first, then not convincing:**
      - **App switcher:** hold a right outer thumb (`9,1` was proposed) and turn
        the left knob to go through the open apps; letting go picks one. Tap: the last app. It
        holds Cmd and sends Tab or Shift+Tab per click. The left knob only does brightness
        today, on every layer. On Linux it's Alt+Tab, so it needs its own case in
        `os-detection-plan.md` (the Ctrl/Cmd swap would be wrong).
    - **On trial:** the standard outer columns (step 35). Ideas for `1,0` and `3,0` if Tab and Shift aren't
      worth it: previous/next tab, or back/forward. For `9,0`: next window of the same app, paste without
      formatting, a code block key, one-shot Shift.
    - **Turned down:** plain quotes, plain Esc, snippet key, case mode, Num Word, swap hands, pointer jump,
      last app, lock screen, calculator, and tabs, desktops or undo on the left knob; Copy, Paste and Mission Control on the outer columns; the timer (step 30); F+J together for Caps Word.
    - **Stay as they are** (decided 2026-12-27): the knob clicks (Mute left, Play right).
    - **To be replaced:** Globe on `9,0`. The user finds it weak, as Screenshot was: Miryoku or
      normal shortcuts already cover it. Ideas that use the screens are welcome.
    - **Parked by the user** (2026-12-27), ideas for `9,0`, none chosen: a menu on the left
      screen worked with the left knob (snippets, rare actions, tap repeats the last one); the app
      switcher above; a dial whose job changes with a tap (apps, editor jumps, undo, select,
      bracket pairs); key heat map on the lights; symbol trainer; Tetris; the cat as a
      pet; a dashboard fed by a program on the computer. Without a key: the held layer's keys on
      the right screen after a second.
    - **Waiting:** `'` on the home row and `;` outside, as in Miryoku, until the Extra layer (item 14)
      lets the user try it.
14. **Bring back what was dropped from Miryoku** — asked for by the user on 2026-12-27 (only
    planned, nothing built): see "Planned: Miryoku's dropped features".

## Planned: Miryoku's dropped features

Asked for by the user on 2026-12-27. Everything stays on Miryoku's **vi variant**, with QWERTY
alphas. Positions and behaviour were read from Miryoku's source that day
(`manna-harbour/miryoku_qmk`, branch `miryoku`, `miryoku_layer_alternatives.h`, the `_VI`
tables). Sofle first; port to the Lily58 afterwards if the flash allows, measuring each feature.

### The keys on the hand holding a layer

All of them need a **double tap**. The slots are off (`XXXXXXX`) today, so nothing is replaced.

| Double tap | Left hand (Nav, Mouse, Media) | Right hand (Num, Sym, Fun) |
| --- | --- | --- |
| Boot | Q `1,1` | P `6,1` |
| Tap layer | W `1,2` | O `6,2` |
| Extra layer | E `1,3` | I `6,3` |
| Back to Base | R `1,4` | U `6,4` |
| Lock this layer | V `3,4` | M `8,4` |
| Lock its partner | C `3,3` | `,` `8,3` |

Partners: Nav/Num, Mouse/Sym, Media/Fun.

### The features

1. **Layer locks.** As in Miryoku, a lock changes the default layer (`default_layer_set()`), and
   Base on R or U ends it. Nothing is saved, so replugging also goes back to Base.
2. **Boot.** Calls `reset_keyboard()`. Only the half with the USB cable enters the bootloader;
   for the other half, move the cable first. Works while `qmk flash` is waiting.
3. **Tap layer.** Base without any hold: plain letters and plain thumbs, for games. Miryoku has
   no key on it that leads out, so only a replug would leave it. Proposed way out: double tap
   `5,0`, which is outside Miryoku's 36 keys.
4. **Extra layer.** A second set of alphas. Miryoku's default is its plain QWERTY Base: mods Cmd,
   Option, Ctrl, Shift from the pinky and `'` on the home row. That is a safe way to try the real
   Miryoku Base next to the customized one, so keep that default.
5. **Button layer.** Hold Z `3,1` or `/` `8,1`. Both hands get the same keys: Undo, Cut, Copy,
   Paste, Redo on the top and bottom rows (from the pinky in), the plain modifiers on the home
   row (in this keymap's order), and the middle, left and right mouse buttons on the thumbs (from
   the outside in). It gives one-handed copy and paste while the other hand is on the mouse.
6. **Shift + Caps Word = Caps Lock** on Nav `7,1`. Use `tap_caps_lock()`, which holds the key the
   100 ms macOS needs, instead of Miryoku's key override.
7. **Auto Shift** for numbers and symbols, not letters (`NO_AUTO_SHIFT_ALPHA`,
   `AUTO_SHIFT_TIMEOUT TAPPING_TERM`, `AUTO_SHIFT_NO_SETUP`): hold `1` for `!`. It was on the
   rejected list; the user asked for all the dropped features. The cost: numbers and symbols
   appear on release, and holding one no longer repeats it.

### What the code needs

- **Layer order matters.** Extra, Tap and Button go right after `_BASE`, as in Miryoku, so that a
  held layer always wins over them. Ten layers don't fit `LAYER_STATE_8BIT`: remove it (QMK's
  default is 16 bits). `EECONFIG_USER_DATA_VERSION` doesn't change, so macros and terms stay.
- **Locked layers live in `default_layer_state`.** The layer lights, the screen icon and Media's
  knob only look at `layer_state` today, so use `layer_state | default_layer_state` in
  `rgb_matrix_indicators_advanced_user()`, `render_status()` and `process_record_user()`, and
  check when `hrm_selected` is cleared. `SPLIT_LAYER_STATE_ENABLE` already sends both to the other
  half.
- **Double taps** as custom keycodes, like the Caps and Screenshot keys, not tap dances.
- **Icons** for Extra, Tap and Button on the screen, and no layer lights on Extra and Tap.
- **Z and `/` are taken on the Mac** since step 34: held, they're Left Option. Ask the user which one
  stays. `?` and `z` now appear on release. With Chordal
  Hold, a key on the same hand within 200 ms still makes Z or `/` a tap; test Z+C as Copy.
- **Extra's home row mods** have other keycodes than `HM_*`, so the Shift and Cmd tuning won't
  apply to all of them. Decide by modifier, not by key, together with step 1 of
  `os-detection-plan.md`.
- **Auto Shift runs after `process_record_user()`**, so recorded macros would miss its Shift.
- Update the readme, the guide, both `CLAUDE.md` files (rejected list, "only Miryoku's layers")
  and the "Differences from pure Miryoku" table.

### Order

One step at a time, each tested on the board before the next:

1. Layer locks and Base, with the lights and icon fixes.
2. Boot, and Shift + Caps Word.
3. Button layer.
4. Extra and Tap.
5. Auto Shift, last and on its own, so it's easy to take out again.

Not part of this: the home row mod order, `;` on the home row, Nav's thumbs and bottom row, and
Media's lights. Those are the user's own choices, not dropped features.

## Differences from pure Miryoku

Kept from Miryoku: the six layer thumbs, the Nav, Mouse, Media, Num, Sym and Fun layers
(vi version), the macOS clipboard keys, Right Option on X and `.`, plain modifiers and
dead keys under the hand holding a layer, Caps Word on Nav. The same table is in
`miryoku-guide.html`.

| Area | Pure Miryoku | This layout |
| --- | --- | --- |
| Base letters | QWERTY with `'` on the right home row | Traditional QWERTY: `;` on the home row, `'` on the outer column |
| Home row mods | Cmd, Option, Ctrl, Shift from the pinky; left-side mods on both hands | Option, Ctrl, Cmd, Shift from the pinky; right Shift, Cmd, Ctrl on the right hand, `;` sends Left Option |
| Nav, Mouse, Media | Default version: arrows on J K L `'` | Vi version: arrows on H J K L |
| Tap-hold timing | Plain 200 ms on every key | Chordal Hold; Shift and Cmd tuned for fast chords and instant clicks; per-modifier terms set from Media and saved (Cmd/Shift 300 ms by default) |
| Tap then hold | Never repeats, on any key | Never repeats on the layer thumbs only; Backspace and every other key repeat |
| Keys outside the 36 | Unused | Number row; outer columns (`` ` `` `~`, Tab, Caps, Shift, `-` `\` `'` `=`); Mute/Play knob clicks; macro slots; Hyper; Globe |
| Layers | Base, Extra, Tap, Button, Nav, Mouse, Media, Num, Sym, Fun | No Extra, Tap or Button (Z and `/` are plain keys) |
| Miryoku extras | Layer locks, Boot key, Auto Shift, Shift+Caps Word = Caps Lock | All dropped; Caps Lock is a double tap on the Caps key |
| Nav | Enter, Backspace, Delete thumbs; Home, End; Insert | Shift+Enter, Option+Backspace, Option+Delete; line start/end (Cmd+arrows); Emoji picker |
| Media | Effect+, Hue+, Sat+, Brightness+ on the top row | Moved up to the number row, their − keys in their place; effect speed next to them, on/off on the outer column |
| Spanish | Right Option only (Mac: Option+N waits, Option+Y is ¥) | Right Option + N, Y, `/` send the macOS sequences for ñ, ü, ¿; + 1 is ¡ |
| Dead-key symbols | — | The `0,0` key and Option+`'` type a backtick or `~` followed by a Space |
| Mouse | Fixed-step speeds | Inertia mode: smooth acceleration and glide |
| Board extras | — | Per-layer knobs, layer lights, Miryoku status screen, macro recording, Screenshot key |

## Duplicated keys (to review)

Found 2026-12-06, listed for a review (pending item 12), updated 2026-12-19 for the current
keymap. Only the outer left column is decided (step 12). Some are deliberate: Miryoku puts
numbers and brackets on Num on purpose, and the knobs are for long, smooth changes. The guide links each location to the board.

### Same key in more than one place

| Key | Where |
| --- | --- |
| Tab | Base `1,0`, `4,4` (tap); Fun `4,4` |
| Space | Base `4,3` (tap); Fun `4,3` |
| Digits 0–9 | Base number row; Num pad |
| `-` `.` `;` `=` `\` | Base (number row, outer columns, home row); Num |
| `(` | Sym `1,4`; Sym `4,2` (Miryoku's own) |
| Undo, Cut, Copy, Paste, Redo | Nav top row; Mouse top row (Miryoku's own) |
| Mute, Play/pause | Base knob clicks `4,5`, `9,5`; Media thumbs `9,2`, `9,3` |

### Same action, different keys

| Action | Ways |
| --- | --- |
| Caps Word | Caps key `2,0` (tap); Nav `7,1` |
| Volume | Right knob on Base; Media `7,4`, `7,3` |
| Previous / next track | Right knob on Media; Media `7,5`, `7,2` |
| Word jump | Right knob on Nav; Nav's Option (A) + arrows |
| Line start / end | Nav `8,5`, `8,2`; Nav's Cmd (D) + arrows |
| Shift+Enter | Nav `9,4`; hold F or J + Enter |
| Option+Backspace / Delete | Nav `9,3`, `9,2`; hold A + Backspace or Delete |
| `~` | Shift + `0,0`; Sym `3,1`; Shift + Num `3,1` |
| Backtick | `0,0`; Option+`'` `7,0`; Num `3,1` |
| `=` `+` | `8,0` (Shift for `+`); Num `2,5`; Sym `2,5` |
| `_` | Sym thumb `4,4`; Shift + `-` `5,0` |
| Shifted symbols | The Sym layer; Shift + the number row and punctuation |
| Clipboard | Nav and Mouse top rows; hold D or K + Z X C V |

## Target layout (proposal)

The first proposal, kept as history; `keymap.c` and `readme.md` have the current layout.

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
