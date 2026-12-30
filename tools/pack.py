"""Makes assets/factory.zip and assets/grooves.bin from the sound sources.
Usage: pack.py <folder with data.json and kits/N.wav, as written by kits6.py>
Sounds: kit/drum/name.flac, each at the level it has in the kit. The glitch sounds are cut from the kit's own drums here.
Grooves, little endian: u8 groups, then each name; u16 families, then per family: name, u8 group, u16 bpm, u8 beats per bar, u8 beat unit,
u8 blocks, then per block: u8 section, u8 bars, u16 notes, then per note: u16 tick (96 a beat), u8 note, u8 velocity. A name is one length byte and UTF-8 text."""
import io, json, struct, sys, zipfile
import numpy as np, soundfile as sf
from scipy.signal import butter, sosfilt
src = sys.argv[1]; d = json.load(open(src + '/data.json')); SR = 44100
SCALE = .6                                             # leaves room for sounds louder than 1; the engine turns it back up
FILE = dict(K=('kick', ['kick']), S=('snare', ['snare']), C=('clap', ['clap']), H=('hat', ['hat 1', 'hat 2']), O=('open', ['open']), T=('tom', ['low', 'mid', 'high']), Y=('cym', ['crash']), R=('cym', ['ride']), P=('perc', ['1', '2', '3', '4']))
def hp(x, f): return sosfilt(butter(2, f, 'high', fs=SR, output='sos'), x)
def loud(x): e = np.convolve(hp(x, 80) ** 2, np.ones(1323) / 1323, 'same'); return np.sqrt(e.max())
def crush(x, bits, hold): y = np.repeat(x[::hold], hold)[:len(x)]; q = 2 ** (bits - 1); return np.round(y * q) / q
def fade(x, a=20, z=300): x = x.copy(); x[:a] *= np.linspace(0, 1, a); x[-z:] *= np.linspace(1, 0, z); return x
def glitches(k, i):
    r = np.random.default_rng(100 + i); n1 = lambda x: x / (np.abs(x).max() + 1e-9); s, c, b = n1(k['S'][0]), n1(k['C'][0]), n1(k['K'][0]); out = []
    out.append(np.concatenate([fade(s[:int(m * SR / 1000)], 10, 60) * g for m, g in ((24, 1), (19, .9), (15, .8), (11, .7), (8, .6), (6, .5))]))       # the snare skipping, faster and faster
    t = np.arange(int(.1 * SR)) / SR; z = r.normal(size=len(t)); out.append(crush(n1(hp(z, 1500)) * (np.sin(2 * np.pi * (18 + 40 * t / .1) * t) > 0) * np.exp(-t / .05), 4, 5 + i % 3))       # torn-up noise
    m = c[:int(.13 * SR)]; out.append(fade(m[::-1], 200, 60))                                                                               # the clap, backwards
    mix = n1(np.pad(b, (0, max(0, len(s) - len(b))))[:len(s)] + s); pos = np.cumsum(np.linspace(1.2, .12, int(.2 * SR))); pos = pos[pos < len(mix) - 1]; out.append(crush(np.interp(pos, np.arange(len(mix)), mix), 6, 3))       # tape stop
    want = loud(k['P'][0]) * 1.1; return [fade(hp(x, 120), 8, 300) * want / loud(x) for x in out]
z = zipfile.ZipFile('assets/factory.zip', 'w', zipfile.ZIP_STORED); top = 0
def put(path, x):
    global top; x = x * SCALE; top = max(top, np.abs(x).max()); b = io.BytesIO(); sf.write(b, np.clip(x, -1, .99999), SR, format='FLAC', subtype='PCM_24'); z.writestr(zipfile.ZipInfo(path), b.getvalue())
for i, k in enumerate(d['kits']):
    w, sr = sf.read(f'{src}/kits/{i}.wav'); assert sr == SR; own = {c: [w[a:a + n] * g for a, n, g in v] for c, v in k['s'].items()}
    for c, v in own.items():
        for name, x in zip(FILE[c][1], v): put(f'{i}/{FILE[c][0]}/{name}.flac', x)
    for j, x in enumerate(glitches(own, i)): put(f'{i}/glitch/{j + 1}.flac', x)
z.close(); print('loudest sample', round(top, 2)); assert top < 1
NOTE = dict(K=36, S=38, C=39, H=42, O=46, Y=49, R=51, bK=68, bS=69, bH=70, bO=71); TOM = (43, 47, 50)
def note(h):
    c, semi, v = h[1], h[3], h[4]
    return 40 if c == 'S' and semi > 1 else TOM[v] if c == 'T' else 60 + v if c == 'P' else NOTE[c]
G = list(dict.fromkeys(f['group'] for f in d['fam'])); s = lambda t: bytes([len(t.encode())]) + t.encode()
o = bytes([len(G)]) + b''.join(map(s, G)) + struct.pack('<H', len(d['fam'])); total = 0
for f in d['fam']:
    o += s(f['name']) + struct.pack('<BHBBB', G.index(f['group']), f['bpm'], 4, 4, len(f['b']))
    for b in f['b']:
        best = {}
        for h in b['h']: key = (round(h[0] * 24), note(h)); best[key] = max(best.get(key, 0), min(127, max(1, round(h[2] * 120))))
        N = [(t, n, v) for (t, n), v in sorted(best.items()) if t < b['n'] * 384]; total += len(N)
        o += struct.pack('<BBH', b['s'], b['n'], len(N)) + b''.join(struct.pack('<HBB', *q) for q in N)
open('assets/grooves.bin', 'wb').write(o); print(len(d['fam']), 'families,', total, 'notes,', len(o), 'bytes')
