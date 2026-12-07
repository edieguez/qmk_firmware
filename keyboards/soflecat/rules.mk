# Board settings shared by every keymap.

# Pro Micro footprint RP2040 clone. rp2040_ce is the target for generic
# clones; sparkfun_pm2040 is for real SparkFun boards.
CONVERT_TO = rp2040_ce

WPM_ENABLE = yes # bongocat on the slave OLED

SRC += lib/bongocat.c
