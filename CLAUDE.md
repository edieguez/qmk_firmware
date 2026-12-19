# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

This is a personal fork (`edieguez/qmk_firmware`, remote `origin`) of [QMK Firmware](https://github.com/qmk/qmk_firmware) (remote `upstream`), a C firmware for mechanical keyboards targeting AVR and ARM (ChibiOS) microcontrollers. The active work in this checkout is the user's Miryoku layout for their two personal keyboards, as keymaps on the stock boards: `keyboards/sofle_choc/keymaps/miryoku/` (Sofle Choc, RP2040) and `keyboards/lily58/keymaps/miryoku/` (Lily58 rev1, ATmega32u4), both for macOS. Until 2026-12-14 they were keyboards of their own, `keyboards/soflecat/` and `keyboards/lily58cat/` (in git history). It's not upstream QMK feature development; see "Handoff" at the end. Each keymap's `CLAUDE.md` has detailed, load-bearing notes for that board; read it before touching the folder.

The `qmk` CLI is installed in a virtualenv (`qmk doctor` reports CLI 1.1.8) — prefer it over raw `make` where a `qmk` subcommand exists.

## Build & compile commands

Run from the repo root.

```bash
# Compile a specific keyboard+keymap
qmk compile -kb <keyboard> -km <keymap>
make <keyboard>:<keymap>              # equivalent make form, colons/slashes in keyboard name become underscores in the target

# Compile with an environment override (e.g. converting a keyboard.json's pinout to a different MCU)
qmk compile -kb <keyboard> -km <keymap> -e CONVERT_TO=<target>

# Flash (only meaningful when a programmer/DFU is wired up — many boards flash via UF2 drag-and-drop instead)
make <keyboard>:<keymap>:flash

# Scaffold a new keymap from the keyboard's default
qmk new-keymap -kb <keyboard>

# List all known keyboards / show info for one
qmk list-keyboards
qmk info -kb <keyboard>
```

Full compiles (`make all`, `make <keyboard>:all`) build every keymap for every keyboard and are extremely slow — avoid unless specifically asked to verify broad compatibility. When iterating on one keyboard/keymap, always scope the build to it.

## Linting & formatting

```bash
# Validate a keyboard's info.json/keyboard.json and layout data (what CI runs on keyboard PRs)
qmk lint --strict --keyboard <keyboard>
qmk info -l --keyboard <keyboard>

# Auto-format changed files (what CI runs for core/driver/platform PRs)
qmk format-c --core-only <file...>     # clang-format, core C/H files
qmk format-python <file...>            # yapf
qmk format-text <file...>              # misc text formatting (json, md, mk...)

# CI-only integrity checks — rarely needed locally
qmk ci-validate-keyboard-targets
qmk ci-validate-aliases
```

`clang-format` config is at `.clang-format` (Google-based, 4-space indent, 1000-col limit); pass `-style=file` if invoking `clang-format` directly instead of via `qmk format-c`. Some files intentionally wrap sensitive macros (e.g. `LAYOUT(...)`) in `// clang-format off` / `// clang-format on` — don't strip those guards.

## Tests

```bash
# C unit tests (Google Test/Mock, run via qmk's wrapper — what CI runs)
qmk test-c -j $(nproc)

# Equivalent make forms
make test:all                          # every C unit test
make test:<substring>                  # filter by name, e.g. make test:tap_hold_configurations
make test:<feature>:<substring>        # e.g. make test:retro_shift:tap_hold_configurations
make test:all DEBUG=1                  # forward debug console output to stderr

# Python unit tests (CLI/lib/python) — nose2, config in nose2.cfg (start-dir lib/python/qmk/tests)
python3 -m nose2
```

C unit tests live under `tests/<feature>/` (see `tests/` for the current list: `basic`, `combo`, `tap_dance`, `caps_word`, etc.), each with its own `rules.mk`/`testlist.mk`, and are compiled with the host's native compiler (not cross-compiled for a keyboard) — failures can be debugged directly with gdb against the binaries in `build/test/`.

## Architecture

QMK is layered from generic to specific; a given symbol may be defined/overridden at any of these levels, with more specific levels winning:

- **`tmk_core/`** — the historical core (`protocol/`, USB HID handling via LUFA/ChibiOS-USB).
- **`platforms/`** — MCU-family glue: `avr/`, `chibios/` (ARM), and `platforms/test/` (host-native, used for unit tests). Defines low-level GPIO/timer/EEPROM/bootloader primitives that everything above builds on.
- **`quantum/`** — the shared feature layer nearly all keyboards use: keymap/layer engine (`action*.c`), `process_keycode/` (one file per feature: tap dance, combos, leader key, unicode, etc.), `rgb_matrix/`, `rgblight/`, `encoder/`, `split_common/` (split-keyboard transport), `painter/` (Quantum Painter display driver), `sequencer/`.
- **`drivers/`** — peripheral chip drivers (OLED controllers, LED drivers, sensors) consumed by `quantum/` features.
- **`keyboards/<vendor>/<board>/`** — one keyboard: `keyboard.json` (data-driven config: MCU, matrix pins, layouts, RGB matrix positions — validated against `data/schemas/keyboard.jsonschema`), a keyboard-level `.c`/`.h` for board-specific hooks (`*_kb()` functions), and `keymaps/<name>/` subfolders each with `keymap.c` (the `keymaps[][MATRIX_ROWS][MATRIX_COLS]` array via the board's `LAYOUT()` macro), optional `config.h`, `rules.mk` (per-keymap feature flags), and optional `encoder_map[]` when `ENCODER_MAP_ENABLE` is set.
- **`layouts/`** — community layout definitions (e.g. `ortho_4x12`) shareable across keyboards that implement the same physical layout.
- **`users/`** — legacy userspace dirs (per repo policy, new user-keymap/userspace contributions to upstream are no longer accepted; this only matters for old boards).
- **`data/`** — the data-driven build system's source of truth: JSON Schemas (`data/schemas/`) that `keyboard.json`/`info.json`/keymap JSON are validated against, plus `constants/`, `mappings/` (keycode aliases), and `templates/` used by `qmk new-keyboard`/`qmk new-keymap`.
- **`builddefs/`** — the make build system itself (`build_keyboard.mk`, `build_test.mk`, etc.) — this is what turns `keyboard.json` + `keymap.c` into a `.hex`/`.uf2`/`.bin`. Keyboard-level `.c` auto-inclusion is name-matched here (`keyboards/<kb>/<kb>.c`; a mismatch silently drops its hooks, which once hid the Sofle's OLED code).
- **`lib/python/qmk/`** — the `qmk` CLI itself (Milc-based); `lib/python/qmk/tests` is what `nose2` runs against.
- **`tests/`** — C unit tests for `quantum/` features (see Tests section above).
- **`docs/`** — VitePress-powered docs source for docs.qmk.fm; preview locally with `qmk docs -b`.

Most stray `.hex`/`.bin`/`.uf2` files at the repo root are local build artifacts from `qmk compile`/`make`, not tracked/meaningful source.

## Coding conventions (C)

- 4-space soft-tab indent, opening brace at end of line, closing brace aligned with the block's opening statement; always use optional braces (`if (x) { return; }`, never brace-less).
- `#pragma once` for header guards, not `#ifndef`/`#define`.
- Line length is generally unbounded; if wrapping, prefer not wider than 76 columns.
- Match the style of surrounding code over these rules when the two conflict in existing files.

## Handoff (state as of 2026-12-14)

### Branches

- **`miryoku` is the live branch:** exactly two commits on top of upstream `master` (`8c04f471f6` at the 2026-12-14 rewrite), one adding `keyboards/lily58/keymaps/miryoku/`, one adding `keyboards/sofle_choc/keymaps/miryoku/` and this file. Keep it that way: fold changes into the commit of the board they touch (ask first), and rebase onto upstream rather than merging. Upstream `master` contains the rgblight fix `#26481` the Lily58's split underglow needs, so no QMK change is carried. The history before the rewrite is on `backup/miryoku-before-rewrite`.
- `master` (`e1faef303d`) and `soflecat` (`222319a4c7`) are older lines from before the move to the stock boards. Ask before moving or deleting them, and before any force push.
- Check `git log --oneline upstream/master..miryoku` before trusting these hashes.

### How the user works (follow strictly)

- **One step at a time:** implement, compile, report the flash size, hand over the flash command, wait for the user's test result, then commit. Don't start the next step unprompted. When the user says to work on one board only, leave the other alone.
- **Commit messages:** one plain subject line (several changes joined with `;`), no body, **no Claude co-author/attribution line**.
- **Only change the two keymap folders** (`keyboards/sofle_choc/keymaps/miryoku/`, `keyboards/lily58/keymaps/miryoku/`). Never edit the stock keyboard files or upstream QMK files (`quantum/`, `platforms/`, `builddefs/`…), even for a real QMK bug: put the workaround in the keymap folder (`miryoku_kb.c`, `rules.mk` with `SRC`/`OPT_DEFS`, new files). Upstream's own commits cherry-picked from `develop` are fine.
- **No leftover git worktrees or stashes.** Park untested work on a clearly named WIP branch.
- **The user flashes the boards themselves.** Hand over the command; never copy onto a bootloader drive.
- **History is curated:** logical commits, no dead ends. Fold fixes into the commit they belong to while it's unpushed, and ask first.
- **Keys are named by matrix `[row,col]`** from `keyboard.json`: left rows 0–4, right rows 5–9, column 0 is the outer edge on both halves, row 4/9 = inner key or knob click at column 5 and thumbs at columns 4 → 1 (column 4 is the big resting key; the Sofle also has column 0). Both keymap `CLAUDE.md` files carry the diagram.

### Technical traps

- **The stock board files define some hooks.** `sofle_choc.c` defines `oled_init_kb()`/`oled_task_kb()`, so the Sofle keymap uses `oled_init_user()`/`oled_task_user()`; the other `*_kb` hooks live in each keymap's `miryoku_kb.c`, compiled from its `rules.mk`. A new stock hook upstream shows up as a duplicate-symbol build error.
- **Lily58 flash depends on the compiler.** Measured with this Mac's Homebrew `avr-gcc@8` (the biggest-output compiler): 27,692 B of 28,672 on 2026-12-14. Measure every change against the same compiler. No `snprintf` and no floats on AVR. OS auto-detection won't fit.
- **Toolchains on this Mac:** `arm-none-eabi-gcc` (Sofle) and the keg-only `avr-gcc@8` and `avr-binutils` (Lily58) are on `PATH` through `CUSTOM_PATH` in `~/.zsh/zsh-config/system/environment.local.sh` (git-ignored, this machine only). avrdude 8.3's config was updated on 2026-12-14; the old one is `/opt/homebrew/etc/avrdude.conf.8.1.bak`.
- **Stale build cache after moving files:** delete `.build/obj_<kb>_<keymap>/` if make complains about an old path. Always confirm the compile succeeded before trusting a `cmp` of firmware files; a failed build leaves the old file in place.
- **The layouts are shared.** Base, the Miryoku layers, the home row mod tuning, the Caps/Screenshot keys and the left OLED screen are the same on both boards; port changes to both unless the user says otherwise. Sofle-only: fifth thumbs, knobs, Adjust, macros, Inertia mouse, per-key lights, bongocat. Lily58-only: underglow handling, the AVR split lock, the flash budget.
- **Editor errors:** clangd shows bogus errors in keymap files because it doesn't know QMK's include paths. Trust `qmk compile`.
- **Something else in the user's setup has run `git stash` operations and rewritten files** (editor or another tool). If stashes, conflicts or reverted edits appear unexpectedly, inspect before acting.

### Open work

- Backlog and history: `keyboards/sofle_choc/keymaps/miryoku/miryoku-plan.md` ("Pending" and "To review later": stuck-USB DarkWake on Mac sleep, dead keys while coding, Boot key, window tiling, Lily58 additions that fit the freed flash).
- Squash each board's history into one commit on top of upstream when the user asks.
