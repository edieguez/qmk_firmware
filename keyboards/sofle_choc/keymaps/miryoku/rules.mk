# Pro Micro footprint RP2040 clone. rp2040_ce is the target for generic
# clones; sparkfun_pm2040 is for real SparkFun boards.
CONVERT_TO = rp2040_ce

ENCODER_MAP_ENABLE = yes
CAPS_WORD_ENABLE = yes
MOUSEKEY_ENABLE = yes
WPM_ENABLE = yes # bongocat on the slave OLED

# Presses count as soon as the switch closes (5 ms sooner than QMK's
# default); releases are still debounced, so no chatter.
DEBOUNCE_TYPE = asym_eager_defer_pk

# Screens, keylog, messages, sleep and the stuck-USB recovery (the
# keyboard-level hooks the stock sofle_choc.c doesn't define).
SRC += miryoku_kb.c lib/bongocat.c
