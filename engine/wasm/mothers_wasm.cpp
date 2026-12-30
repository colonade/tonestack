// C-Schnittstelle des Mothers-Drummer-Kerns (dfam_core.hpp, mothers_params.hpp) für WebAssembly: Klangerzeuger (mono), Parameter wie im Plugin,
// Taster als Ereignisse, Anzeige (Schritt, Lauf, Hüllkurven), Bereiche und Bedeutung der Parameter für die Seite (eine Quelle für Plugin und Web).
#include "mothers_params.hpp"
using namespace mothers;
static dfam::Core *C = nullptr; static float buf[8192]; static double tgtK[64], liveK[8], infoK[4], outG = 1; static char textK[96];
// tgtK[0 … P_COUNT−1]: Parameterwerte wie im Plugin. Ohne Host: CLOCK immer der eigene Taktgeber; EXT AUDIO vom Audioeingang gibt es auf der Seite nicht
static dfam::Setting fromT() { dfam::Setting s = settingOf([](int i) { return tgtK[i]; }); s.hostClock = false; if (s.patch[dfam::I_EXT_AUDIO] == dfam::SRC_EXT) s.patch[dfam::I_EXT_AUDIO] = dfam::SRC_NONE; return s; }
static void gainT() { const double d = tgtK[P_OUT]; outG = std::pow(10.0, (std::isfinite(d) ? std::max(-24.0, std::min(24.0, d)) : 0) / 20); }
// RUN/STOP wie im Plugin: der Parameter setzt den Lauf, solange die Buchse RUN/STOP frei ist
static void runSync() { const bool want = tgtK[P_RUN] >= 0.5; if (!C->patched(dfam::I_RUN_STOP) && want != C->run) C->press(want ? dfam::B_START : dfam::B_STOP); }
extern "C" {
float *md_buffer() { return buf; } double *md_target_buffer() { return tgtK; } double *md_live_buffer() { return liveK; } double *md_info_buffer() { return infoK; } char *md_text_buffer() { return textK; }
int md_count() { return P_COUNT; }
void md_defaults() { for (int i = 0; i < P_COUNT; i++) tgtK[i] = PD[i].def; }
// Bereich des Parameters i → infoK: kleinster, größter Wert, Grundstellung, Art (0 Zahl, 1 Wahl mit Namen, 2 Poti 0 … 10, 3 beidseitig)
void md_param(int i) { if (i < 0 || i >= P_COUNT) { for (double &x : infoK) x = 0; return; } infoK[0] = PD[i].lo; infoK[1] = PD[i].hi; infoK[2] = PD[i].def; infoK[3] = PD[i].names ? 1 : PD[i].kind; }
// Bedeutung der Stellung v des Parameters i (Hz, s, Schritte je Sekunde) als Text in textK (leer, wenn es keine gibt)
void md_meaning(int i, double v) { textK[0] = 0; if (i >= 0 && i < P_COUNT && std::isfinite(v)) meaning(i, v, textK, sizeof textK); }
static double okFs(double fs) { return std::isfinite(fs) && fs >= 8000 && fs <= 384000 ? fs : 48000; }
void md_init(double fs) { delete C; C = new dfam::Core(); C->init(okFs(fs), fromT()); gainT(); }
int md_latency() { return dfam::LAT; }
void md_set_target() { if (C) { C->set(fromT()); gainT(); } }
void md_press(int b) { if (C) C->press(b & (dfam::B_TRIGGER | dfam::B_ADVANCE)); }
// n Abtastwerte nach buf (Vollaussteuerung 1,0)
void md_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (!C) { for (int i = 0; i < n; i++) buf[i] = 0; return; } runSync(); C->process(nullptr, buf, n);
  for (int i = 0; i < n; i++) { const double y = buf[i] * outG; buf[i] = std::isfinite(y) ? (float)y : 0.f; } }
// liveK: 0 Schritt (0 … 7), 1 Lauf, 2 Zahl der Trigger, 3 … 5 Hüllkurven VCO, VCF, VCA (V)
void md_take_live() { if (!C) { for (double &x : liveK) x = 0; return; } liveK[0] = C->step; liveK[1] = C->run ? 1 : 0; liveK[2] = (double)C->trigCount; liveK[3] = C->gVco.e; liveK[4] = C->gVcf.e; liveK[5] = C->gVca.e; }
}
