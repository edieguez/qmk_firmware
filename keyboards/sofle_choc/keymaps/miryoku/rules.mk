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

# Tells the Mac from the Linux PC, see os_keys.c.
OS_DETECTION_ENABLE = yes

# Screens, keylog, messages, sleep and the stuck-USB recovery (the
# keyboard-level hooks the stock sofle_choc.c doesn't define).
SRC += miryoku_kb.c os_keys.c lib/bongocat.c

# Measurement build: qmk compile -kb sofle_choc -km miryoku -e SCAN_RATE=yes
# shows each half's matrix scans per second on its screen (the master's in
# place of the keylog, the slave's in place of the WPM). Not for daily use.
ifeq ($(strip $(SCAN_RATE)), yes)
    OPT_DEFS += -DDEBUG_MATRIX_SCAN_RATE
endif
