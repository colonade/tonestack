#!/bin/bash
# Prüft, ob die frisch gebauten Programme mit den ausgelieferten übereinstimmen (Byte für Byte): WebAssembly in den Seiten, Plugins in dist/*.zip.
E="$(cd "$(dirname "$0")" && pwd)"; R="$(dirname "$E")"; cd "$E"
python3 - "$R" <<'PY'
import base64, re, sys, os
R = sys.argv[1]; B = os.path.join(R, 'engine', 'build')
def emb(f): return base64.b64decode(re.search(r'<script id="wasmcore" type="text/plain">([^<]*)</script>', open(os.path.join(R, f), encoding='utf-8').read()).group(1).strip())
for w, f in [('laney-core.wasm', 'web/tonestack/laney-aor50/index.html'), ('b100ii-core.wasm', 'web/tonestack/lametta-b100ii/index.html'), ('b15nf-core.wasm', 'web/tonestack/ampfett-b15nf/index.html'), ('gk800rb-core.wasm', 'web/tonestack/gk-800rb/index.html'), ('g100-core.wasm', 'web/tonestack/lametta-g100/index.html'), ('b100iii-core.wasm', 'web/tonestack/lametta-b100iii/index.html'), ('svtcl-core.wasm', 'web/tonestack/ampfett-svtcl/index.html'), ('wieneq-core.wasm', 'web/tonestack/wien-eq/index.html'), ('ampfett76-core.wasm', 'web/tonestack/ampfett-76/index.html'), ('loldano-core.wasm', 'web/tonestack/loldano-slo100/index.html'), ('kaiserin-core.wasm', 'web/tonestack/kaiserin-reverb/index.html'), ('blech-core.wasm', 'web/tonestack/blech-140/index.html'), ('wisent-core.wasm', 'web/tonestack/wisent-echoreck/index.html'), ('viereck-core.wasm', 'web/tonestack/viereck-34/index.html'), ('cultec-core.wasm', 'web/tonestack/cultec-eq1a/index.html'), ('svt3pro-core.wasm', 'web/tonestack/ampfett-svt3pro/index.html'), ('fakeei-core.wasm', 'web/tonestack/fakeei-mfc42/index.html'), ('etlusch-core.wasm', 'web/tonestack/etlusch/index.html'), ('mothers-core.wasm', 'web/tonestack/mothers-drummer/index.html')]:
    p = os.path.join(B, w)
    if not os.path.exists(p): continue
    if open(p, 'rb').read() == emb(f): print(f'{w}: identisch mit der Seite'); continue
    print(f'{w}: Bytes weichen von der Seite ab', end='')
    import subprocess, tempfile; tf = tempfile.NamedTemporaryFile(suffix='.wasm', delete=False); tf.write(emb(f)); tf.close()   # Klang vergleichen
    if w in ('b15nf-core.wasm', 'gk800rb-core.wasm', 'g100-core.wasm', 'b100iii-core.wasm', 'svtcl-core.wasm', 'wieneq-core.wasm', 'ampfett76-core.wasm', 'loldano-core.wasm', 'kaiserin-core.wasm', 'blech-core.wasm', 'wisent-core.wasm', 'viereck-core.wasm', 'cultec-core.wasm', 'svt3pro-core.wasm', 'fakeei-core.wasm', 'etlusch-core.wasm', 'mothers-core.wasm'): print(' (kein Klangvergleich für diesen Kern)'); os.unlink(tf.name); continue
    cmp = 'engine/tests/wasmcompare.js' if w == 'laney-core.wasm' else 'engine/tests/ywasmcompare.js'
    print(', Klangvergleich:'); print(subprocess.run(['node', os.path.join(R, cmp), p, tf.name], capture_output=True, text=True).stdout); os.unlink(tf.name)
import zipfile, glob   # Plugin-Pakete (dist/, aus scripts/pack-plugins.sh oder aus dem GitHub-Release) gegen den frischen Bau
zs = sorted(glob.glob(os.path.join(R, 'dist', '*.zip')))
if not zs: print('dist/: keine Plugin-Pakete (bash scripts/pack-plugins.sh oder gh release download)')
for z in zs:
    with zipfile.ZipFile(z) as zf:
        win = '_Windows-' in os.path.basename(z)   # Windows-Pakete gegen engine/build/win (bash engine/win/build.sh)
        for n in zf.namelist():
            if win and n.endswith('.clap'): a = os.path.join(B, 'win', 'CLAP', n)
            elif win and n.endswith('.vst3') and '/x86_64-win/' in n: a = os.path.join(B, 'win', 'VST3', n)
            elif win: continue
            elif n.endswith('.clap'): a = os.path.join(B, n)
            elif (n.endswith('.so') or n.endswith('/moduleinfo.json')) and '.vst3/' in n: a = os.path.join(B, 'vst3', n)   # moduleinfo.json ab 2026-11-27
            else: continue
            if not os.path.exists(a): print(os.path.basename(z) + ' / ' + n + ': nicht gebaut' + (' (bash engine/win/build.sh)' if win else '')); continue
            print(os.path.basename(z) + ' / ' + n.split('/')[0] + ': ' + ('identisch mit dem Bau' if zf.read(n) == open(a, 'rb').read() else 'ABWEICHEND vom Bau'))
import subprocess, tarfile, io, platform   # DEB-Pakete (scripts/pack-deb.sh) und Archive (scripts/pack-tarball.sh) gegen den Linux-Bau
# ab 2026-11-27: auch moduleinfo.json der VST3-Bundles und die Archive; Pakete einer anderen Architektur (ARM64 hier auf x86-64) lassen sich hier
# nicht nachbauen – sie prüft der Job „nachbau“ auf GitHub (zweiter Rechner, bytegleich), hier nur gezählt
here = {'x86_64': ('amd64', 'x86_64'), 'aarch64': ('arm64', 'aarch64')}.get(platform.machine(), ('', ''))
def cmp_member(label, n, data):
    if n.startswith('clap/') or n.startswith('vst3/'): rel = n
    elif n.startswith('usr/lib/clap/'): rel = 'clap/' + n[len('usr/lib/clap/'):]
    elif n.startswith('usr/lib/vst3/'): rel = 'vst3/' + n[len('usr/lib/vst3/'):]
    else: return
    a = os.path.join(B, rel[len('clap/'):]) if rel.startswith('clap/') else os.path.join(B, rel)
    if not (rel.endswith('.clap') or rel.endswith('.so') or rel.endswith('moduleinfo.json')): return
    if not os.path.exists(a): print(label + ' / ' + n + ': nicht gebaut'); return
    print(label + ' / ' + os.path.basename(n) + ': ' + ('identisch mit dem Bau' if data() == open(a, 'rb').read() else 'ABWEICHEND vom Bau'))
fremd = 0
for d in sorted(glob.glob(os.path.join(R, 'dist', '*.deb'))):
    if not d.endswith('_' + here[0] + '.deb'): fremd += 1; continue
    t = tarfile.open(fileobj=io.BytesIO(subprocess.run(['dpkg-deb', '--fsys-tarfile', d], capture_output=True, check=True).stdout))
    for m in t.getmembers():
        if m.isfile(): cmp_member(os.path.basename(d), m.name[2:] if m.name.startswith('./') else m.name, lambda m=m: t.extractfile(m).read())
for d in sorted(glob.glob(os.path.join(R, 'dist', 'tonestack-plugins-*-linux-*.tar.gz'))):
    if not d.endswith('-linux-' + here[1] + '.tar.gz'): fremd += 1; continue
    t = tarfile.open(d)
    for m in t.getmembers():
        if m.isfile(): cmp_member(os.path.basename(d), m.name.split('/', 1)[1] if '/' in m.name else m.name, lambda m=m: t.extractfile(m).read())
if fremd: print(f'{fremd} Paket(e) anderer Architektur: hier nicht nachgebaut (Job „nachbau“ im Bau auf GitHub)')
PY
