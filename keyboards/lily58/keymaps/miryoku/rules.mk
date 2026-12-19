# Features the stock rev1 leaves off.
RGBLIGHT_ENABLE = yes
BOOTMAGIC_ENABLE = yes
EXTRAKEY_ENABLE = yes
LTO_ENABLE = yes

CAPS_WORD_ENABLE = yes
MOUSEKEY_ENABLE = yes

# Presses count as soon as the switch closes (5 ms sooner than QMK's
# default); releases are still debounced, so no chatter.
DEBOUNCE_TYPE = asym_eager_defer_pk

# Size savers for the 28 KB ATmega32u4.
MAGIC_ENABLE = no
SPACE_CADET_ENABLE = no
GRAVE_ESC_ENABLE = no

# Screens, underglow messages, keylog and the boot colour sync (the
# keyboard-level hooks; the stock rev1 has none of its own).
SRC += miryoku_kb.c

# Real split shared-memory lock on AVR, where QMK's is a no-op (see split_lock.c)
OPT_DEFS += -DPLATFORM_SUPPORTS_SYNCHRONIZATION
SRC += split_lock.c
