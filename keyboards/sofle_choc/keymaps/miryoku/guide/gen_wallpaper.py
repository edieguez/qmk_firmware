# Renders a wallpaper of plain Miryoku (Manna Harbour's defaults with
# QWERTY letters and the vi variant of Nav, Mouse and Media): its 36 keys and the Base, Nav, Mouse, Media, Num, Sym, Fun and
# Button layers, read from Miryoku QMK's generated layer file. Not this
# board's keymap.
#
# Usage, from the repository root:
#   python3 keyboards/sofle_choc/keymaps/miryoku/guide/gen_wallpaper.py <miryoku_layer_alternatives.h> <out.html>
# then screenshot out.html at the screen size (see the guide's notes).
import json, re, sys

alt_path, out_path = sys.argv[1], sys.argv[2]
src = open(alt_path).read()

def layer(name):
    m = re.search(r'#define MIRYOKU_ALTERNATIVES_%s \\\n(.*?)(?:\n\n|\n?\Z)' % name, src, re.S)
    body = m.group(1).replace('\\\n', ' ')
    toks = [t.strip() for t in re.split(r',(?![^()]*\))', body) if t.strip()]
    assert len(toks) == 40, (name, len(toks))
    return toks

LAYERS = [('base', 'BASE_QWERTY'), ('nav', 'NAV_VI'), ('mouse', 'MOUSE_VI'), ('media', 'MEDIA_VI'),
          ('num', 'NUM'), ('sym', 'SYM'), ('fun', 'FUN'), ('button', 'BUTTON')]

SYM = {'MINS': '-', 'EQL': '=', 'LBRC': '[', 'RBRC': ']', 'BSLS': '\\', 'SCLN': ';', 'QUOT': "'", 'COMM': ',',
       'DOT': '.', 'SLSH': '/', 'GRV': '`', 'AMPR': '&', 'ASTR': '*', 'AT': '@', 'CIRC': '^', 'COLN': ':',
       'DLR': '$', 'EXLM': '!', 'HASH': '#', 'LCBR': '{', 'RCBR': '}', 'LPRN': '(', 'RPRN': ')', 'PERC': '%',
       'PIPE': '|', 'PLUS': '+', 'TILD': '~', 'UNDS': '_'}
NAMES = {'ESC': 'Esc', 'SPC': 'Space', 'TAB': 'Tab', 'ENT': 'Enter', 'BSPC': 'Bksp', 'DEL': 'Del',
         'LEFT': '←', 'RGHT': '→', 'UP': '↑', 'DOWN': '↓', 'HOME': 'Home', 'END': 'End', 'PGUP': 'PgUp',
         'PGDN': 'PgDn', 'INS': 'Ins', 'MPRV': '⏮', 'MNXT': '⏭', 'MPLY': '⏯', 'MSTP': '⏹', 'MUTE': 'Mute',
         'VOLU': 'Vol+', 'VOLD': 'Vol−', 'PSCR': 'PrtSc', 'SCRL': 'ScrLk', 'PAUS': 'Pause', 'APP': 'Menu',
         'MS_L': 'Ptr ←', 'MS_R': 'Ptr →', 'MS_U': 'Ptr ↑', 'MS_D': 'Ptr ↓', 'WH_L': 'Whl ←', 'WH_R': 'Whl →',
         'WH_U': 'Whl ↑', 'WH_D': 'Whl ↓', 'BTN1': 'Click', 'BTN2': 'Right click', 'BTN3': 'Middle',
         'LGUI': '⌘ Cmd', 'LALT': '⌥ Opt', 'LCTL': '⌃ Ctrl', 'LSFT': '⇧ Shift', 'ALGR': 'AltGr'}
MODS = {'LGUI': 'Cmd', 'LALT': 'Opt', 'LCTL': 'Ctrl', 'LSFT': 'Shift', 'ALGR': 'AltGr'}
HOLD_LAYER = {'U_MEDIA': 'Media', 'U_NAV': 'Nav', 'U_MOUSE': 'Mouse', 'U_SYM': 'Sym', 'U_NUM': 'Num',
              'U_FUN': 'Fun', 'U_BUTTON': 'Button'}

def basic(k):
    k = k.replace('KC_', '')
    if re.fullmatch(r'[A-Z0-9]', k):
        return k
    if re.fullmatch(r'F\d+', k):
        return k
    return SYM.get(k) or NAMES.get(k) or k

def label(t):
    """(tap, hold, class)"""
    if t in ('U_NP', 'U_NA', 'U_NU'):
        return ('', None, 'off')
    m = re.fullmatch(r'LT\((\w+),\s*(\w+)\)', t)
    if m:
        return (basic(m.group(2)), HOLD_LAYER[m.group(1)], 'layer')
    m = re.fullmatch(r'(LGUI|LALT|LCTL|LSFT|ALGR)_T\((\w+)\)', t)
    if m:
        return (basic(m.group(2)), MODS[m.group(1)], 'spanish' if m.group(1) == 'ALGR' else 'hrm')
    m = re.fullmatch(r'TD\(U_TD_(\w+)\)', t)
    if m:
        what = m.group(1)
        name = 'Boot' if what == 'BOOT' else HOLD_LAYER.get(what, what.title())
        if what in ('U_BASE', 'U_EXTRA', 'U_TAP'):
            name = what[2:].title()
            return (name, '2× default', 'extra')
        return (name, '2× boot' if what == 'BOOT' else '2× lock', 'extra')
    clip = {'U_UND': 'Undo', 'U_CUT': 'Cut', 'U_CPY': 'Copy', 'U_PST': 'Paste', 'U_RDO': 'Redo'}
    if t in clip:
        return (clip[t], None, 'clip')
    if t.startswith('RGB_'):
        return ({'RGB_TOG': 'RGB on/off', 'RGB_MOD': 'Effect+', 'RGB_HUI': 'Hue+', 'RGB_SAI': 'Sat+', 'RGB_VAI': 'Light+'}[t], None, 'rgb')
    if t == 'OU_AUTO':
        return ('USB/BT', None, 'key')
    if t == 'CW_TOGG':
        return ('Caps Word', None, 'key')
    k = t.replace('KC_', '')
    if k in MODS:
        return (NAMES[k], None, 'mod')
    return (basic(t), None, 'key')

layers = [dict(id=i, keys=[label(t) for t in layer(n)]) for i, n in LAYERS]
# Miryoku's 3x5+3: columns with a little stagger, thumbs below.
stagger = [0.3, 0.1, 0, 0.1, 0.2]
pos = []
for r in range(3):
    for c in range(10):
        x = c + (1.2 if c >= 5 else 0)
        pos.append(dict(x=x, y=r + stagger[c if c < 5 else 9 - c]))
for c in range(10):
    x = c + (1.2 if c >= 5 else 0)
    pos.append(dict(x=x, y=3.45, present=2 <= c <= 7))
data = dict(layers=layers, pos=pos)
tpl = open('keyboards/sofle_choc/keymaps/miryoku/guide/wallpaper_miryoku.html').read()
open(out_path, 'w').write(tpl.replace('/*DATA*/null', json.dumps(data, ensure_ascii=False)))
print('ok')
