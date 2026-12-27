# One Sofle firmware for macOS and Linux

**Status: started (2026-12-27).** At the user's request, detection and the home row mods came
first (step 28 in `miryoku-plan.md`), and the user confirmed they work. Everything is in
`os_keys.c`.

- **Done:** steps 1 and 3, both confirmed by the user on the board. Step 1 is the shortcuts, knobs
  and manual key (step 29 in `miryoku-plan.md`). The code differs a little from the sketches below:
  `key_to_pc()` only goes from Mac to PC, since only macros need the way back.
- **Done:** Spanish, confirmed by the user on Linux and the Mac, and Option+`'` (step 2, points 1 and 2).
- **Dropped by the user:** macro translation (step 2, point 4).
- **Dropped:** screenshots (step 2, point 3). Hyper took the key (step 33 in `miryoku-plan.md`).
- **Left:** Globe, waiting for item 13 in `miryoku-plan.md`,
  and open question 1 (Copy and Paste send Ctrl+C/V for now).

Code references are from the keymap as it was on 2026-12-19, before this work.

This replaces backlog item 8 in `miryoku-plan.md`. Read these first: the root `CLAUDE.md`
(handoff and how the user works), this folder's `CLAUDE.md`, and the latest steps in
`miryoku-plan.md`.

## Goal

One firmware. Plugged into the Mac, the board behaves exactly as it does today. Plugged into
the Linux PC, the same keys do the same jobs with that system's shortcuts. The board picks the
system itself, and a key can force it.

## Decisions

Made by the user on 2026-12-27:

- The PC is Linux only. No Windows work. (If QMK detects Windows, use the PC profile and stop
  there.)
- The manual key goes on Media `6,0`, which is off today and outside Miryoku's 36 keys.
- Home row mods on Linux are **Super, Alt, Ctrl, Shift** from the pinky in, on both hands. That is
  Miryoku's own order. The Mac keeps Option, Ctrl, Cmd, Shift.

Proposed in this plan, not contradicted so far:

- One set of layers, with keys translated per system. The old notes suggested a second set of
  layers, but that means maintaining every key twice.
- Sofle only. The Lily58 stays macOS-only: 27,692 of 28,672 bytes were used on 2026-12-14, and
  the root `CLAUDE.md` says OS detection won't fit. This is an exception to "port shared
  changes to both boards".

## Before starting

1. The stuck-USB recovery (step 27 in `miryoku-plan.md`) is committed but **not tested on the
   board**. Get its result first. Both features depend on USB resets, suspends and
   re-enumeration, and a fault would be hard to place with both changed at once.
2. Items 13 (Base's extra keys) and 14 (Miryoku's dropped features, which add three
   layers) in `miryoku-plan.md` change the key table below: Globe and Screenshot may move or go,
   and the app switcher needs Alt+Tab on Linux. Ask the user which comes first.
3. Work on `miryoku`. Don't create extra branches; the user asked for that explicitly.

## The PC, as checked on 2026-12-27

| Item | Value |
| --- | --- |
| System | Manjaro, KDE Plasma 6.8.4, Wayland |
| Keyboard layout | `us`, variant `intl` (console `us-acentos`) |
| AltGr (XKB `us(intl)`) | N ñ, Y ü, `/` ¿, 1 ¡, `'` a plain `'`, `` ` `` a plain `` ` `` |
| Dead keys | `` ` `` `~` `'` `"`, as on the Mac's U.S. International – PC |
| Screenshots (Spectacle's defaults) | Print opens Spectacle, Shift+Print whole desktop, Meta+Shift+Print region |
| Emoji picker | Meta+`.` |
| Screen brightness | The standard brightness keys |
| Meta pressed and released alone | Opens the application launcher |
| Natural scrolling | On for the touchpad only, so the keyboard's wheel keys act normally |

## What changes per system

Positions are matrix `[row,col]`. "Tap letter" keys keep their letter on both.

| Keys | macOS (today) | Linux |
| --- | --- | --- |
| A `2,1`, `;` `7,1` held; pinky mod on the layers | Option | Super |
| S `2,2`, L `7,2` held; ring-finger mod on the layers | Ctrl | Alt (Left Alt on both hands) |
| D `2,3`, K `7,3` held; middle-finger mod on the layers | Cmd | Ctrl |
| Undo, Redo, Cut, Copy, Paste (Nav, Mouse) | Cmd+Z, Cmd+Shift+Z, Cmd+X/C/V | Ctrl+Z, Ctrl+Shift+Z, Ctrl+X/C/V |
| Zoom (Mouse right knob, `9,5` resets) | Cmd+`-`, Cmd+`=`, Cmd+0 | Ctrl+`-`, Ctrl+`=`, Ctrl+0 |
| Line start and end (Nav `8,5`, `8,2`) | Cmd+Left/Right | Home/End |
| Word jump (Nav right knob) | Option+Left/Right | Ctrl+Left/Right |
| Word delete (Nav `9,3`, `9,2`) | Option+Backspace/Delete | Ctrl+Backspace/Delete |
| Screen brightness (Base left knob) | F14/F15 | `KC_BRID`/`KC_BRIU` |
| Emoji (Nav `8,1`) | Ctrl+Cmd+Space | Super+`.` |
| Globe thumb `9,0` | Globe (consumer 0x29D) | Super |
| Screenshot thumb `9,1`: tap, double tap, hold | Cmd+Shift+4, 3, 5 | Super+Shift+Print, Shift+Print, Print |
| Wheel keys (Mouse bottom row) | Swapped for natural scrolling | Normal direction |
| ñ ü ¿ (hold X or `.`, then N, Y, `/`) | Sequences from `spanish_sequence()` | The plain AltGr key |
| ¡ (hold X or `.`, then 1) | Option+1 | AltGr+1 |

Stay the same on both: letters, Shift on F and J, Right Option/AltGr on X and `.`, `GRV_TILD`
(both layouts have the dead keys), Caps Word, Caps Lock (its 100 ms hold is harmless on Linux),
Num, Sym, Fun, media keys, lights and Shift+Enter.

One difference to tell the user about: this translates keys, not chords made by hand. On the
Mac, holding A (Option) plus an arrow jumps by word. On Linux A is Super, and Super+Left/Right
tiles the window in KDE. The equivalent there is D (Ctrl) plus an arrow.

## Design

### Two profiles, three modes

- **Profile:** what the board is acting as now, `MAC` or `PC`.
- **Mode:** `AUTO`, `MAC` or `PC`, chosen with the manual key and saved. A forced mode ignores
  detection.
- In `AUTO`, a confident detection sets the profile. `OS_UNSURE` never changes it.
- At power-on in `AUTO`, start with the last detected system. The default for a new board is
  `MAC`, so nothing changes for the Mac.

### Where to hook in

`keycode_at_keymap_location()` and `keycode_at_encodermap_location()` are weak functions in
`quantum/keymap_introspection.c`, with `_raw` versions to read the real tables. Overriding both
means everything downstream sees the translated key: tap-hold, Caps Word, knobs, the layer
lights.

**Put the overrides in a separate file** (`os_keys.c`, added to `SRC` in `rules.mk`).
`keymap_introspection.c` includes `keymap.c` directly, so defining them there would clash with
the weak versions in the same file.

A test build with these overrides, the translation below and `OS_DETECTION_ENABLE = yes`
compiled and linked on 2026-12-27, and added about 1 KB. It was never flashed, and was deleted.

Don't use QMK's Ctrl/GUI swap (`CG_SWAP`) instead. It swaps after the lookup, so
Ctrl+Left written in the table would come out as Super+Left, and its setting is saved
separately by QMK.

### The translation

Two functions, because the home row and the shortcuts change in different ways:

- `os_translate()` is for **shortcuts**, by meaning: exact pairs first, then the same pairs with
  Shift added, then a general Ctrl/Cmd swap. It works in both directions, because macros need the
  way back too.
- `home_row_mod_to_pc()` is for **held modifiers**, by finger, and only Mac to PC. The keymap lookup
  uses it for mod-taps and for the layers' plain modifiers, and `os_translate()` for everything
  else. Macros never store held modifiers on their own.

<!-- os_translate: start -->

```c
static const uint16_t os_pairs[][2] = {
    // Mac, PC
    {G(KC_LEFT), KC_HOME},
    {G(KC_RGHT), KC_END},
    {A(KC_LEFT), C(KC_LEFT)},
    {A(KC_RGHT), C(KC_RGHT)},
    {A(KC_BSPC), C(KC_BSPC)},
    {A(KC_DEL), C(KC_DEL)},
    {KC_F14, KC_BRID},
    {KC_F15, KC_BRIU},
    {LCG(KC_SPC), G(KC_DOT)},         // emoji picker
    {A(S(KC_SLSH)), RALT(KC_SLSH)},   // ¿, only met in macros
    {A(KC_1), RALT(KC_1)},            // ¡, only met in macros
};

// 5-bit mods, either hand. Both or neither held: nothing to swap.
static uint8_t swap_ctl_gui(uint8_t mods) {
    bool ctl = mods & MOD_LCTL;
    bool gui = mods & MOD_LGUI;
    return ctl != gui ? mods ^ (MOD_LCTL | MOD_LGUI) : mods;
}

uint16_t os_translate(uint16_t keycode, bool to_pc) {
    uint8_t from = to_pc ? 0 : 1;
    for (uint8_t i = 0; i < ARRAY_SIZE(os_pairs); i++) {
        if (keycode == os_pairs[i][from]) {
            return os_pairs[i][!from];
        }
    }
    if (IS_QK_MODS(keycode) && (keycode & QK_LSFT)) {
        for (uint8_t i = 0; i < ARRAY_SIZE(os_pairs); i++) {
            if ((keycode & ~QK_LSFT) == os_pairs[i][from]) {
                return S(os_pairs[i][!from]);
            }
        }
    }
    if (IS_QK_MODS(keycode)) {
        return (swap_ctl_gui(QK_MODS_GET_MODS(keycode)) << 8) | QK_MODS_GET_BASIC_KEYCODE(keycode);
    }
    return keycode;
}

// Mac Option, Ctrl, Cmd, Shift -> PC Super, Alt, Ctrl, Shift, finger by finger.
// The ring finger is Left Alt on the right hand too: Right Alt is AltGr. AltGr
// itself (X, . and KC_ALGR on the layers) isn't touched.
uint16_t home_row_mod_to_pc(uint16_t keycode) {
    switch (keycode) {
        case KC_LALT:
            return KC_LGUI;
        case KC_LCTL:
            return KC_LALT;
        case KC_LGUI:
            return KC_LCTL;
        case QK_MOD_TAP ... QK_MOD_TAP_MAX: {
            uint8_t tap = QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
            switch (QK_MOD_TAP_GET_MODS(keycode)) {
                case MOD_LALT:
                    return LGUI_T(tap);
                case MOD_LCTL:
                case MOD_RCTL:
                    return LALT_T(tap);
                case MOD_LGUI:
                    return LCTL_T(tap);
                case MOD_RGUI:
                    return RCTL_T(tap);
            }
            return keycode;
        }
        default:
            return keycode;
    }
}
```

<!-- os_translate: end -->

**Skip `home_row_mod_to_pc()` on the Extra layer** (item 14 in `miryoku-plan.md`), if it exists by
then. Its home row already has Super, Alt, Ctrl, Shift, so translating it would scramble it.

The wheel keys and `MAC_GLOBE` belong in the keymap lookup only, not in `os_pairs`: swap
`MS_WHLU`/`MS_WHLD` and `MS_WHLL`/`MS_WHLR`, and turn `MAC_GLOBE` into `KC_LGUI`. `MAC_GLOBE` is in
the keymap's custom keycode enum, so move that enum to a shared header.

### Changing profile safely

QMK looks a key up again on release. If the profile changes while a key is down, the release
gives a different keycode and a modifier can stay stuck. So:

- Detection and the manual key only set a *wanted* profile.
- `housekeeping_task_user()` applies it once every `matrix_get_row()` is 0, no macro is playing
  or recording, and `caps_lock_release_at` and `shot_pending` are clear.
- Applying it means `clear_keyboard()`, set the profile, show `MAC` or `LINUX` on the screen
  with `oled_show_message()`.

### Saving

Use `eeconfig_read_kb()`/`eeconfig_update_kb()`. That 32-bit slot exists already and nothing on
this board uses it.

**Don't add fields to `user_config_t` or change `EECONFIG_USER_DATA_VERSION`.** That wipes the
user's macros and tapping terms.

- Bits 0–1: mode (0 `AUTO`, 1 `MAC`, 2 `PC`). Treat 3 as `AUTO`.
- Bit 2: last detected system (0 Mac, 1 PC).
- Bits 8–15 may hold a leftover from the removed timer. Change only your own bits.
- Write only when a value changes; the EEPROM is emulated in flash.

### The two halves

Only the master needs to know the system. The other half looks keys up just to decide which
lights are on, and the translation never turns a key on or off. `SPLIT_DETECTED_OS_ENABLE` isn't
needed.

## Steps

One at a time, as the root `CLAUDE.md` asks: implement, compile, hand over
`qmk flash -kb sofle_choc -km miryoku` (once per half), wait for the user's result, then commit.
Ask before folding commits into the Sofle one.

### Step 1: translation and the manual key

No detection yet, so everything can be tested by hand on both computers.

1. Add `os_keys.c` and `os_keys.h`: the profile, the mode, `os_translate()`, the two overrides
   and the saved bits. Read the bits in `keyboard_post_init_user()`.
2. Add a custom keycode `OS_MODE` at the **end** of the enum, on Media `6,0`: the last key of the
   second `_MEDIA` row, `XXXXXXX` after `RM_SPDD`. Each press goes `AUTO` → `MAC` → `PC` and
   shows it, for example `AUTO` over `MAC`. The layer light turns on by itself.
3. Fix the code that compares keycodes, since the home row has other mod-taps on the PC:
   - `is_tuned_hrm()`: compare the tap key (F, J, D, K) of any mod-tap, not `HM_*`.
   - `get_tapping_term()`: the same, by tap key. A and `;` use `HRM_ALT`, S and L `HRM_CTRL`, D
     and K `HRM_CMD`, F and J `HRM_SHIFT`. The saved terms stay with the finger.
   - `media_knob_pick()`: it gets the translated modifier, so it would tune the wrong finger.
     Pass it `keycode_at_keymap_location_raw(_MEDIA, row, col)`.
4. On the tapping-term panel (`render_terms()` in `miryoku_kb.c`), label the rows
   `SUPER`, `ALT`, `CTRL`, `SHIFT` on the PC, instead of `OPT`, `CTRL`, `CMD`, `SHIFT`.
5. Rename nothing else. `HRM_CMD` and the `MAC`-style macros stay as the reference; say so in a
   comment.

Test on the Mac with `AUTO` and `MAC`: nothing has changed. On the PC with `PC`: home row mods,
clipboard, line and word keys, zoom, brightness, wheel, emoji, Globe as Super, the term panel.
Power-cycle and check that the mode was kept.

### Step 2: special keys and macros

1. **Spanish:** in `process_record_user()`, skip `spanish_sequence()` on the PC so AltGr+N, Y and
   `/` go out as they are. Caps Word already allows AltGr; check Ñ and Ü.
2. **Option+`'`:** on the PC, only Left Alt+`'` (S held) types a backtick. AltGr+`'` must pass through,
   because it gives a plain `'` there.
3. **Screenshots:** `shot_key()` and `housekeeping_task_user()` send Mac chords with
   `tap_code16()`, which skips the lookup. Choose the chord by profile (see the table above).
4. **Macros:** they are stored as sent, so a Mac macro would send Super+C on the PC.
   - Use the spare `macro_t.reserved` byte as the profile it was recorded on: 0 Mac, 1 PC.
     It has always been written as 0, so saved macros are read as Mac ones and nothing is lost.
     Set it in `macro_start_recording()`, after `macro_backup` is taken.
   - In `macro_play_task()`, if that differs from the current profile, send
     `os_translate(key, to_pc)`.
   - Keep recording ñ, ü and ¿ through `spanish_sequence()` on both systems. ñ and ü are a dead
     key plus a letter, which works on both. ¿ is stored as Option+Shift+`/`: on the PC, record
     `RALT(KC_SLSH)` instead, to match the tag.
   - `macro_record_key()` folds right-hand mods into left ones. On the PC, AltGr has to stay
     right (`RALT(kc)`), or ¡ and the other AltGr characters are lost.

Test: ñ Ñ ü Ü ¿ ¡ on both; a macro with copy, paste, a word jump and ñ, recorded on each
computer and played on the other; the user's existing macros still there; all three screenshot
gestures on both.

### Step 3: automatic detection

1. `OS_DETECTION_ENABLE = yes` in `rules.mk`.
2. `process_detected_host_os_user()`: `OS_MACOS` and `OS_IOS` want `MAC`; `OS_LINUX` and
   `OS_WINDOWS` want `PC`; `OS_UNSURE` changes nothing. Save the last system if it changed.
3. Clear QMK's counters on a reconnect. QMK guesses from the string-descriptor requests it has
   counted and never clears the count itself, so a BIOS followed by Linux is added together. Done
   in `notify_usb_device_state_change_user()`, **only while the USB driver is in `USB_READY`**:
   the computer hasn't given the board an address yet, and it asks for strings after that. At
   power-on, `SPLIT_USB_DETECT` holds up the main loop, so the first reset is handled after the
   requests were counted. Checking the previous state instead (this plan's first version) was
   wrong: a suspend can come before that first reset.
4. Don't use `OS_DETECTION_KEYBOARD_RESET`: it reboots the board on every reconnect. Don't use
   `OS_DETECTION_DEBUG_ENABLE` as it is: its 50-entry buffer has no bounds check. To debug, show
   `detected_host_os()` on the screen.

Test in `AUTO`, noting what the screen shows each time:

| Case | Expected |
| --- | --- |
| Plug into the Mac, then the PC, and back | Right system within about a second |
| PC cold boot with the board plugged in | `LINUX` once the desktop is up |
| PC restart, and Mac restart | Right system afterwards |
| Sleep and wake on each | No change of system, no stuck modifier |
| Through the user's dock or hub, if any | Right system, or the last one kept |
| Mode forced to the other system | Detection is ignored |
| Switching while a home row mod is held | Nothing stuck after release |

### Step 4: docs

- `CLAUDE.md`: the profiles, `os_keys.c`, the saved bits, "don't change the EEPROM version", the
  counter clearing and why. It says this keymap is for macOS in several places.
- `readme.md`: a "Mac and Linux" section with the table above and the manual key.
- `guide/gen_guide.py`: add `OS_MODE` to the token list, and the Linux names if the user wants
  them. Then run it from the repo root to rebuild `miryoku-guide.html`.
- The Media diagram in `keymap.c`, and its header comment.
- `miryoku-plan.md`: the numbered steps with dates and test results, and item 8 closed.
- Lint the Markdown with
  `npx -y markdownlint-cli2 --config ~/.config/nvim/.markdownlint.yaml <file>`.

## Risks

- **Wrong guess.** Detection is a heuristic, and hubs and KVM switches can fool it. The manual
  key is the answer, so step 1 comes first.
- **BIOS and disk-password screens.** It isn't known what the BIOS makes QMK guess. Letters and
  digits are the same in both profiles, so typing there works either way.
- **Late counter clearing.** If the main loop is slow to see a reset, new requests could be
  cleared too. The result would be `OS_UNSURE`, which keeps the last system.
- **PC switched off but still powering USB.** The bus is suspended, so a key press resets the
  board after 5 s (step 27's recovery). With no computer answering, `SPLIT_USB_DETECT` and the
  split watchdog may then restart both halves every few seconds until the PC boots. Test with
  the PC off: press a key, wait 10 s, look at the lights and screens, then boot and check that
  the keyboard works in the BIOS.
- **Speculative Hold on Ctrl.** D and K are Ctrl on the PC, so Ctrl is sent on key down. That is
  wanted there (instant Ctrl+click). It was only unwanted on the Mac.

## Open questions for the user

1. **Copy in a terminal.** The Copy key sends Ctrl+C on Linux, which interrupts the running
   program in a terminal; terminals use Ctrl+Shift+C and V. Ctrl+Insert and Shift+Insert work in
   many apps and terminals and could be used instead. The plan assumes plain Ctrl+C and Ctrl+V.
2. **Super opening the launcher.** Holding A or `;` and letting go without another key may open
   KDE's launcher. Try it first. If it's annoying, either turn the shortcut off in KDE or send a
   harmless key before releasing Super. The Globe thumb should keep opening it.

## Automatic check of the translation

Before flashing step 1, run both functions on the computer. Compile them with `gcc`, using
`-Iquantum -Iquantum/keymap_extras -Iquantum/sequencer`. Check every shortcut in the table in both
directions, every home row mod on both hands, and the keys that must not change: Shift mod-taps,
AltGr on X and `.`, layer thumbs, `KC_TRNS`, `KC_NO`. The code above passed this on 2026-12-27.
