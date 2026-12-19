# Regenerates ../miryoku-guide.html from the Miryoku keymap and keyboard.json.
# Run from the repository root: python3 keyboards/sofle_choc/keymaps/miryoku/guide/gen_guide.py
import json, re

kb = json.load(open('keyboards/sofle_choc/keyboard.json'))
layout = kb['layouts']['LAYOUT']['layout']
src = open('keyboards/sofle_choc/keymaps/miryoku/keymap.c').read()
km = src[src.index('keymaps[][MATRIX_ROWS]'):src.index('// clang-format on')]
blocks = re.findall(r'\[(_\w+)\] = LAYOUT\((.*?)\n    \)', km, re.S)

CMD, OPT, CTRL, SHIFT = '⌘', '⌥', '⌃', '⇧'

# token -> (tap label, hold label, description, class)
M = {}
def k(tok, tap, desc, cls='key', hold=None):
    M[tok] = dict(tap=tap, hold=hold, desc=desc, cls=cls)

for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ':
    k('KC_' + c, c, f'Letter {c}.', 'alpha')
for d in '0123456789':
    k('KC_' + d, d, f'Digit {d}.', 'num')
for n in range(1, 13):
    k(f'KC_F{n}', f'F{n}', f'Function key F{n}.', 'fn')

sym = {
    'KC_MINS': ('-', 'Minus.'), 'KC_EQL': ('=', 'Equals.'), 'KC_LBRC': ('[', 'Left bracket.'),
    'KC_RBRC': (']', 'Right bracket.'), 'KC_BSLS': ('\\', 'Backslash.'), 'KC_SCLN': (';', 'Semicolon.'),
    'KC_COMM': (',', 'Comma.'), 'KC_DOT': ('.', 'Period.'), 'KC_SLSH': ('/', 'Slash.'),
    'KC_GRV': ('`', 'Backtick. A dead key on U.S. International – PC: type Space after it.'),
    'KC_AMPR': ('&', 'Ampersand.'), 'KC_ASTR': ('*', 'Asterisk.'), 'KC_AT': ('@', 'At sign.'),
    'KC_CIRC': ('^', 'Caret. A dead key on U.S. International – PC: type Space after it.'),
    'KC_COLN': (':', 'Colon.'), 'KC_DLR': ('$', 'Dollar.'), 'KC_EXLM': ('!', 'Exclamation mark.'),
    'KC_HASH': ('#', 'Hash.'), 'KC_LCBR': ('{', 'Left brace.'), 'KC_RCBR': ('}', 'Right brace.'),
    'KC_LPRN': ('(', 'Left parenthesis.'), 'KC_RPRN': (')', 'Right parenthesis.'),
    'KC_PERC': ('%', 'Percent.'), 'KC_PIPE': ('|', 'Pipe.'), 'KC_PLUS': ('+', 'Plus.'),
    'KC_TILD': ('~', 'Tilde. A dead key on U.S. International – PC: type Space after it.'),
    'KC_UNDS': ('_', 'Underscore.'),
}
for t, (l, d) in sym.items():
    k(t, l, d, 'sym')

k('KC_QUOT', "'", "Apostrophe. A dead key on U.S. International – PC: ' then a vowel gives á é í ó ú; ' then Space gives '. Option+' types a backtick (`) followed by a Space.", 'sym')
k('KC_ESC', 'Esc', 'Escape.', 'edit')
k('GRV_TILD', '` ~', 'Backtick; with Shift, tilde. Typed at once with a Space after it, since both are dead keys on U.S. International – PC (Num\'s ` and Sym\'s ~ stay dead keys, for accents like ~ then n = ñ).', 'sym')
k('KC_TAB', 'Tab', 'Tab.', 'edit')
k('KC_SPC', 'Space', 'Space.', 'edit')
k('KC_LEFT', '←', 'Left arrow.', 'nav'); k('KC_RGHT', '→', 'Right arrow.', 'nav')
k('KC_UP', '↑', 'Up arrow.', 'nav'); k('KC_DOWN', '↓', 'Down arrow.', 'nav')
k('KC_PGUP', 'PgUp', 'Page up.', 'nav'); k('KC_PGDN', 'PgDn', 'Page down.', 'nav')
k('OS_HOME', 'Line ⇤', f'Start of the line ({CMD}←). macOS Home only scrolls.', 'nav')
k('OS_END', 'Line ⇥', f'End of the line ({CMD}→). macOS End only scrolls.', 'nav')
k('CW_TOGG', 'Caps Word', 'Caps Word: capitals until the end of the word.', 'edit')
k('U_UNDO', 'Undo', f'Undo ({CMD}Z).', 'clip'); k('U_REDO', 'Redo', f'Redo ({SHIFT}{CMD}Z).', 'clip')
k('U_CUT', 'Cut', f'Cut ({CMD}X).', 'clip'); k('U_COPY', 'Copy', f'Copy ({CMD}C).', 'clip')
k('U_PSTE', 'Paste', f'Paste ({CMD}V).', 'clip')
k('S(KC_ENT)', f'{SHIFT}Enter', 'Shift+Enter: a new line without sending (chats, prompts, cells).', 'edit')
k('A(KC_BSPC)', f'{OPT}Bksp', 'Option+Backspace: delete the word before the cursor.', 'edit')
k('A(KC_DEL)', f'{OPT}Del', 'Option+Delete: delete the word after the cursor.', 'edit')
k('MAC_EMOJI', 'Emoji', f'Emoji and symbols picker ({CTRL}{CMD}Space).', 'mac')
k('MAC_LOCK', 'Lock', f'Lock the screen ({CTRL}{CMD}Q).', 'mac')
k('KC_MCTL', 'Mission Ctrl', 'Mission Control.', 'mac')
k('KC_LPAD', 'Launch\u00adpad', 'Launchpad.', 'mac')
k('OS_SHOT', 'Shot area', f'Area screenshot ({SHIFT}{CMD}4).', 'mac')
k('OS_BRIU', 'Bright+', 'Screen brightness up (F15).', 'media')
k('OS_BRID', 'Bright−', 'Screen brightness down (F14).', 'media')
k('G(KC_0)', 'Zoom 0', f'Reset the zoom ({CMD}0).', 'mac')
k('LCAG(KC_D)', 'Dictation', f'Dictation ({CTRL}{OPT}{CMD}D; bind it in System Settings).', 'mac')
k('LCAG(KC_N)', 'DND', f'Do Not Disturb ({CTRL}{OPT}{CMD}N; bind it in System Settings).', 'mac')
for t, l, d in [('KC_MPRV', '⏮', 'Previous track.'), ('KC_MNXT', '⏭', 'Next track.'), ('KC_MPLY', '⏯', 'Play/pause.'),
                ('KC_MSTP', '⏹', 'Stop.'), ('KC_MUTE', 'Mute', 'Mute.'), ('KC_VOLU', 'Vol+', 'Volume up.'),
                ('KC_VOLD', 'Vol−', 'Volume down.')]:
    k(t, l, d, 'media')
for t, l, d in [('RM_TOGG', 'RGB on/off', 'Lights on or off.'), ('RM_NEXT', 'Effect+', 'Next RGB effect (its name shows on the screen).'),
                ('RM_PREV', 'Effect−', 'Previous RGB effect.'), ('RM_HUEU', 'Hue+', 'Hue up.'), ('RM_HUED', 'Hue−', 'Hue down.'),
                ('RM_SATU', 'Sat+', 'Saturation up.'), ('RM_SATD', 'Sat−', 'Saturation down.'), ('RM_VALU', 'Light+', 'Brightness up.'),
                ('RM_VALD', 'Light−', 'Brightness down.'), ('RM_SPDU', 'Speed+', 'Effect speed up.'), ('RM_SPDD', 'Speed−', 'Effect speed down.')]:
    k(t, l, d, 'rgb')
for t, l, d in [('MS_LEFT', 'Ptr ←', 'Move the pointer left.'), ('MS_RGHT', 'Ptr →', 'Move the pointer right.'),
                ('MS_UP', 'Ptr ↑', 'Move the pointer up.'), ('MS_DOWN', 'Ptr ↓', 'Move the pointer down.'),
                ('MS_WHLL', 'Wheel ←', 'Scroll left.'), ('MS_WHLR', 'Wheel →', 'Scroll right.'),
                ('MS_WHLU', 'Wheel ↑', 'Scroll up.'), ('MS_WHLD', 'Wheel ↓', 'Scroll down.'),
                ('MS_BTN1', 'Click', 'Left click. Hold it to drag.'), ('MS_BTN2', 'Right click', 'Right click.'),
                ('MS_BTN3', 'Middle', 'Middle click.')]:
    k(t, l, d + ' The pointer accelerates smoothly and glides to a stop (Inertia mode).' if t.startswith('MS_') and 'BTN' not in t and 'WH' not in t else d, 'mouse')

# The Mac's natural scrolling flips the wheel, so the keymap swaps the wheel
# keys; the labels follow what the page does.
for t, l, d in [('WH_UP', 'Wheel ↑', 'Scroll up.'), ('WH_DOWN', 'Wheel ↓', 'Scroll down.'),
                ('WH_LEFT', 'Wheel ←', 'Scroll left.'), ('WH_RGHT', 'Wheel →', 'Scroll right.')]:
    k(t, l, d + ' The wheel keys are swapped for macOS natural scrolling, so the page moves the way the arrow points.', 'mouse')
mods = {'PNK_MOD': ('Option', OPT), 'RNG_MOD': ('Ctrl', CTRL), 'MID_MOD': ('Cmd', CMD), 'KC_LSFT': ('Shift', SHIFT)}
for t, (n, s) in mods.items():
    k(t, s + ' ' + n, f'Plain {n}, no timing: hold it with the layer to combine with the other hand.', 'mod')
k('KC_ALGR', '⌥ Right', 'Plain Right Option: with N, Y, / or 1 it types ñ, ü, ¿, ¡.', 'mod')

hrm = {'HM_A': ('A', 'Option'), 'HM_S': ('S', 'Ctrl'), 'HM_D': ('D', 'Cmd'), 'HM_F': ('F', 'Shift'),
       'HM_J': ('J', 'Shift'), 'HM_K': ('K', 'Cmd'), 'HM_L': ('L', 'Ctrl'), 'HM_SCLN': (';', 'Option')}
sym_of = {'Option': OPT, 'Ctrl': CTRL, 'Cmd': CMD, 'Shift': SHIFT}
for t, (l, m) in hrm.items():
    extra = ' Tuned for fast chords: a key on the other hand pressed and released while it is held counts as the modifier, and it is sent immediately for Shift/Cmd-click.' if m in ('Shift', 'Cmd') else ''
    k(t, l, f'Tap: {l}. Hold: {m}. Home row mod.' + extra, 'hrm', hold=sym_of[m] + ' ' + m)
k('AG_X', 'X', 'Tap: X. Hold: Right Option, the Spanish key: + N = ñ, + Y = ü, + / = ¿, + 1 = ¡ (with Shift: Ñ, Ü).', 'spanish', hold='⌥ ñ')
k('AG_DOT', '.', 'Tap: period. Hold: Right Option, the Spanish key: + 1 = ¡ (left hand). Hold X for ñ, ü, ¿.', 'spanish', hold='⌥ ñ')

thumbs = {
    'MED_ESC': ('Esc', 'Media', 'Tap: Escape. Hold: Media layer.'),
    'NAV_SPC': ('Space', 'Nav', 'Tap: Space. Hold: Nav layer.'),
    'MOU_TAB': ('Tab', 'Mouse', 'Tap: Tab. Hold: Mouse layer.'),
    'SYM_ENT': ('Enter', 'Sym', 'Tap: Enter. Hold: Sym layer.'),
    'NUM_BSPC': ('Bksp', 'Num', 'Tap: Backspace. Hold: Num layer. Tap, then hold again to repeat Backspace.'),
    'FUN_DEL': ('Del', 'Fun', 'Tap: Delete (forward). Hold: Fun layer.'),
    'GLB_ADJ': ('Globe', 'Adjust', 'Tap: the macOS Globe key (input sources, emoji with a double tap if set so). Hold: Adjust layer.'),
}
for t, (tap, hold, d) in thumbs.items():
    k(t, tap, d + ' Tap then hold quickly opens the layer instead of repeating.' * (t not in ('NUM_BSPC',)), 'layer', hold=hold)
k('CAPS_KEY', 'Caps', 'Tap: Caps Word (capitals until the word ends) at once, or turns Caps Lock off if it is on. Double tap: Caps Lock.', 'edit')
k('SCREENSHOT', 'Shot', f'Tap: area screenshot ({SHIFT}{CMD}4). Double tap: whole screen ({SHIFT}{CMD}3). Hold: capture panel and screen recording ({SHIFT}{CMD}5).', 'mac')
for n in (1, 2):
    k(f'MACRO_{n}', f'Macro {n}', f'Macro slot {n}. Double tap: type it (hold F or J too for the recorded pace). Hold ½ s: record (REC on the screen), press again to save. Any key stops playback. 32 keys, kept after power-off; shared with the default keymap.', 'macro')
for t, l, d in [('HRM_SEL_ALT', 'Term ⌥', 'Select the Option tapping term; turn the left knob to change it (5 ms a detent).'),
                ('HRM_SEL_CTRL', 'Term ⌃', 'Select the Ctrl tapping term; turn the left knob to change it.'),
                ('HRM_SEL_CMD', 'Term ⌘', 'Select the Cmd tapping term; turn the left knob to change it.'),
                ('HRM_SEL_SHIFT', 'Term ⇧', 'Select the Shift tapping term; turn the left knob to change it.'),
                ('HRM_SHOW', 'Show terms', 'Show all four tapping terms on the screen.'),
                ('HRM_RESET', 'Reset terms', 'Reset the tapping terms: Option/Ctrl 200 ms, Cmd/Shift 350 ms.')]:
    k(t, l, d + ' Saved to the board.', 'tune')
k('XXXXXXX', '', 'Does nothing on this layer (Miryoku keeps the holding hand free for modifiers).', 'off')
k('_______', '', 'Transparent: does what it does on Base.', 'trans')

layers = []
for name, body in blocks:
    toks = [t.strip() for t in body.replace('\n', ' ').split(',') if t.strip()]
    assert len(toks) == 60, name
    for t in toks:
        assert t in M, t
    layers.append(dict(id=name.strip('_').lower(), keys=toks))

# Duplicated keys, for review. Exact: the same keycode in more than one
# place (a layer thumb or home row mod counts as its tap key). Plain
# modifiers on the layers are left out: Miryoku repeats them on purpose.
TAP_OF = {'MED_ESC': 'KC_ESC', 'NAV_SPC': 'KC_SPC', 'MOU_TAB': 'KC_TAB', 'SYM_ENT': 'KC_ENT', 'NUM_BSPC': 'KC_BSPC',
          'FUN_DEL': 'KC_DEL', 'AG_X': 'KC_X', 'AG_DOT': 'KC_DOT', **{t: 'KC_' + v[0].replace(';', 'SCLN') for t, v in hrm.items()}}
SKIP = {'XXXXXXX', '_______', 'PNK_MOD', 'RNG_MOD', 'MID_MOD', 'KC_LSFT', 'KC_ALGR'}
LABEL = {'KC_ENT': 'Enter', 'KC_BSPC': 'Backspace', 'KC_DEL': 'Delete'}
POS = ['%d,%d' % tuple(p['matrix']) for p in layout]
places = {}
for l in layers:
    for i, t in enumerate(l['keys']):
        if t in SKIP:
            continue
        places.setdefault(TAP_OF.get(t, t), []).append([l['id'], i])
exact = []
for t, where in places.items():
    if len(where) > 1:
        lab = LABEL.get(t) or (M[t]['tap'] if t in M else t)
        exact.append(dict(what=lab, desc=M[t]['desc'] if t in M else '', where=where))
order_ids = [l['id'] for l in layers]
# The ten digits read better as one row: the number row and Num's pad.
digits = [d for d in exact if d['what'] in '0123456789' and len(d['what']) == 1]
if digits:
    exact = [d for d in exact if d not in digits]
    one = next(d for d in digits if d['what'] == '1')
    exact.append(dict(what='0–9', desc='Digits: the Base number row and the Num layer pad.', where=one['where']))
exact.sort(key=lambda d: (order_ids.index(d['where'][-1][0]), d['what']))

def at(layer, p):
    return [layer, POS.index(p)]

# Functional: the same action reached through different keys.
functional = [
    dict(what='Caps Word', ways=[(at('base', '2,0'), 'tap'), (at('nav', '7,1'), '')]),
    dict(what='Area screenshot (⇧⌘4)', ways=[(at('base', '9,1'), 'tap'), (at('fun', '1,5'), '')]),
    dict(what='Volume', ways=[('Right knob on Base', None), (at('media', '7,4'), 'Vol−'), (at('media', '7,3'), 'Vol+')]),
    dict(what='Screen brightness', ways=[('Left knob on Base', None), (at('media', '7,1'), 'Bright+'), (at('media', '8,1'), 'Bright−')]),
    dict(what='Previous / next track', ways=[('Right knob on Adjust', None), (at('media', '7,5'), '⏮'), (at('media', '7,2'), '⏭')]),
    dict(what='Word jump (⌥←/⌥→)', ways=[('Right knob on Nav', None), (at('nav', '2,1'), 'Option + arrows')]),
    dict(what='Line start / end (⌘←/⌘→)', ways=[(at('nav', '8,5'), 'Line ⇤'), (at('nav', '8,2'), 'Line ⇥'), (at('nav', '2,3'), 'Cmd + arrows')]),
    dict(what='Shift+Enter', ways=[(at('nav', '9,4'), ''), (at('base', '2,4'), 'hold F (or J) + Enter')]),
    dict(what='Option+Backspace / Option+Delete', ways=[(at('nav', '9,3'), ''), (at('nav', '9,2'), ''), (at('base', '2,1'), 'hold A + Backspace / Delete')]),
    dict(what='~ (tilde)', ways=[(at('base', '0,0'), 'Shift'), (at('sym', '3,1'), ''), (at('num', '3,1'), 'Shift + `')]),
    dict(what='` (backtick)', ways=[(at('base', '0,0'), ''), (at('base', '7,0'), "Option+'"), (at('num', '3,1'), '')]),
    dict(what='= and +', ways=[(at('base', '1,0'), '+ with Shift'), (at('num', '2,5'), '='), (at('sym', '2,5'), '+')]),
    dict(what='_ (underscore)', ways=[(at('sym', '4,4'), ''), (at('base', '5,0'), 'Shift + -')]),
    dict(what='Shifted symbols ! @ # $ % ^ & * ( ) { } : + |', ways=[(at('sym', '1,1'), 'the Sym layer'), (at('base', '0,1'), 'Shift + number row and punctuation')]),
    dict(what='Clipboard (undo, cut, copy, paste, redo)', ways=[(at('nav', '6,3'), 'Nav top row'), (at('mouse', '6,3'), 'Mouse top row'), (at('base', '2,3'), 'hold D (or K) + Z X C V')]),
]
for f in functional:
    f['ways'] = [dict(where=w, note=n) if isinstance(w, list) else dict(text=w) for w, n in f['ways']]

# The OLED's Miryoku seal (glyphs 0x80-0x84, 0xa0-0xa4, 0xc0-0xc4, 0x94-0x98
# of the font, which starts at 0x20) and the layer icons, from miryoku_kb.c.
font_src = open('keyboards/sofle_choc/keymaps/miryoku/lib/glcdfont.c').read()
font_src = font_src[font_src.index('PROGMEM = {'):]
font = [int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]{2}', font_src)]
logo = [[font[(base + g - 0x20) * 6 + c] for g in range(5) for c in range(6)] for base in (0x80, 0xa0, 0xc0, 0x94)]
oled_src = open('keyboards/sofle_choc/keymaps/miryoku/miryoku_kb.c').read()
icons = {}
for name, body in re.findall(r'\[OLED_LAYER_ICON_(\w+)\] = \{[^\n]*\n(.*?)\n    \}', oled_src, re.S):
    icons[name.lower()] = re.findall(r'0b([01]{11})', body)

data = dict(
    positions=[dict(m=p['matrix'], x=p['x'], y=p['y'], h=p.get('h', 1)) for p in layout],
    keys=M,
    layers=layers,
    exact=exact,
    functional=functional,
    logo=logo,
    icons=icons,
)
html = open('keyboards/sofle_choc/keymaps/miryoku/guide/template.html').read().replace('/*DATA*/null', json.dumps(data, ensure_ascii=False))
open('keyboards/sofle_choc/keymaps/miryoku/miryoku-guide.html', 'w').write(html)
print('ok', len(html))
