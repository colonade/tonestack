#!/usr/bin/env python3
# Zeichnet die Frontplatte des Etlusch (Phaser mit Glühlampen und Fotowiderständen nach Jürgen Haibles „Krautrock Phaser“, Nachbau des Schulte Compact Phasing A).
# Eigene Gestaltung: kein Foto, kein Logo, keine Nachbildung des Originalgehäuses. Links das runde Lampenfenster (die Oberfläche lässt es mit der Lampe glühen),
# dann PHASING/AMPLITUDE, OSC. PERIOD, FEEDBACK, MODULATION und der Kippschalter LFO/MANUAL; rechts neben der goldenen Trennlinie die Trimmer der Platine
# (RESO R60, LOWLIM, RANGE R21), die im Gerät innen sitzen.
# Schreibt engine/gen/etluschpanel.jpg (1600 × 240, ohne Zeiger, Glühen und Hebel), etluschgeo.json, etluschpanel_jpg.h, etluschgeo_gen.h
# und die Seitensymbole web/tonestack/assets/icons/etlusch-*.png
#   python3 engine/tools/etlusch_panel.py [repo]
import json, os, sys, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
GEN = os.path.join(R, 'engine', 'gen')
W, H, S = 1600, 240, 2
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
FN = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf'
PANEL = (52, 58, 52); INK = (226, 222, 204); DIM = (156, 160, 146); GOLD = (196, 150, 64); RED = (214, 84, 60)
KY = 132; KR = 30; TR = 20
LAMP = (350, 124, 62)   # Lampenfenster: Mitte x, y, Radius
# (Schlüssel, x, y, Radius, Beschriftung, Art) – Reihenfolge = Knöpfe der Oberfläche
KNOBS = [('amp', 520, KY, KR, 'PHASING', 'p10'), ('per', 680, KY, KR, 'OSC. PERIOD', 'per'), ('fb', 840, KY, KR, 'FEEDBACK', 'p10'), ('mod', 1000, KY, KR, 'MODULATION', 'mod'),
         ('reso', 1300, 128, TR, 'RESO R60', 'reso'), ('low', 1410, 128, TR, 'LOWLIM', 'p10s'), ('rng', 1520, 128, TR, 'RANGE R21', 'rng')]
SW = (1120, 128)   # Kippschalter LFO (oben) / MANUAL (unten)
RESO_LO, RESO_HI = 10.0, 470.0   # kΩ, Knopf logarithmisch
RESO_OSC = 50 * 36 / (50 - 36)   # Schwelle der Selbstoszillation bei FEEDBACK 10: (R60 ∥ 50k) = R62 + R63
def font(px, f=FB): return ImageFont.truetype(f, int(round(px * S)))
def resopos(k): return math.log(k / RESO_LO) / math.log(RESO_HI / RESO_LO)
def draw():
    im = Image.new('RGB', (W * S, H * S)); d = ImageDraw.Draw(im)
    for y in range(0, H * S):   # Hammerschlaglack: dunkelgrün, fein gesprenkelt
        v = int(2 * math.sin(y * 0.11) + 1.5 * math.sin(y * 0.023))
        d.line([(0, y), (W * S, y)], fill=(PANEL[0] + v, PANEL[1] + v, PANEL[2] + v))
    sp = Image.effect_noise((W * S, H * S), 18).filter(ImageFilter.GaussianBlur(1.2)); im = Image.blend(im, Image.merge('RGB', (sp, sp, sp)).point(lambda q: q * 0.25 + 40), 0.12); d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W * S - 1, H * S - 1], outline=(24, 28, 24), width=5 * S)
    for x in (16, W - 16):
        for y in (16, H - 16):
            d.ellipse([(x - 6) * S, (y - 6) * S, (x + 6) * S, (y + 6) * S], fill=(150, 150, 140), outline=(70, 70, 64), width=S); d.line([((x - 4) * S, (y - 4) * S), ((x + 4) * S, (y + 4) * S)], fill=(70, 70, 64), width=2 * S)
    def ctext(x, y, t, px=13, f=FB, col=INK):
        ff = font(px, f); w = d.textlength(t, font=ff); d.text((x * S - w / 2, y * S), t, font=ff, fill=col)
    ctext(140, 58, 'ETLUSCH', 30, FB); ctext(140, 98, 'compact phasing', 12.5, FN, DIM); ctext(140, 116, 'lamp · photocells · 8 stages', 10.5, FN, DIM)
    ctext(140, 146, "circuit model after J. Haible's", 10, FN, DIM); ctext(140, 160, 'Krautrock Phaser (a clone of', 10, FN, DIM); ctext(140, 174, 'the Schulte Compact Phasing A)', 10, FN, DIM); ctext(140, 198, 'own design', 9.5, FN, DIM)
    for x in (262, 1060): d.line([(x * S, 40 * S), (x * S, (H - 40) * S)], fill=(84, 92, 84), width=2 * S)
    d.line([(1190 * S, 34 * S), (1190 * S, (H - 34) * S)], fill=GOLD, width=2 * S)
    # Lampenfenster: Chromring, dunkles Glas, Glühfaden-Umriss
    lx, ly, lr = LAMP
    sh = Image.new('L', (W * S, H * S), 0); ImageDraw.Draw(sh).ellipse([(lx - lr + 3) * S, (ly - lr + 7) * S, (lx + lr + 3) * S, (ly + lr + 7) * S], fill=200)
    sh = sh.filter(ImageFilter.GaussianBlur(6 * S)); im.paste((20, 22, 20), mask=sh); d = ImageDraw.Draw(im)
    for i in range(10, 0, -1): c = 120 + 12 * i; d.ellipse([(lx - lr - i * 0.6) * S, (ly - lr - i * 0.6) * S, (lx + lr + i * 0.6) * S, (ly + lr + i * 0.6) * S], outline=(c, c, c - 6), width=S)
    d.ellipse([(lx - lr) * S, (ly - lr) * S, (lx + lr) * S, (ly + lr) * S], fill=(34, 26, 18))
    for i in range(int(lr * S), 0, -2):
        t = i / (lr * S); c = (int(46 - 18 * t), int(36 - 14 * t), int(26 - 10 * t)); d.ellipse([lx * S - i, (ly + 4) * S - i, lx * S + i, (ly + 4) * S + i], fill=c)
    d.line([((lx - 6) * S, (ly + 30) * S), ((lx - 6) * S, (ly + 4) * S)], fill=(96, 84, 66), width=2 * S); d.line([((lx + 6) * S, (ly + 30) * S), ((lx + 6) * S, (ly + 4) * S)], fill=(96, 84, 66), width=2 * S)
    pts = [((lx - 6 + 12 * k / 10) * S, (ly + 4 + (3 if k % 2 else -3)) * S) for k in range(11)]; d.line(pts, fill=(120, 102, 76), width=S)
    d.arc([(lx - lr + 10) * S, (ly - lr + 8) * S, (lx + lr - 10) * S, (ly + lr - 8) * S], 205, 250, fill=(140, 140, 130), width=2 * S)
    ctext(lx, 36, 'SWEEP', 11, FB, DIM)
    # Knöpfe mit Skalen
    for k, x, y, r, lab, kind in KNOBS:
        big = r == KR
        ctext(x, 40 if big else 68, lab, 13 if big else 10.5, FB)
        if k == 'amp': ctext(x, 56, 'AMPLITUDE', 10.5, FB, DIM)
        ff = font(11 if big else 9.5, FB); fn = font(10, FN)
        def mark(a, r1, r2, col=INK, w=1.6):
            d.line([((x + r1 * math.sin(a)) * S, (y - r1 * math.cos(a)) * S), ((x + r2 * math.sin(a)) * S, (y - r2 * math.cos(a)) * S)], fill=col, width=max(1, int(w * S)))
        def label(a, t, f=ff, col=INK):
            tw = d.textlength(t, font=f); rr = r + (14 if big else 11) + 0.5 * tw / S * abs(math.sin(a)) + 5 * abs(math.cos(a)); tx, ty = x + rr * math.sin(a), y - rr * math.cos(a); d.text((tx * S - tw / 2, (ty - 7) * S), t, font=f, fill=col)
        A = lambda u: (-150 + 300 * u) * math.pi / 180
        if kind in ('p10', 'per', 'mod', 'p10s'):
            for j in range(11): mark(A(j / 10), r + 4, r + (10 if j % 5 == 0 else 7) * (1 if big else 0.8))
            for j in (0, 5, 10): label(A(j / 10), str(j))
            if kind == 'per': ctext(x - 44, 196, 'fast', 10, FN, DIM); ctext(x + 44, 196, 'slow', 10, FN, DIM)
            if kind == 'mod': ctext(x - 44, 196, 'dry', 10, FN, DIM); ctext(x + 44, 196, 'wet', 10, FN, DIM); ctext(x, 210, 'phasing in between', 9.5, FN, DIM)
            if kind == 'p10s': ctext(x, 186, 'lamp idle', 9, FN, DIM)
        elif kind == 'reso':
            for kk in (10, 20, 47, 100, 200, 470): a = A(resopos(kk)); mark(a, r + 3, r + 8); label(a, str(kk), fn)
            a = A(resopos(RESO_OSC)); mark(a, r + 2, r + 12, RED, 2.6); ctext(x, 186, 'kΩ · red: self-osc.', 9, FN, DIM); ctext(x, 198, 'at FEEDBACK 10', 9, FN, DIM)
        elif kind == 'rng':
            for j in range(11): mark(A(j / 10), r + 3, r + (8 if j % 5 == 0 else 6))
            for j, t in ((0, '0'), (5, '500'), (10, '1k')): label(A(j / 10), t, fn)
            ctext(x, 186, 'Ω across D7+D13', 9, FN, DIM)
        sh = Image.new('L', (W * S, H * S), 0); ImageDraw.Draw(sh).ellipse([(x - r + 3) * S, (y - r + 6) * S, (x + r + 3) * S, (y + r + 6) * S], fill=200)
        sh = sh.filter(ImageFilter.GaussianBlur(5 * S)); im.paste((18, 20, 18), mask=sh); d = ImageDraw.Draw(im)
        if big:   # schwarzer Bakelit-Knopf mit Riffelrand und Aluminium-Deckel
            d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=(22, 22, 22))
            for j in range(36): a = j * math.pi / 18; d.line([((x + (r - 4) * math.sin(a)) * S, (y - (r - 4) * math.cos(a)) * S), ((x + r * math.sin(a)) * S, (y - r * math.cos(a)) * S)], fill=(44, 44, 44), width=S)
            rc = r * 0.62
            for i in range(int(rc * S), 0, -1):
                t = i / (rc * S); c = int(150 + 70 * (1 - t) ** 0.5); d.ellipse([x * S - i, y * S - i, x * S + i, y * S + i], fill=(c, c, c - 4))
            d.arc([(x - rc) * S, (y - rc) * S, (x + rc) * S, (y + rc) * S], 200, 340, fill=(236, 236, 230), width=S)
        else:     # Trimmer: weißer Kunststoffrotor mit Schlitz (die Oberfläche zeichnet den Schlitz als Zeiger)
            d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=(70, 74, 70)); d.ellipse([(x - r + 3) * S, (y - r + 3) * S, (x + r - 3) * S, (y + r - 3) * S], fill=(206, 204, 192))
    ctext(1410, 40, 'TRIMMERS  (on the board, inside)', 11, FB, GOLD)
    mx, my = SW; ctext(mx, 40, 'MODE', 13, FB); ctext(mx, 72, 'LFO', 11, FB, DIM); ctext(mx, 178, 'MANUAL', 11, FB, DIM)
    d.ellipse([(mx - 16) * S, (my - 16) * S, (mx + 16) * S, (my + 16) * S], fill=(150, 150, 144), outline=(60, 60, 56), width=S)
    return im
def main():
    im = draw().resize((W, H), Image.LANCZOS)
    os.makedirs(GEN, exist_ok=True); jp = os.path.join(GEN, 'etluschpanel.jpg'); im.save(jp, quality=90)
    geo = {'W': W, 'H': H, 'knobs': [{'k': k, 'x': x, 'y': y, 'r': r} for k, x, y, r, *_ in KNOBS], 'lamp': {'x': LAMP[0], 'y': LAMP[1], 'r': LAMP[2]}, 'sw': {'x': SW[0], 'y': SW[1]},
           'reso': {'lo': RESO_LO, 'hi': RESO_HI, 'osc': RESO_OSC}}
    json.dump(geo, open(os.path.join(GEN, 'etluschgeo.json'), 'w'))
    data = open(jp, 'rb').read()
    with open(os.path.join(GEN, 'etluschpanel_jpg.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/etlusch_panel.py: gezeichnete Frontplatte Etlusch (JPEG)\nstatic const unsigned char ETPANEL_JPG[] = {\n')
        for i in range(0, len(data), 24): f.write(','.join(str(b) for b in data[i:i + 24]) + ',\n')
        f.write('};\nstatic const unsigned int ETPANEL_JPG_LEN = %d;\n' % len(data))
    with open(os.path.join(GEN, 'etluschgeo_gen.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/etlusch_panel.py: Lage der Bedienelemente auf etluschpanel.jpg (Bildpunkte)\n')
        f.write('static const int ETW = %d, ETH = %d;\n' % (W, H))
        f.write('static const double ETKNOB[%d][3] = {%s};   // PHASING, OSC. PERIOD, FEEDBACK, MODULATION, RESO, LOWLIM, RANGE (Mitte x, y, Radius)\n' % (len(KNOBS), ', '.join('{%d, %d, %d}' % (x, y, r) for _, x, y, r, *_ in KNOBS)))
        f.write('static const double ETLAMP[3] = {%d, %d, %d};   // Lampenfenster (Mitte x, y, Radius)\n' % LAMP)
        f.write('static const double ETSW[2] = {%d, %d};   // Kippschalter LFO/MANUAL\n' % SW)
        f.write('static const double ETRESO[3] = {%g, %g, %.6g};   // RESO-Trimmer: unten, oben (kΩ, logarithmisch), Schwelle der Selbstoszillation bei FEEDBACK 10\n' % (RESO_LO, RESO_HI, RESO_OSC))
    crop = im.crop((LAMP[0] - 100, 20, LAMP[0] + 100, 220))
    ICO = os.path.join(R, 'web', 'tonestack', 'assets', 'icons'); os.makedirs(ICO, exist_ok=True)
    for n in (180, 192, 512): crop.resize((n, n), Image.LANCZOS).save(os.path.join(ICO, 'etlusch-%d.png' % n), optimize=True)
    m = Image.new('RGB', (512, 512), PANEL); m.paste(crop.resize((410, 410), Image.LANCZOS), (51, 51)); m.save(os.path.join(ICO, 'etlusch-maskable-512.png'), optimize=True)
    print('ok', len(data), 'Bytes')
main()
