#!/usr/bin/env python3
# Zeichnet die Frontplatte des AmpFett SVT-3PRO (Bedienelemente in der Reihenfolge der Ampeg-Bedienungsanleitung: INPUT, BRIGHT, −15 dB, GAIN, ULTRA HI,
# ULTRA LO, BASS, MIDRANGE, FREQUENCY (fünf Stellungen), TREBLE, MASTER, TUBE GAIN, GRAPHIC EQ, neun Schieberegler und LEVEL; PEAK-LED unter GAIN; ohne MUTE und POWER;
# kein Foto, kein Logo; Schriftzug „AmpFett“ in Damion wie beim SVT-CL, „SVT-3PRO“ in normaler Schrift; eigene Farben: dunkle Platte, helles Feld für den EQ) und schreibt
#   engine/gen/svt3panel.jpg   Bild 1760 × 280 (Knöpfe ohne Zeiger, Tasten ungedrückt, Schieber ohne Knopf, PEAK-LED dunkel; das zeichnen Seite und Plugin)
#   engine/gen/svt3geo.json    Lage der Bedienelemente in Bildpunkten
#   engine/gen/svt3panel_jpg.h, engine/gen/svt3geo_gen.h   für das Plugin
#   web/tonestack/assets/icons/ampfett-svt3pro-{180,192,512,maskable-512}.png   Ausschnitt um TUBE GAIN als Seitensymbol
#   python3 engine/tools/svt3_panel.py [repo]
import json, os, sys, math, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
GEN = os.path.join(R, 'engine', 'gen')
W, H, S = 1760, 280, 2
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf'
FN = '/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf'
FS = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts', 'Damion-Regular.ttf')
KY = 162; KR = 30
# (Schlüssel, x, Beschriftung, Skala): 'n' = 0 … 10, 'f' = fünf Stellungen
KNOBS = [('gain', 252, 'GAIN', 'n'), ('bass', 462, 'BASS', 'n'), ('mid', 574, 'MIDRANGE', 'n'), ('freq', 686, 'FREQUENCY', 'f'),
         ('treb', 798, 'TREBLE', 'n'), ('master', 910, 'MASTER', 'n'), ('tgain', 1022, 'TUBE GAIN', 'n')]
FPOS = [(-60, '1'), (-30, '2'), (0, '3'), (30, '4'), (60, '5')]   # FREQUENCY: Winkel der fünf Stellungen; 1 = 220 Hz … 5 = 3 kHz (wie am Gerät)
JX, JY, JR = 62, 160, 22
# Tasten (Schlüssel, x, y, Beschriftung): gedrückt zeichnen Seite/Plugin
BTN = [('bright', 140, 128, 'BRT'), ('pad', 140, 196, '−15dB'), ('uhi', 350, 128, 'HI'), ('ulo', 350, 196, 'LO'), ('eq', 1130, 162, 'EQ')]
BW, BH = 34, 22
# PEAK-LED (rot): Mitte und Radius der Linse; leuchtend zeichnen Seite und Plugin
LX, LY, LR = 252, 222, 5
# Schieber: x, oberes und unteres Ende des Wegs
SLX = [1196 + 54 * i for i in range(9)] + [1692]
SLT, SLB = 92, 232
SLN = ['33Hz', '80Hz', '150Hz', '300Hz', '600Hz', '900Hz', '2kHz', '5kHz', '9kHz', 'LEVEL']
def font(px, f=FB): return ImageFont.truetype(f, int(round(px * S)))
def main():
    im = Image.new('RGB', (W * S, H * S)); d = ImageDraw.Draw(im)
    rnd = random.Random(11)
    for y in range(H * S):   # dunkle, leicht gekörnte Platte
        t = y / (H * S); v = 34 + 8 * math.cos(math.pi * (t - 0.3)) + rnd.uniform(-2, 2)
        d.line([(0, y), (W * S, y)], fill=(int(v), int(v) + 1, int(v) + 3))
    # helles Feld für den Grafik-EQ
    d.rounded_rectangle([1098 * S, 44 * S, (W - 26) * S, (H - 18) * S], radius=10 * S, fill=(176, 179, 184))
    d.rectangle([0, 0, W * S - 1, H * S - 1], outline=(12, 12, 14), width=6 * S)
    ink = (226, 228, 232); dark = (30, 32, 36)
    def ctext(x, y, t, px=15, f=FB, col=None):
        ff = font(px, f); w = d.textlength(t, font=ff); d.text((x * S - w / 2, y * S), t, font=ff, fill=col or ink)
    d.text((34 * S, 2 * S), 'AmpFett', font=font(42, FS), fill=ink, stroke_width=S, stroke_fill=ink)
    tw = d.textlength('SVT-3PRO', font=font(26)); d.text(((W - 40) * S - tw, 10 * S), 'SVT-3PRO', font=font(26), fill=ink)
    for x in (198, 408, 1080):
        d.line([(x * S, 64 * S), (x * S, (H - 30) * S)], fill=(84, 86, 92), width=2 * S)
    # Buchse
    ctext(JX, JY - JR - 34, 'INPUT', 14)
    for r, c in [(JR + 6, (90, 92, 96)), (JR, (205, 208, 214)), (JR - 6, (120, 122, 128)), (JR - 10, (15, 15, 16))]:
        d.ellipse([(JX - r) * S, (JY - r) * S, (JX + r) * S, (JY + r) * S], fill=c)
    # Knöpfe
    for k, x, lab, sc in KNOBS:
        ctext(x, KY - KR - 52, lab, 14)
        if sc == 'n':
            for j in range(11):
                a = (-150 + 30 * j) * math.pi / 180; px, py = x + (KR + 8) * math.sin(a), KY - (KR + 8) * math.cos(a)
                d.ellipse([(px - 2) * S, (py - 2) * S, (px + 2) * S, (py + 2) * S], fill=ink)
                tx, ty = x + (KR + 17) * math.sin(a), KY - (KR + 17) * math.cos(a); ff = font(9.5, FN); t = str(j); tw = d.textlength(t, font=ff)
                d.text((tx * S - tw / 2, ty * S - 6 * S), t, font=ff, fill=ink)
        else:
            for deg, t in FPOS:
                a = deg * math.pi / 180; px, py = x + (KR + 8) * math.sin(a), KY - (KR + 8) * math.cos(a)
                d.ellipse([(px - 2.5) * S, (py - 2.5) * S, (px + 2.5) * S, (py + 2.5) * S], fill=ink)
                tx, ty = x + (KR + 19) * math.sin(a), KY - (KR + 19) * math.cos(a); ff = font(11, FB); tw = d.textlength(t, font=ff)
                d.text((tx * S - tw / 2, ty * S - 7 * S), t, font=ff, fill=ink)
        sh = Image.new('L', (W * S, H * S), 0); ImageDraw.Draw(sh).ellipse([(x - KR + 4) * S, (KY - KR + 7) * S, (x + KR + 4) * S, (KY + KR + 7) * S], fill=170)
        sh = sh.filter(ImageFilter.GaussianBlur(6 * S)); im.paste((6, 6, 8), mask=sh); d = ImageDraw.Draw(im)
        d.ellipse([(x - KR) * S, (KY - KR) * S, (x + KR) * S, (KY + KR) * S], fill=(16, 16, 18))
        for j in range(28):
            a = 2 * math.pi * j / 28; c = 40 + int(26 * max(0, math.cos(a + 2.3)))
            d.line([((x + (KR - 2) * math.cos(a)) * S, (KY + (KR - 2) * math.sin(a)) * S), ((x + (KR - 9) * math.cos(a)) * S, (KY + (KR - 9) * math.sin(a)) * S)], fill=(c, c, c + 2), width=3 * S)
        r2 = KR - 12
        for i in range(r2 * S, 0, -1):
            t = i / (r2 * S); v = int(40 + 50 * (1 - t) ** 0.7); ox, oy = -0.2 * (r2 - i / S), -0.25 * (r2 - i / S)
            d.ellipse([(x + ox) * S - i, (KY + oy) * S - i, (x + ox) * S + i, (KY + oy) * S + i], fill=(v, v, v + 2))
    # Tasten: Fassung und ungedrückte Kappe
    for k, x, y, lab in BTN:
        ctext(x, y - BH / 2 - 20, lab, 12, col=dark if k == 'eq' else ink)
        d.rounded_rectangle([(x - BW / 2 - 4) * S, (y - BH / 2 - 4) * S, (x + BW / 2 + 4) * S, (y + BH / 2 + 4) * S], radius=4 * S, fill=(10, 10, 12))
        d.rounded_rectangle([(x - BW / 2) * S, (y - BH / 2) * S, (x + BW / 2) * S, (y + BH / 2) * S], radius=3 * S, fill=(58, 60, 64))
    # PEAK-LED: Fassung, dunkle rote Linse, Beschriftung
    d.ellipse([(LX - LR - 3) * S, (LY - LR - 3) * S, (LX + LR + 3) * S, (LY + LR + 3) * S], fill=(12, 12, 14))
    d.ellipse([(LX - LR) * S, (LY - LR) * S, (LX + LR) * S, (LY + LR) * S], fill=(78, 18, 16))
    d.ellipse([(LX - LR * 0.55 - 1) * S, (LY - LR * 0.55 - 1) * S, (LX - LR * 0.55 + 1.5) * S, (LY - LR * 0.55 + 1.5) * S], fill=(140, 70, 66))
    ctext(LX, LY + LR + 6, 'PEAK', 11)
    ctext(350, 72, 'ULTRA', 13)
    ctext(1130, 108, 'GRAPHIC', 11, col=dark)
    # Schieber: Schlitz, Skala, Beschriftung
    for i, x in enumerate(SLX):
        ctext(x, 56, SLN[i], 11, col=dark)
        d.rounded_rectangle([(x - 3) * S, (SLT - 4) * S, (x + 3) * S, (SLB + 4) * S], radius=3 * S, fill=(22, 22, 24))
        for j in range(11):
            y = SLT + (SLB - SLT) * j / 10; L = 9 if j in (0, 5, 10) else 5
            d.line([((x - 8 - L) * S, y * S), ((x - 8) * S, y * S)], fill=dark, width=S)
            d.line([((x + 8) * S, y * S), ((x + 8 + L) * S, y * S)], fill=dark, width=S)
    for t, y in (('+', SLT - 7), ('0', (SLT + SLB) / 2 - 7), ('−', SLB - 7)):
        ff = font(11); d.text(((SLX[0] - 32) * S, y * S), t, font=ff, fill=dark)
    for x in (18, W - 18):
        for yy in (40, H - 40):
            d.ellipse([(x - 7) * S, (yy - 7) * S, (x + 7) * S, (yy + 7) * S], fill=(88, 90, 94))
    return im
def write():
    im = main().resize((W, H), Image.LANCZOS)
    os.makedirs(GEN, exist_ok=True); jp = os.path.join(GEN, 'svt3panel.jpg'); im.save(jp, quality=90)
    geo = {'w': W, 'h': H, 'knobs': {k: {'x': x, 'y': KY, 'r': KR, 'label': lab, 'scale': sc} for k, x, lab, sc in KNOBS},
           'fpos': [a for a, _ in FPOS], 'jack': {'x': JX, 'y': JY, 'r': JR}, 'buttons': {k: {'x': x, 'y': y, 'w': BW, 'h': BH} for k, x, y, _ in BTN},
           'sliders': {'x': SLX, 'top': SLT, 'bottom': SLB, 'names': SLN}, 'led': {'x': LX, 'y': LY, 'r': LR}}
    json.dump(geo, open(os.path.join(GEN, 'svt3geo.json'), 'w'))
    data = open(jp, 'rb').read()
    with open(os.path.join(GEN, 'svt3panel_jpg.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/svt3_panel.py: gezeichnete Frontplatte AmpFett SVT-3PRO (JPEG)\nstatic const unsigned char SVT3PANEL_JPG[] = {\n')
        for i in range(0, len(data), 24): f.write(','.join(str(b) for b in data[i:i + 24]) + ',\n')
        f.write('};\nstatic const unsigned int SVT3PANEL_JPG_LEN = %d;\n' % len(data))
    with open(os.path.join(GEN, 'svt3geo_gen.h'), 'w') as f:
        f.write('// erzeugt von engine/tools/svt3_panel.py: Lage der Bedienelemente auf svt3panel.jpg (Bildpunkte)\n')
        f.write('static const int SV3W = %d, SV3H = %d;\n' % (W, H))
        f.write('static const double SV3KNOB[%d][3] = {%s};   // GAIN, BASS, MIDRANGE, FREQUENCY, TREBLE, MASTER, TUBE GAIN\n' % (len(KNOBS), ', '.join('{%d, %d, %d}' % (x, KY, KR) for _, x, _, _ in KNOBS)))
        f.write('static const double SV3FPOS[5] = {%s};   // FREQUENCY: Winkel der Stellungen (Grad)\n' % ', '.join(str(a) for a, _ in FPOS))
        f.write('static const double SV3JACK[3] = {%d, %d, %d};\n' % (JX, JY, JR))
        f.write('static const double SV3BTN[%d][4] = {%s};   // BRIGHT, -15 dB, ULTRA HI, ULTRA LO, GRAPHIC EQ (Mitte x, y, Breite, Höhe)\n' % (len(BTN), ', '.join('{%d, %d, %d, %d}' % (x, y, BW, BH) for _, x, y, _ in BTN)))
        f.write('static const double SV3SLX[10] = {%s};   // Schieber 33 Hz … 9 kHz, LEVEL\n' % ', '.join(str(x) for x in SLX))
        f.write('static const double SV3SLT = %d, SV3SLB = %d;   // Weg des Schiebers: oben (+), unten (−)\n' % (SLT, SLB))
        f.write('static const double SV3LED[3] = {%d, %d, %d};   // PEAK-LED: Mitte x, y, Radius der Linse\n' % (LX, LY, LR))
    print('svt3panel.jpg', len(data), 'Bytes')
    S4 = 4; big = main_big(S4); x0 = KNOBS[6][1] - 95; crop = big.crop((x0 * S4, 66 * S4, (x0 + 190) * S4, 256 * S4))
    ICO = os.path.join(R, 'web', 'tonestack', 'assets', 'icons'); os.makedirs(ICO, exist_ok=True)
    for n in (180, 192, 512): crop.resize((n, n), Image.LANCZOS).save(os.path.join(ICO, 'ampfett-svt3pro-%d.png' % n), optimize=True)
    m = Image.new('RGB', (512, 512), (36, 37, 40)); m.paste(crop.resize((410, 410), Image.LANCZOS), (51, 51)); m.save(os.path.join(ICO, 'ampfett-svt3pro-maskable-512.png'), optimize=True)
def main_big(s):
    global S; old = S; S = s
    try: return main()
    finally: S = old
if __name__ == '__main__': write()
