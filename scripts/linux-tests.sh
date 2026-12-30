#!/bin/bash
# Rechen-, Schaltungs- und Echtzeitprüfungen der Linux-Fassung (ab 2026-11-27 aus .github/workflows/plugins.yml hierher, damit die Jobs für x86-64 und
# ARM64 dieselbe Liste laufen lassen). Vorher: VST3=1 bash engine/build.sh.   bash scripts/linux-tests.sh
set -euo pipefail   # Ausgaben mit sed -n kürzen, nicht mit head: head schlösse die Leitung vorzeitig, das Prüfprogramm bekäme SIGPIPE (Status 141)
cd "$(dirname "$0")/.."
for p in Laney_AOR50 Lametta_B100II AmpFett_B15NF GK_800RB Lametta_G100 Lametta_B100III AmpFett_SVTCL Wien_EQ AmpFett_76 Loldano_SLO100 Kaiserin_Reverb Blech_140 Wisent_Echoreck Viereck_34 Cultec_EQ1A AmpFett_SVT3PRO FakeEi_MFC42 Etlusch Mothers_Drummer; do ./engine/build/plugtest engine/build/$p.clap params | sed -n 1,1p; done
./engine/build/b15test | tail -3
./engine/build/gktest | sed -n 1,8p
./engine/build/g100test | grep -E "Abweichung|ABWEICHUNG|Knoten"
./engine/build/b3test | grep -E "Abweichung|ABWEICHUNG|BEKANNT|Knoten"
./engine/build/svttest | grep -E "Abweichung|ABWEICHUNG|BEKANNT|Knoten"
./engine/build/weqtest
./engine/build/u76test | grep -E "ABWEICHUNG|bestanden|Verhältnis|Schwelle|Dämpfung, |Attack|Release"
./engine/build/slotest | grep -E "Abweichung|ABWEICHUNG|Leistung|Ruhestrom"
./engine/build/switchtest | tail -1
./engine/build/kaitest rt | tail -3
./engine/build/blechtest conv | tail -3
./engine/build/blechtest rate | tail -4
./engine/build/blechcache engine/build/Blech_140.clap
# Wisent (ab 1.10): alle Teilprüfungen bei 48 kHz und bei 44,1 / 96 / 192 kHz (ratenfest), dazu der in die Seite eingebettete WebAssembly-Kern gegen den C++-Kern
./engine/build/wisenttest ci | grep -E "ABWEICHUNG|Schwelle|Latenz|größte|Speicher|fertig|FEHLER"
for r in 44100 96000 192000; do echo "Wisent bei $r Hz:"; FS=$r ./engine/build/wisenttest ci | grep -E "ABWEICHUNG|fertig|FEHLER"; done
W=$(mktemp -d); python3 -I - "$W" <<'PY'
import base64, math, re, struct, sys
d = sys.argv[1]; h = open('web/tonestack/wisent-echoreck/index.html', encoding='utf-8').read()
open(d + '/core.wasm', 'wb').write(base64.b64decode(re.search(r'<script id="wasmcore" type="text/plain">([^<]*)</script>', h).group(1).strip()))
fs = 48000; x = [0.3 * math.sin(2 * math.pi * 330 * i / fs) * (1 if i < fs // 2 else 0) + 0.1 * math.sin(2 * math.pi * 2500 * i / fs) * (1 if fs <= i < fs + fs // 4 else 0) for i in range(2 * fs)]
open(d + '/in.f32', 'wb').write(struct.pack('<%df' % len(x), *x))
PY
./engine/build/wisenttest wav "$W/in.f32" "$W/cpp.f32" 1 0.25 0.5 0.8 0100 0100
node engine/tests/wisentwasm.js "$W/core.wasm" "$W/in.f32" "$W/cpp.f32"
# Wisent (ab 1.10): Regler gleiten unabhängig von der Blockgröße (F4): Sprung von INPUT, SWELL, VOLUME, WOBBLE, LEVEL, OUTPUT, Betriebsart bei 0,198 s
# (für alle Blockgrößen ein Blockanfang); Blockgrößen 1, 32, 33, 96 müssen Bit für Bit gleich rechnen
for b in 1 32 33 96; do EVENTS="0.198:0=10,1=8,2=4,15=6,19=10,14=500,5=2" ./engine/build/plugtest engine/build/Wisent_Echoreck.clap render "$W/in.f32" "$W/blk$b.f32" "" 48000 $b | sed -n 1,1p; done
python3 -I - "$W" <<'PY'
import struct, sys
d = sys.argv[1]; r = lambda b: struct.unpack('<%df' % (len(open(d + '/blk%d.f32' % b, 'rb').read()) // 4), open(d + '/blk%d.f32' % b, 'rb').read())
a = r(1); bad = [b for b in (32, 33, 96) if r(b) != a]; print('Wisent Blockgrößen 1/32/33/96 nach Reglersprung:', 'bitgleich' if not bad else 'ABWEICHUNG bei %s' % bad); sys.exit(1 if bad else 0)
PY
rm -r -- "$W"
./engine/build/viereck_test | tail -8
./engine/build/cultec_test | grep -E "\\[|ABWEICHUNG|fertig|FEHLER"
./engine/build/cultec_test all r | grep -E "\\[|ABWEICHUNG|fertig|FEHLER"
./engine/build/svt3test q
./engine/build/svt3amp
./engine/build/mfc42test q | grep -E "^\[|ABWEICHUNG|bestanden|größte|Tonhöhe|Echtzeit|Störbänder|Cent"
./engine/build/fakeeiplugtest engine/build/FakeEi_MFC42.clap | grep -E "^\[|ABWEICHUNG|bestanden|Bypass|schläft|wach"
./engine/build/etluschtest q | grep -E "^\[|ABWEICHUNG|bestanden|größte|Echtzeit|Schwelle|bitgleich|rechts|Ausgangsart"
./engine/build/dfamtest | grep -E "^FEHL|Abweichungen"
./engine/build/motherstest engine/build/Mothers_Drummer.clap | grep -E "^FEHL|Abweichungen"
./engine/build/b15pre | tail -1
./engine/build/svtpre | tail -1
./engine/build/slopre | tail -1
./engine/build/slothd | tail -2
./engine/build/slobassck | tail -1
./engine/build/ecc83ds | tail -4
for p in Laney_AOR50 Lametta_B100II AmpFett_B15NF GK_800RB Lametta_G100 Lametta_B100III AmpFett_SVTCL Wien_EQ AmpFett_76 Loldano_SLO100 Kaiserin_Reverb Blech_140 Wisent_Echoreck Viereck_34 Cultec_EQ1A AmpFett_SVT3PRO FakeEi_MFC42 Etlusch Mothers_Drummer; do ./engine/build/rtcheck engine/build/$p.clap 2 256 > rt-$p.log; done; cat rt-*.log > rt.log; python3 mac/rtnotice.py Echtzeit-Linux rt.log
