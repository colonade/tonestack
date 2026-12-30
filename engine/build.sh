#!/bin/bash
# Baut CLAP-Plugins und WebAssembly-Kerne aus den Quellen.  bash engine/build.sh [--wasi /pfad/zu/wasi-sdk]
# Mit VST3=1 zusätzlich die VST3-Fassungen (cmake, ninja; holt beim ersten Mal clap-wrapper und VST3-SDK aus GitHub) → engine/build/vst3/*.vst3
# Voraussetzungen: g++ (C++17), node, python3, pkg-config, libcairo2-dev, libx11-dev; für WebAssembly das wasi-sdk 24
# (https://github.com/WebAssembly/wasi-sdk/releases, Standard /opt/wasi-sdk). Ergebnis in engine/build/.
set -euo pipefail
E="$(cd "$(dirname "$0")" && pwd)"; R="$(dirname "$E")"; WASI="${WASI:-/opt/wasi-sdk}"
[ "${1:-}" = "--wasi" ] && WASI="$2"
cd "$E"; mkdir -p build
# Härtung wie Debians dpkg-buildflags (hardening=+all, ab 2026-11-27): _FORTIFY_SOURCE, Stack-Schutz, RELRO und sofortiges Binden (BIND_NOW),
# dazu Sprungziel-Schutz je Architektur (ARM64: ohne zusammengezogenes Multiplizieren-Addieren, damit die Rechnung Bit für Bit der von x86-64 und
# WebAssembly folgt); -s entfernt die Symboltabelle, clap/exports.map lässt nur clap_entry exportiert. Ausdrücklich gesetzt, damit
# der Bau auf jeder Distribution gleich gehärtet ist, nicht nur dort, wo der Übersetzer es von selbst tut (Ubuntu).
# CXX/PKG_CONFIG für den Kreuzbau (engine/arm64/build.sh): dann nur die Plugins, ohne WebAssembly und Testwerkzeuge.
CXX="${CXX:-g++}"; PKGC="${PKG_CONFIG:-pkg-config}"
case "$($CXX -dumpmachine)" in x86_64-*) CFI=-fcf-protection;; aarch64-*) CFI="-mbranch-protection=standard -ffp-contract=off";; *) CFI="";; esac
HARD="-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection $CFI -ffile-prefix-map=$E/= -Wl,-z,relro -Wl,-z,now -s -Wl,--version-script=clap/exports.map"
node tools/extract.js "$R"; python3 tools/gen_geo.py gen;
if [ "${B15PANEL:-0}" = 1 ]; then python3 tools/b15_panel.py "$R" >/dev/null; fi   # Frontplatte AmpFett nur auf Wunsch neu zeichnen (Pillow); sonst wie eingecheckt, damit Linux und Mac dasselbe Bild haben
if [ "${SVTPANEL:-0}" = 1 ]; then python3 tools/svt_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte AmpFett SVT-CL (Bild, Geometrie, Seitensymbole)
if [ "${WEQPANEL:-0}" = 1 ]; then python3 tools/weq_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Wien-EQ
if [ "${U76PANEL:-0}" = 1 ]; then python3 tools/u76_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte AmpFett 76
if [ "${KAIPANEL:-0}" = 1 ]; then python3 tools/kai_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Kaiserin Reverb
if [ "${BLECHPANEL:-0}" = 1 ]; then python3 tools/blech_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Blech 140
if [ "${WISENTPANEL:-0}" = 1 ]; then python3 tools/wisent_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Wisent Echoreck
if [ "${SLOPANEL:-0}" = 1 ]; then python3 tools/slo_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Loldano SLO-100
if [ "${VRPANEL:-0}" = 1 ]; then python3 tools/viereck_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Viereck 34
if [ "${CTPANEL:-0}" = 1 ]; then python3 tools/cultec_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Cultec EQ-1A
if [ "${SV3PANEL:-0}" = 1 ]; then python3 tools/svt3_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte AmpFett SVT-3PRO
if [ "${FEPANEL:-0}" = 1 ]; then python3 tools/fakeei_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte FakeEi MFC42
if [ "${ETPANEL:-0}" = 1 ]; then python3 tools/etlusch_panel.py "$R" >/dev/null; fi   # ebenso die Frontplatte Etlusch
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/plugin.cpp -o build/Laney_AOR50.clap $($PKGC --cflags --libs cairo x11)
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/yplugin.cpp -o build/Lametta_B100II.clap $($PKGC --cflags --libs cairo x11)
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/b15plugin.cpp -o build/AmpFett_B15NF.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/gkplugin.cpp -o build/GK_800RB.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/g100plugin.cpp -o build/Lametta_G100.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/b3plugin.cpp -o build/Lametta_B100III.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/svtplugin.cpp -o build/AmpFett_SVTCL.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/weqplugin.cpp -o build/Wien_EQ.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/u76plugin.cpp -o build/AmpFett_76.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/sloplugin.cpp -o build/Loldano_SLO100.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/kaiplugin.cpp -o build/Kaiserin_Reverb.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/blechplugin.cpp -o build/Blech_140.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/wisentplugin.cpp -o build/Wisent_Echoreck.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/viereckplugin.cpp -o build/Viereck_34.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/cultecplugin.cpp -o build/Cultec_EQ1A.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/svt3plugin.cpp -o build/AmpFett_SVT3PRO.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/fakeeiplugin.cpp -o build/FakeEi_MFC42.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/etluschplugin.cpp -o build/Etlusch.clap $($PKGC --cflags --libs cairo x11) -lpthread
$CXX -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -fmacro-prefix-map=third_party/= $HARD \
    -Isrc -Igen -Ithird_party clap/mothersplugin.cpp -o build/Mothers_Drummer.clap $($PKGC --cflags --libs cairo x11) -lpthread
# wie dh_strip: Abschnitte .comment (Übersetzer-Kennung) und .note entfernen (Lintian: binary-has-unneeded-section)
while IFS='|' read -r NAME REST; do case "$NAME" in ''|'#'*) continue;; esac
  "${STRIP:-strip}" --remove-section=.comment --remove-section=.note "build/$NAME.clap"; done < "$R/scripts/plugins.txt"
echo "CLAP: build/Laney_AOR50.clap, build/Lametta_B100II.clap, build/AmpFett_B15NF.clap, build/GK_800RB.clap, build/Lametta_G100.clap, build/Lametta_B100III.clap, build/AmpFett_SVTCL.clap, build/Wien_EQ.clap, build/AmpFett_76.clap, build/Loldano_SLO100.clap, build/Kaiserin_Reverb.clap, build/Blech_140.clap, build/Wisent_Echoreck.clap, build/Viereck_34.clap, build/Cultec_EQ1A.clap, build/AmpFett_SVT3PRO.clap, build/FakeEi_MFC42.clap, build/Etlusch.clap, build/Mothers_Drummer.clap"
if [ "${VST3:-0}" = 1 ]; then
  cmake -S vst3 -B build/vst3 -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build build/vst3 >/dev/null
  if [ "$(uname -s)" = Linux ]; then
    # moduleinfo.json (ab 2026-11-27): Name, Version und Klassen des Moduls in Contents/Resources, so wie es das VST3-SDK für Linux vorsieht;
    # erzeugt vom moduleinfotool des SDK (engine/tools/vst3tools.sh), das das fertige Plugin lädt und abfragt. Im Kreuzbau startet TS_RUN es (qemu).
    bash tools/vst3tools.sh build/vst3/cpm/vst3sdk build/vst3tools >/dev/null
    eval "$(bash "$R/scripts/versions.sh")"
    while IFS='|' read -r NAME VV REST; do case "$NAME" in ''|'#'*) continue;; esac
      b="$E/build/vst3/$NAME.vst3"; mkdir -p "$b/Contents/Resources"
      ${TS_RUN:-} build/vst3tools/bin/Release/moduleinfotool -create -version "${!VV}" -path "$b" -output "$b/Contents/Resources/moduleinfo.json"
      grep -q '"Version": "'"${!VV}"'"' "$b/Contents/Resources/moduleinfo.json" || { echo "moduleinfo.json von $NAME unvollständig" >&2; exit 1; }
    done < "$R/scripts/plugins.txt"
  fi
  echo "VST3: build/vst3/Laney_AOR50.vst3, build/vst3/Lametta_B100II.vst3, build/vst3/AmpFett_B15NF.vst3, build/vst3/GK_800RB.vst3, build/vst3/Lametta_G100.vst3, build/vst3/Lametta_B100III.vst3, build/vst3/AmpFett_SVTCL.vst3, build/vst3/Wien_EQ.vst3, build/vst3/AmpFett_76.vst3, build/vst3/Loldano_SLO100.vst3, build/vst3/Kaiserin_Reverb.vst3, build/vst3/Blech_140.vst3, build/vst3/Wisent_Echoreck.vst3, build/vst3/Viereck_34.vst3, build/vst3/Cultec_EQ1A.vst3, build/vst3/AmpFett_SVT3PRO.vst3, build/vst3/FakeEi_MFC42.vst3, build/vst3/Etlusch.vst3, build/vst3/Mothers_Drummer.vst3"
fi
if [ "${ONLY_PLUGINS:-0}" = 1 ]; then echo "nur Plugins (ONLY_PLUGINS=1): WebAssembly und Testwerkzeuge übersprungen"; exit 0; fi
if [ -x "$WASI/bin/clang++" ]; then
  W="$WASI/bin/clang++ -O3 -std=c++17 -fno-exceptions -fno-rtti --target=wasm32-wasi -mexec-model=reactor -Wl,--export-memory -Wl,--strip-all -Isrc -Igen"
  $W -Wl,--export=aor_buffer -Wl,--export=aor_parts_buffer -Wl,--export=aor_target_buffer -Wl,--export=aor_peaks_buffer -Wl,--export=aor_parts_count \
     -Wl,--export=aor_init -Wl,--export=aor_set_target -Wl,--export=aor_process -Wl,--export=aor_take_peaks -Wl,--export=aor_ss_buffer -Wl,--export=aor_small_signal -Wl,--export=aor_latency -Wl,--initial-memory=16777216 wasm/wasm_api.cpp -o build/laney-core.wasm
  $W -Wl,--export=y_buffer -Wl,--export=y_parts_buffer -Wl,--export=y_target_buffer -Wl,--export=y_parts_count -Wl,--export=y_init \
     -Wl,--export=y_set_target -Wl,--export=y_process -Wl,--export=y_take_peak -Wl,--initial-memory=8388608 wasm/yamaha_wasm.cpp -o build/b100ii-core.wasm
  $W -Wl,--export=bf_buffer -Wl,--export=bf_target_buffer -Wl,--export=bf_peaks_buffer -Wl,--export=bf_freq_buffer -Wl,--export=bf_resp_buffer -Wl,--export=bf_init \
     -Wl,--export=bf_latency -Wl,--export=bf_set_target -Wl,--export=bf_process -Wl,--export=bf_take_peaks -Wl,--export=bf_plot_init -Wl,--export=bf_plot -Wl,--initial-memory=16777216 wasm/b15_wasm.cpp -o build/b15nf-core.wasm
  $W -Wl,--export=gk_buffer -Wl,--export=gk_target_buffer -Wl,--export=gk_peaks_buffer -Wl,--export=gk_freq_buffer -Wl,--export=gk_resp_buffer -Wl,--export=gk_init \
     -Wl,--export=gk_latency -Wl,--export=gk_set_target -Wl,--export=gk_process -Wl,--export=gk_take_peaks -Wl,--export=gk_plot_init -Wl,--export=gk_plot -Wl,--initial-memory=16777216 wasm/gk_wasm.cpp -o build/gk800rb-core.wasm
  $W -Wl,--export=g100_buffer -Wl,--export=g100_target_buffer -Wl,--export=g100_peaks_buffer -Wl,--export=g100_freq_buffer -Wl,--export=g100_resp_buffer -Wl,--export=g100_init \
     -Wl,--export=g100_latency -Wl,--export=g100_set_target -Wl,--export=g100_process -Wl,--export=g100_take_peaks -Wl,--export=g100_plot_init -Wl,--export=g100_plot -Wl,--initial-memory=16777216 wasm/g100_wasm.cpp -o build/g100-core.wasm
  $W -Wl,--export=b3_buffer -Wl,--export=b3_target_buffer -Wl,--export=b3_peaks_buffer -Wl,--export=b3_freq_buffer -Wl,--export=b3_resp_buffer -Wl,--export=b3_init \
     -Wl,--export=b3_latency -Wl,--export=b3_set_target -Wl,--export=b3_process -Wl,--export=b3_take_peaks -Wl,--export=b3_plot_init -Wl,--export=b3_plot -Wl,--initial-memory=16777216 wasm/b3_wasm.cpp -o build/b100iii-core.wasm
  $W -Wl,--export=sv_buffer -Wl,--export=sv_target_buffer -Wl,--export=sv_peaks_buffer -Wl,--export=sv_freq_buffer -Wl,--export=sv_resp_buffer -Wl,--export=sv_init \
     -Wl,--export=sv_latency -Wl,--export=sv_set_target -Wl,--export=sv_process -Wl,--export=sv_take_peaks -Wl,--export=sv_plot_init -Wl,--export=sv_plot -Wl,--initial-memory=16777216 wasm/svt_wasm.cpp -o build/svtcl-core.wasm
  $W -Wl,--export=weq_buffer -Wl,--export=weq_target_buffer -Wl,--export=weq_freq_buffer -Wl,--export=weq_resp_buffer -Wl,--export=weq_init \
     -Wl,--export=weq_latency -Wl,--export=weq_process -Wl,--export=weq_plot -Wl,--initial-memory=4194304 wasm/weq_wasm.cpp -o build/wieneq-core.wasm
  $W -Wl,--export=u7_buffer -Wl,--export=u7_target_buffer -Wl,--export=u7_peaks_buffer -Wl,--export=u7_level_buffer -Wl,--export=u7_resp_buffer -Wl,--export=u7_init \
     -Wl,--export=u7_latency -Wl,--export=u7_set_target -Wl,--export=u7_process -Wl,--export=u7_take_peaks -Wl,--export=u7_plot_init -Wl,--export=u7_plot -Wl,--initial-memory=16777216 wasm/u76_wasm.cpp -o build/ampfett76-core.wasm
  $W -Wl,--export=lo_buffer -Wl,--export=lo_target_buffer -Wl,--export=lo_peaks_buffer -Wl,--export=lo_freq_buffer -Wl,--export=lo_resp_buffer -Wl,--export=lo_init \
     -Wl,--export=lo_latency -Wl,--export=lo_set_target -Wl,--export=lo_process -Wl,--export=lo_take_peaks -Wl,--export=lo_plot_init -Wl,--export=lo_plot -Wl,--initial-memory=16777216 wasm/slo_wasm.cpp -o build/loldano-core.wasm
  $W -Wl,--export=kai_in_buffer -Wl,--export=kai_l_buffer -Wl,--export=kai_r_buffer -Wl,--export=kai_target_buffer -Wl,--export=kai_freq_buffer -Wl,--export=kai_resp_buffer \
     -Wl,--export=kai_text_buffer -Wl,--export=kai_init -Wl,--export=kai_reset -Wl,--export=kai_process -Wl,--export=kai_plot -Wl,--export=kai_describe -Wl,--initial-memory=33554432 wasm/kai_wasm.cpp -o build/kaiserin-core.wasm
  $W -Wl,--export=blech_in_buffer -Wl,--export=blech_l_buffer -Wl,--export=blech_r_buffer -Wl,--export=blech_target_buffer -Wl,--export=blech_init -Wl,--export=blech_reset -Wl,--export=blech_process -Wl,--export=blech_ir_len -Wl,--export=blech_offer_l -Wl,--export=blech_offer_r -Wl,--export=blech_offer -Wl,--export=blech_shown -Wl,--export=blech_changing -Wl,--export=blech_set_internal -Wl,--export=blech_fsi -Wl,--export=blech_job_init -Wl,--export=blech_job_run -Wl,--export=blech_job_len -Wl,--export=blech_job_l -Wl,--export=blech_job_r -Wl,--export=blech_t60 \
     -Wl,--initial-memory=16777216 wasm/blech_wasm.cpp -o build/blech-core.wasm
  $W -Wl,--export=ws_buffer -Wl,--export=ws_target_buffer -Wl,--export=ws_freq_buffer -Wl,--export=ws_resp_buffer -Wl,--export=ws_pattern_buffer -Wl,--export=ws_init -Wl,--export=ws_reset \
     -Wl,--export=ws_latency -Wl,--export=ws_process -Wl,--export=ws_eye -Wl,--export=ws_tau1 -Wl,--export=ws_plot -Wl,--export=ws_pattern -Wl,--export=ws_pattern_t -Wl,--export=ws_head_s -Wl,--export=ws_loop -Wl,--initial-memory=16777216 wasm/wisent_wasm.cpp -o build/wisent-core.wasm
  $W -Wl,--export=vr_buffer -Wl,--export=vr_target_buffer -Wl,--export=vr_freq_buffer -Wl,--export=vr_resp_buffer -Wl,--export=vr_peaks_buffer -Wl,--export=vr_init \
     -Wl,--export=vr_set_target -Wl,--export=vr_process -Wl,--export=vr_take_peaks -Wl,--export=vr_plot -Wl,--initial-memory=4194304 wasm/viereck_wasm.cpp -o build/viereck-core.wasm
  $W -Wl,--export=ct_buffer -Wl,--export=ct_target_buffer -Wl,--export=ct_freq_buffer -Wl,--export=ct_resp_buffer -Wl,--export=ct_peaks_buffer -Wl,--export=ct_init -Wl,--export=ct_latency \
     -Wl,--export=ct_set_target -Wl,--export=ct_reset -Wl,--export=ct_process -Wl,--export=ct_take_peaks -Wl,--export=ct_plot -Wl,--initial-memory=8388608 wasm/cultec_wasm.cpp -o build/cultec-core.wasm
  $W -Wl,--export=s3_buffer -Wl,--export=s3_target_buffer -Wl,--export=s3_peaks_buffer -Wl,--export=s3_freq_buffer -Wl,--export=s3_resp_buffer -Wl,--export=s3_init \
     -Wl,--export=s3_latency -Wl,--export=s3_set_target -Wl,--export=s3_process -Wl,--export=s3_take_peaks -Wl,--export=s3_plot_init -Wl,--export=s3_plot -Wl,--initial-memory=16777216 wasm/svt3_wasm.cpp -o build/svt3pro-core.wasm
  $W -Wl,--export=fe_buffer_l -Wl,--export=fe_buffer_r -Wl,--export=fe_target_buffer -Wl,--export=fe_peaks_buffer -Wl,--export=fe_live_buffer -Wl,--export=fe_freq_buffer -Wl,--export=fe_resp_buffer \
     -Wl,--export=fe_defaults -Wl,--export=fe_init -Wl,--export=fe_latency -Wl,--export=fe_set_target -Wl,--export=fe_reset -Wl,--export=fe_process -Wl,--export=fe_take_peaks -Wl,--export=fe_plot -Wl,--export=fe_osc -Wl,--initial-memory=8388608 wasm/fakeei_wasm.cpp -o build/fakeei-core.wasm
  $W -Wl,--export=et_buffer_l -Wl,--export=et_buffer_r -Wl,--export=et_target_buffer -Wl,--export=et_peaks_buffer -Wl,--export=et_live_buffer -Wl,--export=et_freq_buffer -Wl,--export=et_resp_buffer \
     -Wl,--export=et_defaults -Wl,--export=et_init -Wl,--export=et_latency -Wl,--export=et_set_target -Wl,--export=et_reset -Wl,--export=et_process -Wl,--export=et_idle -Wl,--export=et_lfo_hz -Wl,--export=et_take_peaks -Wl,--export=et_plot -Wl,--initial-memory=8388608 wasm/etlusch_wasm.cpp -o build/etlusch-core.wasm
  $W -Wl,--export=md_buffer -Wl,--export=md_target_buffer -Wl,--export=md_live_buffer -Wl,--export=md_info_buffer -Wl,--export=md_text_buffer -Wl,--export=md_count -Wl,--export=md_defaults -Wl,--export=md_param \
     -Wl,--export=md_meaning -Wl,--export=md_init -Wl,--export=md_latency -Wl,--export=md_set_target -Wl,--export=md_press -Wl,--export=md_process -Wl,--export=md_take_live -Wl,--initial-memory=4194304 wasm/mothers_wasm.cpp -o build/mothers-core.wasm
  echo "WebAssembly: build/laney-core.wasm, build/b100ii-core.wasm, build/b15nf-core.wasm, build/gk800rb-core.wasm, build/g100-core.wasm, build/b100iii-core.wasm, build/svtcl-core.wasm, build/wieneq-core.wasm, build/ampfett76-core.wasm, build/loldano-core.wasm, build/kaiserin-core.wasm, build/blech-core.wasm, build/wisent-core.wasm, build/viereck-core.wasm, build/cultec-core.wasm, build/svt3pro-core.wasm, build/fakeei-core.wasm, build/etlusch-core.wasm, build/mothers-core.wasm"
else echo "wasi-sdk nicht gefunden ($WASI): WebAssembly übersprungen"; fi
g++ -O3 -std=c++17 -Isrc -Igen tests/harness.cpp -o build/harness
g++ -O2 -std=c++17 -Ithird_party tests/hosttest.cpp -ldl -o build/hosttest
g++ -O2 -std=c++17 -Ithird_party tests/plugtest.cpp -ldl -o build/plugtest
g++ -O2 -std=c++17 -Ithird_party tests/rtcheck.cpp -ldl -lpthread -o build/rtcheck
g++ -O2 -std=c++17 -Ithird_party tests/swprobe.cpp -ldl -o build/swprobe; g++ -O2 -std=c++17 -Ithird_party tests/swrand.cpp -ldl -o build/swrand
g++ -O2 -std=c++17 -Ithird_party tests/defaults.cpp -ldl -o build/defaults
g++ -O2 -std=c++17 -Ithird_party tests/paramtext.cpp -ldl -o build/paramtext   # Wert ↔ Text aller Parameter (ab 2026-11-27)
g++ -O2 -std=c++17 -Ithird_party tests/fakeeiplugtest.cpp -ldl -o build/fakeeiplugtest   # Plugin-Hülle der FakeEi MFC42 (ab 1.6)
g++ -O2 -std=c++17 -Ithird_party tests/guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/guitest
g++ -O2 -std=c++17 -Ithird_party tests/yguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/yguitest
g++ -O2 -std=c++17 -Ithird_party tests/b15guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/b15guitest
g++ -O2 -std=c++17 -Ithird_party tests/gkguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/gkguitest
g++ -O2 -std=c++17 -Ithird_party tests/g100guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/g100guitest
g++ -O2 -std=c++17 -Ithird_party tests/b3guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/b3guitest
g++ -O2 -std=c++17 -Ithird_party tests/svtguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/svtguitest
g++ -O2 -std=c++17 -Ithird_party tests/weqguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/weqguitest
g++ -O2 -std=c++17 -Ithird_party tests/u76guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/u76guitest
g++ -O2 -std=c++17 -Ithird_party tests/sloguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/sloguitest
g++ -O2 -std=c++17 -Ithird_party tests/kaiguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/kaiguitest
g++ -O2 -std=c++17 -Ithird_party tests/blechguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/blechguitest
g++ -O2 -std=c++17 -Ithird_party tests/wisentguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/wisentguitest
g++ -O2 -std=c++17 -Ithird_party tests/viereckguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/viereckguitest
g++ -O2 -std=c++17 -Ithird_party tests/cultecguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/cultecguitest
g++ -O2 -std=c++17 -Ithird_party tests/svt3guitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/svt3guitest
g++ -O2 -std=c++17 -Ithird_party tests/fakeeiguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/fakeeiguitest
g++ -O2 -std=c++17 -Ithird_party tests/etluschguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/etluschguitest
g++ -O3 -std=c++17 -Isrc -Igen tests/b15test.cpp -o build/b15test; g++ -O3 -std=c++17 -Isrc -Igen tests/b15amp.cpp -o build/b15amp; g++ -O3 -std=c++17 -Isrc -Igen tests/b15pre.cpp -o build/b15pre
g++ -O3 -std=c++17 -Isrc -Igen tests/gktest.cpp -o build/gktest
g++ -O3 -std=c++17 -Isrc -Igen tests/g100test.cpp -o build/g100test
g++ -O3 -std=c++17 -Isrc -Igen tests/b3test.cpp -o build/b3test
g++ -O3 -std=c++17 -Isrc tests/svttest.cpp -o build/svttest; g++ -O3 -std=c++17 -Isrc tests/svtpre.cpp -o build/svtpre
g++ -O3 -std=c++17 -Isrc tests/weqtest.cpp -o build/weqtest
g++ -O3 -std=c++17 -Isrc -Igen tests/u76test.cpp -o build/u76test -lpthread
g++ -O3 -std=c++17 -Isrc -Igen tests/slotest.cpp -o build/slotest -lpthread; g++ -O3 -std=c++17 -Isrc -Igen tests/slopre.cpp -o build/slopre; g++ -O3 -std=c++17 -Isrc -Igen tests/slothd.cpp -o build/slothd; g++ -O3 -std=c++17 -Isrc -Igen tests/slobassck.cpp -o build/slobassck; g++ -O3 -std=c++17 -pthread -Isrc -Igen tests/ecc83ds.cpp -o build/ecc83ds
g++ -O3 -std=c++17 -Isrc tests/kaitest.cpp -o build/kaitest
g++ -O3 -std=c++17 -Isrc tests/blechtest.cpp -o build/blechtest
g++ -O2 -std=c++17 -Ithird_party tests/blechcache.cpp -ldl -o build/blechcache   # Zwischenspeicher der ersten Impulsantwort (Blech ab 1.9)
g++ -O3 -std=c++17 -Isrc tests/wisenttest.cpp -o build/wisenttest
g++ -O3 -std=c++17 -Isrc tests/viereck_test.cpp -o build/viereck_test
g++ -O3 -std=c++17 -Isrc tests/cultec_test.cpp -o build/cultec_test
g++ -O3 -std=c++17 -Isrc tests/svt3test.cpp -o build/svt3test; g++ -O3 -std=c++17 -Isrc tests/svt3pwr.cpp -o build/svt3pwr; g++ -O3 -std=c++17 -Isrc tests/svt3amp.cpp -o build/svt3amp
g++ -O3 -std=c++17 -Isrc tests/mfc42test.cpp -o build/mfc42test
g++ -O3 -std=c++17 -Isrc tests/etluschtest.cpp -o build/etluschtest
g++ -O3 -std=c++17 -Isrc tests/dfamtest.cpp -o build/dfamtest
g++ -O2 -std=c++17 -Ithird_party -Isrc tests/motherstest.cpp -ldl -o build/motherstest
g++ -O2 -std=c++17 -Ithird_party -Isrc tests/mothersguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o build/mothersguitest
g++ -O1 -g -std=c++17 -Ithird_party tests/clapstress.cpp -ldl -lpthread $(pkg-config --cflags --libs x11) -o build/clapstress
g++ -O1 -g -fsanitize=address -std=c++17 -Isrc -Igen tests/switchtest.cpp -o build/switchtest
echo "Testwerkzeuge: build/harness, build/hosttest, build/plugtest, build/paramtext, build/fakeeiplugtest, build/rtcheck, build/swprobe, build/swrand, build/defaults, build/guitest, build/yguitest, build/b15guitest, build/gkguitest, build/g100guitest, build/b3guitest, build/svtguitest, build/weqguitest, build/u76guitest, build/b15test, build/b15amp, build/b15pre, build/svtpre, build/slopre, build/gktest, build/g100test, build/b3test, build/svttest, build/weqtest, build/u76test, build/clapstress, build/switchtest, build/kaiguitest, build/blechguitest, build/wisentguitest, build/viereckguitest, build/cultecguitest, build/kaitest, build/blechtest, build/blechcache, build/wisenttest, build/viereck_test, build/cultec_test, build/svt3guitest, build/svt3test, build/svt3pwr, build/svt3amp, build/fakeeiguitest, build/mfc42test, build/etluschguitest, build/etluschtest, build/dfamtest, build/motherstest, build/mothersguitest"
