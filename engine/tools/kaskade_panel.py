#!/usr/bin/env python3
# Zeichnet die Frontplatte der Kaskade 42 (Filtermodul nach dem Schaltplan des Akai MFC42: Mono- und Stereokanal mit vier Zustandsvariablen-Zellen,
# Groove-Modulator, Phaser, Distortion, Ausgangs-EQ). Eigene Gestaltung: kein Foto, kein Logo, keine Nachbildung der Akai-Frontplatte.
# Schreibt engine/gen/kaskadepanel.jpg (ohne Zeiger, Leuchten und Anzeige), kaskadegeo.json, kaskadepanel_jpg.h, kaskadegeo_gen.h
# (Lage aller Knöpfe, Tasten und Leuchten mit Aufzählungen für die Oberfläche) und die Seitensymbole web/tonestack/assets/icons/kaskade-42-*.png
#   python3 engine/tools/kaskade_panel.py [repo]
import json, os, sys, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
GEN = os.path.join(R, 'engine', 'gen')
W, H, S = 1840, 340, 2
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
FN = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf'
PANEL = (46, 48, 52); INK = (226, 226, 220); DIM = (150, 152, 150); ACC = (232, 140, 48)
Y1, Y2, Y3 = 112, 222, 294
# Knöpfe: (Schlüssel, x, y, Radius, Beschriftung, Skala)
#   Skala: 'n' 0 … 10 (Firmware-Regler, 0 … 127 intern), 'a' 0 … 10 (analoges Poti), 'pan' L–R, 'dep' − 0 +, 'ph' 0 … 180°, 'eq' − 0 +
KNOBS = [('mcut', 250, Y1, 25, 'CUTOFF', 'n'), ('mres', 335, Y1, 25, 'RESONANCE', 'n'), ('mlev', 420, Y1, 22, 'LEVEL', 'n'), ('pan', 500, Y1, 22, 'PAN', 'pan'),
         ('minp', 250, Y2 + 8, 19, 'INPUT', 'a'),
         ('scut', 680, Y1, 25, 'CUTOFF', 'n'), ('sres', 765, Y1, 25, 'RESONANCE', 'n'), ('slev', 850, Y1, 22, 'LEVEL', 'n'),
         ('sinp', 680, Y2 + 8, 19, 'INPUT', 'a'),
         ('depth', 1030, Y1, 22, 'DEPTH', 'dep'), ('rate', 1105, Y1, 22, 'RATE', 'n'), ('lrph', 1180, Y1, 22, 'L-R PHASE', 'ph'),
         ('att', 1262, Y1, 18, 'A', 'n'), ('dec', 1322, Y1, 18, 'D', 'n'), ('sus', 1382, Y1, 18, 'S', 'n'), ('rel', 1442, Y1, 18, 'R', 'n'),
         ('phspd', 1560, Y1, 22, 'SPEED', 'n'), ('phdep', 1640, Y1, 22, 'DEPTH', 'n'), ('disout', 1640, Y3 - 10, 17, 'OUTPUT', 'n'),
         ('high', 1735, Y1, 20, 'HIGH', 'eq'), ('low', 1802, Y1, 20, 'LOW', 'eq'), ('main', 1768, Y2 + 12, 26, 'MAIN VOLUME', 'a')]
BW, BH = 34, 20
# Tasten: (Schlüssel, x, y, Breite, Beschriftung über der Taste oder None)
BTNS = [('mp2', 330, Y2, BW, '2'), ('mp4', 370, Y2, BW, '4'), ('mp8', 410, Y2, BW, '8'),
        ('mlp', 460, Y2, BW, 'LP'), ('mhp', 500, Y2, BW, 'HP'), ('mbp', 540, Y2, BW, 'BP'), ('mnt', 580, Y2, BW, 'NOTCH'),
        ('sp2', 750, Y2, BW, '2'), ('sp4', 790, Y2, BW, '4'),
        ('slp', 840, Y2, BW, 'LP'), ('shp', 880, Y2, BW, 'HP'), ('sbp', 920, Y2, BW, 'BP'), ('snt', 960, Y2, BW, 'NOTCH'),
        ('link', 930, Y1 - 22, 44, None), ('inv', 930, Y1 + 26, 44, None),
        ('lfo', 1128, Y2, BW, 'LFO'), ('env', 1172, Y2, BW, 'ENV'), ('wave', 1232, Y2, 40, None), ('dest', 1300, Y2, 40, None),
        ('tcut', 1360, Y2, BW, 'CUT'), ('tres', 1402, Y2, BW, 'RES'), ('trig', 1452, Y2, 40, 'TRIGGER'),
        ('tap', 1040, Y3, 44, 'TAP'), ('clk', 1100, Y3, 36, None),
        ('b0', 1180, Y3, BW, '2/1'), ('b1', 1222, Y3, BW, '1/1'), ('b2', 1264, Y3, BW, '1/2'), ('b3', 1306, Y3, BW, '1/4'), ('b4', 1348, Y3, BW, '1/8'), ('b5', 1390, Y3, BW, '1/16'),
        ('trip', 1442, Y3, 40, '3'),
        ('phon', 1560, Y2, 44, 'PHASER'), ('dison', 1640, Y2, 44, 'DIST'),
        ('route', 116, Y3 - 4, 58, None)]
# Leuchten: (Schlüssel, x, y, Beschriftung rechts oder None); Tasten ohne eigene Leuchte darunter zeigen ihren Zustand über diese Liste
def ledOver(k):   # Leuchte über einer Taste
    for b in BTNS:
        if b[0] == k: return (b[1], b[2] - BH / 2 - 9)
LEDS = []
for k in ('mp2', 'mp4', 'mp8', 'mlp', 'mhp', 'mbp', 'mnt', 'sp2', 'sp4', 'slp', 'shp', 'sbp', 'snt', 'lfo', 'env', 'tcut', 'tres', 'trig', 'tap', 'b0', 'b1', 'b2', 'b3', 'b4', 'b5', 'trip', 'phon', 'dison'):
    x, y = ledOver(k); LEDS.append((k, x, y, None))
LEDS += [('link', 896, Y1 - 22, None), ('inv', 896, Y1 + 26, None)]
LEDS += [('wtri', 1214, Y2 - 24, None), ('wsqr', 1226, Y2 - 24, None), ('wsaw', 1238, Y2 - 24, None), ('wrnd', 1250, Y2 - 24, None)]
LEDS += [('dmono', 1290, Y2 - 24, None), ('dster', 1310, Y2 - 24, None)]
LEDS += [('crate', 1130, Y3 - 14, 'RATE'), ('cbpm', 1130, Y3 - 2, 'BPM'), ('chost', 1130, Y3 + 10, 'HOST')]
LEDS += [('rst', 92, Y3 - 30, None), ('rmono', 116, Y3 - 30, None), ('rboth', 140, Y3 - 30, None)]
LEDS += [('mod', 1490, Y1 - 40, None), ('pk', 1810, Y2 - 22, None)]
DISP = (1020, Y2 - 22, 84, 40)   # Siebensegment-Anzeige Tempo (x, y, Breite, Höhe)
def font(px, f=FB): return ImageFont.truetype(f, int(round(px * S)))
def draw():
    im = Image.new('RGB', (W * S, H * S)); d = ImageDraw.Draw(im)
    for y in range(0, H * S):   # matt eloxiert, leichter Verlauf
        v = int(6 * (1 - y / (H * S)) + 2 * math.sin(y * 0.05))
        d.line([(0, y), (W * S, y)], fill=(PANEL[0] + v, PANEL[1] + v, PANEL[2] + v))
    d.rectangle([0, 0, W * S - 1, H * S - 1], outline=(24, 25, 28), width=4 * S)
    for x in (14, W - 14):
        for y in (22, H - 22):
            d.ellipse([(x - 6) * S, (y - 6) * S, (x + 6) * S, (y + 6) * S], fill=(120, 122, 126), outline=(30, 30, 32), width=S); d.line([((x - 4) * S, y * S), ((x + 4) * S, y * S)], fill=(50, 50, 54), width=2 * S)
    def ctext(x, y, t, px=12, f=FB, col=INK):
        ff = font(px, f); w = d.textlength(t, font=ff); d.text((x * S - w / 2, y * S), t, font=ff, fill=col)
    def ltext(x, y, t, px=11, f=FN, col=DIM):
        d.text((x * S, y * S), t, font=font(px, f), fill=col)
    # Titel
    ctext(110, 62, 'KASKADE 42', 25, FB, INK); d.line([(36 * S, 96 * S), (184 * S, 96 * S)], fill=ACC, width=2 * S)
    ctext(110, 104, 'analog filter module', 11.5, FN, DIM); ctext(110, 128, 'circuit model after the', 10.5, FN, DIM); ctext(110, 143, 'Akai MFC42', 10.5, FN, DIM)
    ctext(110, 166, 'own design', 9.5, FN, DIM)
    ctext(116, Y3 - 52, 'INPUT ROUTING', 10, FB, INK); ltext(76, Y3 - 22, 'ST', 8.5); ltext(104, Y3 - 22, 'MONO', 8.5); ltext(134, Y3 - 22, 'BOTH', 8.5)
    # Blöcke
    blocks = [(200, 608, 'MONO CHANNEL'), (630, 990, 'STEREO CHANNEL'), (1000, 1505, 'GROOVE MODULATOR'), (1520, 1680, 'EFFECTS'), (1700, 1830, 'OUTPUT')]
    for x0, x1, t in blocks:
        d.rounded_rectangle([x0 * S, 26 * S, x1 * S, (H - 18) * S], radius=6 * S, outline=(88, 90, 96), width=S)
        ff = font(11.5); w = d.textlength(t, font=ff); xm = (x0 + x1) / 2
        d.rectangle([(xm * S - w / 2 - 8 * S), 20 * S, (xm * S + w / 2 + 8 * S), 34 * S], fill=PANEL); d.text((xm * S - w / 2, 20 * S), t, font=ff, fill=ACC)
    ctext(1600, 46, 'PHASER', 10, FN, DIM); ctext(1575, Y3 - 16, 'DISTORTION', 9.5, FN, DIM)
    ctext(1765, 46, 'EQ', 10, FN, DIM)
    ctext(410, Y2 + 24, 'POLES', 9.5, FN, DIM); ctext(520, Y2 + 24, 'TYPE', 9.5, FN, DIM)
    ctext(770, Y2 + 24, 'POLES', 9.5, FN, DIM); ctext(900, Y2 + 24, 'TYPE', 9.5, FN, DIM)
    ltext(908, Y1 - 50, 'LINK', 10, FB, INK); ltext(908, Y1 - 2, 'INVERT', 10, FB, INK)
    ltext(1286, Y2 - 44, 'M', 9, FN, DIM); ltext(1306, Y2 - 44, 'S', 9, FN, DIM)
    for i, xw in enumerate((1214, 1226, 1238, 1250)):   # Wellenformen als kleine Zeichen über den Leuchten
        yb, yt = (Y2 - 36) * S, (Y2 - 44) * S; xa, xb = (xw - 4.5) * S, (xw + 4.5) * S; xm = xw * S
        if i == 0: d.line([(xa, yb), (xm, yt), (xb, yb)], fill=DIM, width=S)
        elif i == 1: d.line([(xa, yb), (xa, yt), (xm, yt), (xm, yb), (xb, yb), (xb, yt)], fill=DIM, width=S)
        elif i == 2: d.line([(xa, yb), (xb, yt), (xb, yb)], fill=DIM, width=S)
        else: d.line([(xa, yb - 3 * S), ((xw - 1.5) * S, yb - 3 * S), ((xw - 1.5) * S, yt), ((xw + 1.5) * S, yt), ((xw + 1.5) * S, yb), (xb, yb)], fill=DIM, width=S)
    ctext(1232, Y2 + 16, 'WAVE', 9.5, FN, DIM); ctext(1300, Y2 + 16, 'DEST', 9.5, FN, DIM)
    ctext(1100, Y3 + 16, 'CLOCK', 9.5, FN, DIM)
    ctext(1285, Y3 + 26, 'BEAT', 9.5, FN, DIM); ctext(1062, Y2 + 26, 'TEMPO', 9.5, FN, DIM); ctext(1490, Y1 - 58, 'MOD', 8.5, FN, DIM)
    ctext(1810, Y2 - 40, 'PEAK', 8, FN, DIM)
    ctext(1350, 160, 'ENVELOPE', 9.5, FN, DIM); d.line([(1245 * S, 166 * S), (1310 * S, 166 * S)], fill=(110, 112, 116), width=S); d.line([(1390 * S, 166 * S), (1460 * S, 166 * S)], fill=(110, 112, 116), width=S)
    # Anzeige
    x, y, w, h = DISP; d.rounded_rectangle([(x - 3) * S, (y - 3) * S, (x + w + 3) * S, (y + h + 3) * S], radius=4 * S, fill=(18, 18, 20), outline=(90, 92, 98), width=S)
    # Knöpfe
    for k, x, y, r, lab, kind in KNOBS:
        ff = font(10.5 if r >= 22 else 10, FB); w = d.textlength(lab, font=ff); d.text((x * S - w / 2, (y + r + 11) * S), lab, font=ff, fill=INK)
        def mark(a, r1, r2, col=DIM, wd=1.4):
            d.line([((x + r1 * math.sin(a)) * S, (y - r1 * math.cos(a)) * S), ((x + r2 * math.sin(a)) * S, (y - r2 * math.cos(a)) * S)], fill=col, width=max(1, int(wd * S)))
        for j in range(11):
            a = (-150 + 30 * j) * math.pi / 180; mark(a, r + 3, r + (8 if j in (0, 5, 10) else 6))
        fs = font(8.5, FN)
        def lab2(a, t):
            tw = d.textlength(t, font=fs); sx = 1 if a > 0 else -1; d.text(((x + sx * (r * 0.5 + 9)) * S - (0 if sx > 0 else tw), (y + r * 0.87 - 4) * S), t, font=fs, fill=DIM)
        if kind == 'pan': lab2(-150 * math.pi / 180, 'L'); lab2(150 * math.pi / 180, 'R')
        elif kind in ('dep', 'eq'): lab2(-150 * math.pi / 180, '−'); lab2(150 * math.pi / 180, '+')
        elif kind == 'ph': lab2(-150 * math.pi / 180, '0°'); lab2(150 * math.pi / 180, '180°')
        sh = Image.new('L', (W * S, H * S), 0); ImageDraw.Draw(sh).ellipse([(x - r + 2) * S, (y - r + 5) * S, (x + r + 2) * S, (y + r + 5) * S], fill=200)
        sh = sh.filter(ImageFilter.GaussianBlur(4 * S)); im.paste((16, 16, 18), mask=sh); d = ImageDraw.Draw(im)
        for i in range(int(r * S), 0, -1):   # Kappe mit Glanz oben links, Rändelung angedeutet
            t = i / (r * S); f = 0.7 + 0.45 * (1 - t) ** 0.7; ox, oy = -0.16 * (r - i / S), -0.2 * (r - i / S)
            c = tuple(min(255, int(v * f)) for v in (58, 59, 63)); d.ellipse([(x + ox) * S - i, (y + oy) * S - i, (x + ox) * S + i, (y + oy) * S + i], fill=c)
        for j in range(36):
            a = j * 10 * math.pi / 180; d.line([((x + (r - 2) * math.sin(a)) * S, (y - (r - 2) * math.cos(a)) * S), ((x + r * math.sin(a)) * S, (y - r * math.cos(a)) * S)], fill=(30, 30, 33), width=S)
        d.ellipse([(x - r * 0.55) * S, (y - r * 0.55) * S, (x + r * 0.55) * S, (y + r * 0.55) * S], outline=(84, 86, 92), width=S)
    # Tasten
    for k, x, y, w, lab in BTNS:
        sh = Image.new('L', (W * S, H * S), 0); ImageDraw.Draw(sh).rounded_rectangle([(x - w / 2 + 1) * S, (y - BH / 2 + 3) * S, (x + w / 2 + 1) * S, (y + BH / 2 + 3) * S], radius=3 * S, fill=180)
        sh = sh.filter(ImageFilter.GaussianBlur(2 * S)); im.paste((14, 14, 16), mask=sh); d = ImageDraw.Draw(im)
        d.rounded_rectangle([(x - w / 2) * S, (y - BH / 2) * S, (x + w / 2) * S, (y + BH / 2) * S], radius=3 * S, fill=(176, 178, 182), outline=(20, 20, 22), width=S)
        d.rounded_rectangle([(x - w / 2 + 2) * S, (y - BH / 2 + 2) * S, (x + w / 2 - 2) * S, (y + BH / 2 - 5) * S], radius=2 * S, fill=(206, 208, 212))
        if lab: ff = font(8.5 if len(lab) > 3 else 9.5, FB); tw = d.textlength(lab, font=ff); d.text((x * S - tw / 2, (y + BH / 2 + 3) * S), lab, font=ff, fill=INK)
    for k, x, y, lab in LEDS:
        if lab: ltext(x + 8, y - 6, lab, 8, FN, DIM)
        d.ellipse([(x - 5) * S, (y - 5) * S, (x + 5) * S, (y + 5) * S], fill=(20, 20, 22)); d.ellipse([(x - 3.6) * S, (y - 3.6) * S, (x + 3.6) * S, (y + 3.6) * S], fill=(70, 30, 22))
    return im
def cname(k): return k.upper()
def main():
    im = draw().resize((W, H), Image.LANCZOS)
    os.makedirs(GEN, exist_ok=True); jp = os.path.join(GEN, 'kaskadepanel.jpg'); im.save(jp, quality=90)
    geo = {'W': W, 'H': H, 'knobs': [{'k': k, 'x': x, 'y': y, 'r': r, 'kind': kind} for k, x, y, r, _, kind in KNOBS], 'buttons': [{'k': k, 'x': x, 'y': y, 'w': w, 'h': BH} for k, x, y, w, _ in BTNS],
           'leds': [{'k': k, 'x': x, 'y': y} for k, x, y, _ in LEDS], 'disp': DISP}
    json.dump(geo, open(os.path.join(GEN, 'kaskadegeo.json'), 'w'))
    data = open(jp, 'rb').read()
    with open(os.path.join(GEN, 'kaskadepanel_jpg.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/kaskade_panel.py: gezeichnete Frontplatte Kaskade 42 (JPEG)\nstatic const unsigned char KSPANEL_JPG[] = {\n')
        for i in range(0, len(data), 24): f.write(','.join(str(b) for b in data[i:i + 24]) + ',\n')
        f.write('};\nstatic const unsigned int KSPANEL_JPG_LEN = %d;\n' % len(data))
    with open(os.path.join(GEN, 'kaskadegeo_gen.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/kaskade_panel.py: Lage der Bedienelemente auf kaskadepanel.jpg (Bildpunkte)\n')
        f.write('static const int KSW = %d, KSH = %d;\n' % (W, H))
        f.write('enum KsKnob { %s, KK_N };\n' % ', '.join('KK_' + cname(k) for k, *_ in KNOBS))
        f.write('static const double KSKNOB[KK_N][3] = {%s};   // Mitte x, y, Radius\n' % ', '.join('{%d, %d, %d}' % (x, y, r) for _, x, y, r, *_ in KNOBS))
        f.write('enum KsBtn { %s, KB_N };\n' % ', '.join('KB_' + cname(k) for k, *_ in BTNS))
        f.write('static const double KSBTN[KB_N][4] = {%s};   // Mitte x, y, Breite, Höhe\n' % ', '.join('{%d, %d, %d, %d}' % (x, y, w, BH) for _, x, y, w, _ in BTNS))
        f.write('enum KsLed { %s, KL_N };\n' % ', '.join('KL_' + cname(k) for k, *_ in LEDS))
        f.write('static const double KSLED[KL_N][2] = {%s};   // Mitte x, y\n' % ', '.join('{%g, %g}' % (x, y) for _, x, y, _ in LEDS))
        f.write('static const double KSDISP[4] = {%d, %d, %d, %d};   // Tempoanzeige x, y, Breite, Höhe\n' % DISP)
    crop = im.crop((200, 24, 610, 324)).resize((300, 220), Image.LANCZOS)
    ICO = os.path.join(R, 'web', 'tonestack', 'assets', 'icons'); os.makedirs(ICO, exist_ok=True)
    sq = Image.new('RGB', (300, 300), PANEL); sq.paste(crop, (0, 40))
    for n in (180, 192, 512): sq.resize((n, n), Image.LANCZOS).save(os.path.join(ICO, 'kaskade-42-%d.png' % n), optimize=True)
    m = Image.new('RGB', (512, 512), PANEL); m.paste(sq.resize((410, 410), Image.LANCZOS), (51, 51)); m.save(os.path.join(ICO, 'kaskade-42-maskable-512.png'), optimize=True)
    print('ok', len(data), 'Bytes')
main()
