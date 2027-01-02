# Draws the pictures in docs/art for the GitHub page, in the style of the plugin's window.
# python3 design/page_art.py   (needs fonttools, numpy and ffmpeg; the waveforms are read from docs/clips, the hits from page_art.json)
import json, math, os, random, subprocess
import numpy as np
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); OUT = ROOT + '/docs/art'; os.makedirs(OUT, exist_ok=True)
K, P, L, D, W = '#0b0508', '#ff2f7d', '#ffa6c6', '#b8104f', '#fff'
FONT = {w: TTFont(f'{ROOT}/assets/Fredoka-{w}.ttf') for w in ('Bold', 'Medium')}
HITS = json.load(open(ROOT + '/design/page_art.json'))

def text(s, x, y, px, fill=W, border=None, bw=0, anchor='start', font='Bold'):     # letters as shapes, since GitHub loads no typefaces
    f = FONT[font]; gs, cm, k = f.getGlyphSet(), f.getBestCmap(), px / f['head'].unitsPerEm
    names = [cm[ord(c)] for c in s]; width = sum(gs[n].width for n in names) * k
    x -= dict(start=0, middle=width / 2, end=width)[anchor]; pen = SVGPathPen(gs, ntos=lambda v: f'{v:.1f}'.rstrip('0').rstrip('.'))
    for n in names: gs[n].draw(TransformPen(pen, (k, 0, 0, -k, x, y))); x += gs[n].width * k
    b = f' stroke="{border}" stroke-width="{bw}" stroke-linejoin="round" paint-order="stroke"' if border else ''
    return f'<path d="{pen.getCommands()}" fill="{fill}"{b}/>'
def points(cx, cy, R, r, rot=-90): return 'M' + 'L'.join(f'{cx + (r if i % 2 else R) * math.cos(math.radians(rot + i * 36)):.1f} {cy + (r if i % 2 else R) * math.sin(math.radians(rot + i * 36)):.1f}' for i in range(10)) + 'Z'
def star(x, y, R, fill=K, rim=W, rot=-90, b=5, cls=''):
    p = points(x, y, R, R * .46, rot)
    return f'<g{cls}><path d="{p}" fill="{K}" stroke="{K}" stroke-width="{b * 2 + 5}" stroke-linejoin="round"/><path d="{p}" fill="{fill}" stroke="{rim}" stroke-width="{b * 2}" stroke-linejoin="round"/><path d="{p}" fill="{fill}" stroke="{fill}" stroke-width="2" stroke-linejoin="round"/></g>'
def rings(x, y, R, cs): return ''.join(f'<circle cx="{x}" cy="{y}" r="{R * q:.1f}" fill="{c}"/>' for q, c in cs)
def target(x, y, R): return rings(x, y, R, ((1, W), (.9, K), (.72, W), (.62, P), (.36, W), (.2, K)))
def target2(x, y, R): return rings(x, y, R, ((1, K), (.86, P), (.7, K), (.5, W), (.36, P), (.16, K)))
def band(d, threads=True):
    o = ''.join(f'<path d="{d}" transform="translate(0 {y})" fill="none" stroke="{W}" stroke-width="1.6" opacity=".85"/>' for y in (-16, -11, 11, 17)) if threads else ''
    return o + f'<path d="{d}" fill="none" stroke="{K}" stroke-width="17"/><path d="{d}" fill="none" stroke="{W}" stroke-width="10"/>'
def save(name, w, h, body, label, css=''):
    st = f'<style>{css}@media(prefers-reduced-motion:reduce){{*{{animation:none!important}}}}</style>' if css else ''
    open(f'{OUT}/{name}.svg', 'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img" aria-label="{label}">{st}{body}</svg>\n')
PINK = f'<linearGradient id="a" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5c98"/><stop offset=".5" stop-color="{P}"/><stop offset=".9" stop-color="{D}"/></linearGradient>'
BEAT = lambda n, t: f'@keyframes b{{0%,70%{{transform:scale(1)}}78%{{transform:scale(1.22) rotate(8deg)}}100%{{transform:scale(1)}}}}.b{{transform-box:fill-box;transform-origin:center;animation:b {t}s infinite}}' + ''.join(f'.b{i}{{animation-delay:{i * t / n:.2f}s}}' for i in range(n))

def header():
    w, h = 1280, 470; r = random.Random(5)
    line = 'M-30 60C60 60 40 340 190 340H900C1010 340 1000 96 1110 96C1210 96 1210 250 1110 250C1020 250 1020 400 1130 400H1320'
    o = f'<defs>{PINK}<clipPath id="c"><rect width="{w}" height="{h}" rx="36"/></clipPath></defs><g clip-path="url(#c)"><rect width="{w}" height="{h}" fill="url(#a)"/>'
    for x, y, R in ((250, 120, 130), (640, 330, 170), (900, 90, 110), (70, 380, 90)): o += ''.join(f'<circle cx="{x}" cy="{y}" r="{R * q:.0f}" fill="none" stroke="#ff7eae" stroke-width="{s}" opacity=".5"/>' for q, s in ((1, 4), (.8, 14), (.5, 8), (.25, 20)))
    for j in range(8): o += ''.join(f'<circle cx="{i * 14 + j % 2 * 7}" cy="{330 + j * 11}" r="{.8 + j * .55:.1f}" fill="{K}"/>' for i in range(w // 14 + 1))
    d, x = f'M0 {h}V410', 0                                                          # the skyline
    while x < w:
        b, t = r.choice((14, 18, 24, 30, 38)), 410 - r.randint(6, 56); d += f'V{t}' + (f'h{b / 2 - 1}v-{r.randint(8, 18)}h2V{t}h{b / 2 - 1}' if r.random() < .22 else f'h{b}'); x += b
    o += f'<path d="{d}V{h}Z" fill="{K}"/>' + target(70, 60, 62) + target2(168, 18, 36) + target(1236, 190, 50) + target2(1004, 20, 40) + target(1262, 316, 28)
    o += band(line) + f'<circle r="11" fill="{P}" stroke="{K}" stroke-width="4"><animateMotion dur="5.6s" repeatCount="indefinite" path="{line}"/></circle>'
    o += text('konfekte', 560, 222, 196, W, K, 34, 'middle') + text('kawaii drums that program themselves', 560, 284, 34, W, K, 11, 'middle')
    for i in range(5): o += star(260 + i * 150, 340, 27, P if i == 2 else K, W, -90, 5, f' class="b b{i}"')
    o += target2(1110, 173, 50) + star(1110, 173, 17, W, K, -90, 2, ' class="b b2"') + star(1060, 400, 20, P, W, -80, 4, ' class="b b4"') + star(1204, 400, 24, K, W, -100, 5, ' class="b b0"')
    save('header', w, h, o + '</g>', 'konfekte: kawaii drums that program themselves', BEAT(5, 1.4))

def heading(name, s, bend):                                                          # a title on the one line, which reads on a white and on a black page
    w, h = 1280, 118; y = 59; tw = len(s) * 27 + 130
    d = f'M-20 {y}C60 {y} 60 {y - 34 * bend} 130 {y - 34 * bend}S200 {y} 280 {y}H1000C1080 {y} 1080 {y + 34 * bend} 1150 {y + 34 * bend}S1220 {y} 1300 {y}'
    o = f'<path d="{d}" fill="none" stroke="{K}" stroke-width="20"/><path d="{d}" fill="none" stroke="{W}" stroke-width="13"/><path d="{d}" fill="none" stroke="{P}" stroke-width="7"/>'
    o += star(130, y - 34 * bend, 17, P, W, -80, 4) + star(1150, y + 34 * bend, 17, P, W, -100, 4)
    x0 = 640 - tw / 2; o += f'<rect x="{x0 - 5}" y="17" width="{tw + 10}" height="84" rx="42" fill="{K}"/><rect x="{x0}" y="22" width="{tw}" height="74" rx="37" fill="{W}"/><rect x="{x0 + 6}" y="28" width="{tw - 12}" height="62" rx="31" fill="{P}"/>'
    save('h-' + name, w, h, o + text(s, 640, 74, 44, W, K, 10, 'middle'), s)

def wave(clip, n):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', f'{ROOT}/docs/clips/{clip}.mp4', '-ac', '1', '-ar', '8000', '-f', 's16le', '-'], capture_output=True, check=True).stdout
    a = np.abs(np.frombuffer(raw, np.int16).astype(float)); a = np.array([np.sqrt((c ** 2).mean()) for c in np.array_split(a, n)]); return a / a.max()
def play(x, y, R, face=P): return f'<circle cx="{x}" cy="{y}" r="{R + 9}" fill="{K}"/><circle cx="{x}" cy="{y}" r="{R + 5}" fill="{W}"/><circle cx="{x}" cy="{y}" r="{R - 1}" fill="{K}"/><circle cx="{x}" cy="{y}" r="{R - 6}" fill="{face}"/><path d="M{x - R * .24:.1f} {y - R * .4:.1f}L{x + R * .44:.1f} {y}L{x - R * .24:.1f} {y + R * .4:.1f}Z" fill="{W}" stroke="{W}" stroke-width="5" stroke-linejoin="round"/>'
def card(slug, name, a, b, i):
    w, h = 620, 210; dark = i % 4 in (1, 2); bg, fg, sub = (K, W, L) if dark else (P, W, W)
    o = f'<rect x="3" y="3" width="{w - 6}" height="{h - 6}" rx="34" fill="{K}"/><rect x="8" y="8" width="{w - 16}" height="{h - 16}" rx="29" fill="{W}"/><clipPath id="c"><rect x="14" y="14" width="{w - 28}" height="{h - 28}" rx="23"/></clipPath><g clip-path="url(#c)"><rect width="{w}" height="{h}" fill="{bg}"/>'
    o += ''.join(f'<circle cx="560" cy="44" r="{R}" fill="none" stroke="{P if dark else "#ff7eae"}" stroke-width="{s}" opacity="{.45 if dark else .7}"/>' for R, s in ((96, 4), (74, 13), (46, 8), (22, 16)))
    for j, v in enumerate(wave(slug, 62)): t = max(4, 52 * v); o += f'<rect x="{34 + j * 9}" y="{192 - t:.1f}" width="5.5" height="{t:.1f}" rx="2.7" fill="{P if dark else K}"/>'
    o += '</g>' + play(78, 84, 40) + text(name, 148, 76, 46, fg, K if not dark else P, 10) + text(a, 150, 106, 22, sub, None, 0, 'start', 'Medium') + text(b, 150, 131, 19, sub, None, 0, 'start', 'Medium')
    save(slug, w, h, o, f'play {name}: {a}')

ROWS = ((36,), (38, 40), (39,), (42,), (46,), (43, 47, 48, 50), (49, 51), (60, 61, 62, 63), (64, 65, 66, 67), (68, 69, 70, 71)); NAMES = ('kick', 'snare', 'clap', 'closed hat', 'open hat', 'toms', 'cymbals', 'percussion', 'glitch', 'breakbeat')
def chaos():
    w, h = 1280, 440; o = f'<rect x="3" y="3" width="{w - 6}" height="{h - 6}" rx="36" fill="{K}"/>'; pw = 356; base = {(t, n) for t, n, _ in HITS['0']}
    for r, n in enumerate(NAMES): o += text(n, 138, 142 + r * 27, 19, W, None, 0, 'end', 'Medium')
    for i, (c, words) in enumerate((('0', 'as written'), ('40', 'a bit silly'), ('100', 'oh no'))):
        x = 156 + i * (pw + 15); o += f'<rect x="{x}" y="108" width="{pw}" height="290" rx="16" fill="#2a0c19"/>' + text(f'chaos {c}', x + 4, 78, 38, P if i else W, W if i else P, 7) + text(words, x + pw - 4, 76, 21, L, None, 0, 'end', 'Medium')
        for q in range(1, 8): o += f'<path d="M{x + 8 + q * (pw - 16) / 8:.1f} 116v274" stroke="#5a1f38" stroke-width="{3 if q == 4 else 1.2}"/>'
        for t, n, v in HITS[c]:
            row = next((r for r, ns in enumerate(ROWS) if n in ns), None)
            if row is not None: new = (t, n) not in base; o += f'<rect x="{x + 9 + t / 768 * (pw - 16):.1f}" y="{124 + row * 27}" width="6.5" height="21" rx="3" fill="{P if new else W}" opacity="{.45 + .55 * v / 127:.2f}"/>'
    o += text('candy break, chorus 1, first two bars. pink hits are the ones chaos added.', w / 2, 424, 18, L, None, 0, 'middle', 'Medium')
    save('chaos', w, h, o, 'The same two bars with chaos at 0, 40 and 100. Each step has more hits, and the kicks stay where they are')
def wide(slug, name, a, b):
    w, h = 1280, 190; o = f'<rect x="3" y="3" width="{w - 6}" height="{h - 6}" rx="36" fill="{K}"/><rect x="8" y="8" width="{w - 16}" height="{h - 16}" rx="31" fill="{W}"/><rect x="14" y="14" width="{w - 28}" height="{h - 28}" rx="25" fill="{P}"/>'
    for j, v in enumerate(wave(slug, 66)): t = max(5, 110 * v); o += f'<rect x="{640 + j * 9}" y="{95 - t / 2:.1f}" width="5.5" height="{t:.1f}" rx="2.7" fill="{K}"/>'
    save(slug, w, h, o + play(96, 95, 46) + text(name, 176, 90, 50, W, K, 11) + text(a, 178, 122, 22, W, None, 0, 'start', 'Medium') + text(b, 178, 148, 22, W, None, 0, 'start', 'Medium'), f'play {name}: {a}')

header()
for i, (n, s) in enumerate((('listen', 'listen'), ('what', "what's in the bag"), ('chaos', 'the chaos knob'), ('how', 'how to use it'), ('who', 'who made this??'), ('install', 'install'), ('nerds', 'for the nerds'))): heading(n, s, 1 if i % 2 == 0 else -1)
for i, c in enumerate((('sparkle', 'sparkle', 'pop and shiny, with pop candy', 'idol sprint, 170 bpm'), ('rave-kitty', 'rave kitty', 'rave drums with bleeps', 'happy rave, 185 bpm'), ('crunch', 'crunch', 'blown out, with zaps', 'mean stomp, 150 bpm'), ('bubblegum', 'bubblegum', 'round and bouncy, with bubbles', 'jelly beans, 156 bpm'), ('flip-phone', 'flip phone', 'small and digital, with keypad taps', 'sugar rush, 175 bpm'), ('lip-gloss', 'lip gloss', 'smooth pop drums with clicks', 'jersey jelly, 150 bpm'), ('slushie', 'slushie', 'cold and tight, with crushed ice', 'drum & soda, 174 bpm'), ('tamagotchi', 'tamagotchi', 'toy drums with stickers', 'fizzy feet, 160 bpm'))): card('kit-' + c[0], *c[1:], i)
wide('tour', 'the whole thing', 'one groove, a fill, two goes on the dice,', 'and the chaos knob. 34 seconds.')
wide('chaos-knob', 'hear the chaos', 'the knob goes from 0 to 40 to 100,', 'then back to safety. 23 seconds.')
chaos()
