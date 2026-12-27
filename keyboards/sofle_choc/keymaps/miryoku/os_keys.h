// Copyright 2026 edieguez
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "quantum.h"

// Which computer the board is plugged into, see os_keys.c. keymap.c holds the
// Mac's keys; on a PC the keymap lookup translates them.
bool os_is_pc(void);
void os_init(void);
// The OS_MODE key: detect the system, always the Mac, always the PC. Saved.
void os_next_mode(void);
// Switches to the wanted system once no key is down. `busy` puts it off.
void os_task(bool busy);
