# Bettet frisch gebaute WebAssembly-Kerne in die Web-Seiten ein: python3 engine/tools/embed_wasm.py [repo]
import base64, os, re, sys
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
B = os.path.join(R, 'engine', 'build')
targets = {'laney-core.wasm': ['web/tonestack/laney-aor50/index.html'],
           'b100ii-core.wasm': ['web/tonestack/lametta-b100ii/index.html'],
           'b15nf-core.wasm': ['web/tonestack/ampfett-b15nf/index.html'],
           'gk800rb-core.wasm': ['web/tonestack/gk-800rb/index.html'],
           'g100-core.wasm': ['web/tonestack/lametta-g100/index.html'],
           'b100iii-core.wasm': ['web/tonestack/lametta-b100iii/index.html'],
           'svtcl-core.wasm': ['web/tonestack/ampfett-svtcl/index.html'],
           'wieneq-core.wasm': ['web/tonestack/wien-eq/index.html'],
           'ampfett76-core.wasm': ['web/tonestack/ampfett-76/index.html'],
           'loldano-core.wasm': ['web/tonestack/loldano-slo100/index.html'],
           'kaiserin-core.wasm': ['web/tonestack/kaiserin-reverb/index.html'],
           'blech-core.wasm': ['web/tonestack/blech-140/index.html'],
           'wisent-core.wasm': ['web/tonestack/wisent-echoreck/index.html'],
           'viereck-core.wasm': ['web/tonestack/viereck-34/index.html'],
           'cultec-core.wasm': ['web/tonestack/cultec-eq1a/index.html'],
           'svt3pro-core.wasm': ['web/tonestack/ampfett-svt3pro/index.html'],
           'fakeei-core.wasm': ['web/tonestack/fakeei-mfc42/index.html'],
           'etlusch-core.wasm': ['web/tonestack/etlusch/index.html'],
           'mothers-core.wasm': ['web/tonestack/mothers-drummer/index.html']}
for wasm, files in targets.items():
    if not os.path.exists(os.path.join(B, wasm)): sys.exit('fehlt: engine/build/' + wasm + ' (erst bash engine/build.sh mit wasi-sdk)')
    b64 = base64.b64encode(open(os.path.join(B, wasm), 'rb').read()).decode()
    for f in files:
        p = os.path.join(R, f); h = open(p, encoding='utf-8').read()
        h2, n = re.subn(r'(<script id="wasmcore" type="text/plain">)[^<]*(</script>)', lambda m: m.group(1) + b64 + m.group(2), h)
        if n != 1: print('nicht gefunden in', f); continue
        open(p, 'w', encoding='utf-8').write(h2); print(wasm, '→', f)
