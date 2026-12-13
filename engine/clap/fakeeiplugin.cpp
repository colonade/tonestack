// FakeEi MFC42: Filtermodul nach dem Schaltplan des Akai MFC42 (vier Zustandsvariablen-Zellen mit SSM2164, Mono- und Stereokanal, Groove-Modulator,
// Phaser mit NJM13700, Distortion, Ausgangs-EQ) als CLAP-Plugin (Linux, Windows; auf dem Mac über clap-wrapper als VST3/Audio Unit).
// Rechenkern engine/src/mfc42_core.hpp, Unterlagen docs/mfc42/SCHALTPLAN.md. Die Kennlinien der Firmware (Regler → Steuerspannung, LFO, Hüllkurve, Phaser-LFO)
// sind geschätzt. Abweichungen vom Gerät: MIDI-Clock → Tempo des Hosts (Songposition), MIDI-Note → Parameter „Trigger“ (automatisierbar).
// Eingänge: Stereo-Eingang → Stereokanal, (L+R)/2 → Monokanal, wahlweise beide (Parameter „Input routing“). Modell: LEVEL (0 dBFS = x dBu), OUTPUT.
#include "clap-1.2.2/include/clap/clap.h"
#define TS_VERSION "1.6"   // Plugin-Version: Deskriptor, Oberfläche, Paketnamen
#include "fakeei_params.hpp"
#include "platform.hpp"
#include "numtext.hpp"
#include "ports.hpp"
#ifndef TS_NO_GUI
#include "fakeeigui.hpp"
#else
namespace fegui { struct Gui; }
#endif
#include <chrono>
#include <cstdio>
#include <cctype>
#include <cstring>
#include <memory>
#include <mutex>
#include <atomic>
#include <string>
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
#include "x11safe.hpp"
#endif
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
#define TSX_GUARD tsx::Guard xg_
#else
#define TSX_GUARD (void)0
#endif
using namespace fakeei;

struct Plugin {
  PortCfg ports;
  clap_plugin_t plug; const clap_host_t *host; double fs = 48000; mfc::Unit unit; std::atomic<double> val[P_COUNT]; std::atomic<bool> dirty{true}, fresh{true}, active{false}, trigPulse{false};
  std::atomic<double> load{0}; std::vector<float> m1, m2; double outg = 1, outCur = -1; long quiet = 0; std::atomic<bool> sleeping{false}; mfc::Setting set;
  // Schlafen (ab 1.6): Spitzen je 0,25 s vor OUTPUT; ein gleichbleibendes Grundrauschen des Modells (Distortion, LEVEL 0 dBu) gilt als still
  double winPk = 0, wins[4] = {}; long winN = 0; int nWin = 0;
  // Bypass (ab 1.6): Eingang um die Laufzeit verzögert (Ring), Umblendung 0 … 1 über 5 ms
  float dly[2][mfc::Unit::LAT] = {}; int dlyPos = 0; double byp = 0; std::vector<float> d1, d2;
  // Aussteuerung: 0 Eingang, Filterzellen und Summen, 1 Ausgang (Anteil der Grenze), 2 Phaser (ab 1.5)
  std::atomic<double> pk[3]; double pkHold[3] = {0, 0, 0};
  std::atomic<double> liveTempo{120}, liveMod{0}, livePhase{0}, liveHz{2}, liveT{0}; std::atomic<uint32_t> blocks{0}; uint32_t guiBlocks = 0; double guiSeen = 0;   // gerechnete Blöcke (läuft der Audio-Teil?)
  fegui::Gui *gui = nullptr; Display *dpy = nullptr; clap_id timerId = CLAP_INVALID_ID; std::recursive_mutex gm; struct GuiEv { int id; double v; int kind; };
  // Ereignisse der Oberfläche an den Host (ab 1.6 ohne Sperre: ein Schreiber, die Oberfläche im Hauptfaden; ein Leser, flush oder process, die der Host
  // nie gleichzeitig aufruft; vorher std::mutex und std::deque im Audio-Faden). Voll (Host leert nicht): das Ereignis entfällt, der Wert gilt trotzdem
  struct GuiQ { static constexpr uint32_t N = 1024; GuiEv e[N]; std::atomic<uint32_t> w{0}, r{0};
    bool push(const GuiEv &x) { const uint32_t wi = w.load(std::memory_order_relaxed); if (wi - r.load(std::memory_order_acquire) >= N) return false; e[wi % N] = x; w.store(wi + 1, std::memory_order_release); return true; }
    bool pop(GuiEv &x) { const uint32_t ri = r.load(std::memory_order_relaxed); if (ri == w.load(std::memory_order_acquire)) return false; x = e[ri % N]; r.store(ri + 1, std::memory_order_release); return true; } };
  GuiQ guiQ; int gestId = -1; double guiW = 1400, guiH = 0;
#ifdef _WIN32
  double guiScale = 1;   // Windows: Anzeigeskalierung des Hosts (set_scale); Fenstergrößen sind dort Gerätepixel
#endif
  std::string diagMode, diagTxt; int diagCnt = 0;
  mfc::Setting target() const { return settingOf([this](int i) { return val[i].load(); }); }
};
static Plugin *P(const clap_plugin_t *p) { return (Plugin*)p->plugin_data; }

// ---- Parameter ----
static uint32_t par_count(const clap_plugin_t *) { return P_COUNT; }
static bool par_info(const clap_plugin_t *, uint32_t i, clap_param_info_t *info) {
  if (i >= P_COUNT) return false; const PDef &d = PD[i]; std::memset(info, 0, sizeof *info); info->id = i;
  info->flags = CLAP_PARAM_IS_AUTOMATABLE | (d.names ? CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_ENUM : 0) | (i == P_TEMPO ? CLAP_PARAM_IS_STEPPED : 0) | (i == P_BYPASS ? CLAP_PARAM_IS_BYPASS : 0);
  info->min_value = d.lo; info->max_value = d.hi; info->default_value = d.def; std::snprintf(info->name, sizeof info->name, "%s", d.name); std::snprintf(info->module, sizeof info->module, "%s", "FakeEi MFC42"); return true; }
static bool par_value(const clap_plugin_t *p, clap_id id, double *out) { if (id >= P_COUNT) return false; *out = P(p)->val[id]; return true; }
// Texte: Firmware-Regler 0 … 127 (stufenlos ab 1.4, eine Nachkommastelle), dahinter die geschätzte Bedeutung (aus dem gezeigten, gerundeten Wert)
static bool par_v2t(const clap_plugin_t *, clap_id id, double v, char *buf, uint32_t n) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id]; mfc::Law law; law.p = mfc::Parts(); law.fw = mfc::Fw();
  if (d.names) { int k = (int)std::lround(v); if (k < 0) k = 0; if (k >= d.nn) k = d.nn - 1; std::snprintf(buf, n, "%s", d.names[k]); return true; }
  if (d.kind == 1) { const double r = tsnum::rnd(v, 1), x = r / 127; char ns[24], dd[24]; std::snprintf(ns, sizeof ns, r == std::round(r) ? "%.0f" : "%.1f", r); std::snprintf(dd, sizeof dd, r == std::round(r) ? "%+.0f" : "%+.1f", r - 64);
    switch (id) {
      case P_MCUT: case P_SCUT: { double f = law.fOf(x); std::snprintf(buf, n, f >= 1000 ? "%s (%.1f kHz)" : "%s (%.0f Hz)", ns, f >= 1000 ? f / 1000 : f); break; }
      case P_PAN: if (r == 64) std::snprintf(buf, n, "64 (center)"); else std::snprintf(buf, n, "%s (%s)", ns, r < 64 ? "left" : "right"); break;
      case P_DEPTH: std::snprintf(buf, n, "%s (%s)", ns, dd); break;
      case P_LRPH: std::snprintf(buf, n, "%s (%.0f deg)", ns, r * 180 / 127); break;
      case P_RATE: { double h = law.fw.rate_lo * std::pow(law.fw.rate_hi / law.fw.rate_lo, x); std::snprintf(buf, n, "%s (%.2f Hz)", ns, h); break; }
      case P_ATT: case P_DEC: case P_REL: { double t = law.tOf(x); std::snprintf(buf, n, t < 1 ? "%s (%.0f ms)" : "%s (%.2f s)", ns, t < 1 ? t * 1000 : t); break; }
      case P_PHSPD: { double h = law.fw.ph_lo * std::pow(law.fw.ph_hi / law.fw.ph_lo, x); std::snprintf(buf, n, "%s (%.2f Hz)", ns, h); break; }
      case P_DISOUT: case P_MLEV: case P_SLEV: { const double g = law.gain(law.cvLev(x * x)); if (g < 1e-3) std::snprintf(buf, n, "%s (off)", ns); else std::snprintf(buf, n, "%s (%.1f dB)", ns, 20 * std::log10(g)); break; }
      default: std::snprintf(buf, n, "%s", ns); }
    return true; }
  if (d.kind == 2) { std::snprintf(buf, n, "%.2f", tsnum::rnd(v, 2)); return true; }
  if (id == P_OUT) std::snprintf(buf, n, "%+.1f dB", tsnum::rnd(v, 1));
  else if (id == P_LEVEL) { double r = tsnum::rnd(v, 1); std::snprintf(buf, n, "%+.1f dBu (%.2f V peak)", r, vinOf(r)); }
  else if (id == P_TEMPO) std::snprintf(buf, n, "%.0f BPM", tsnum::rnd(v, 0));
  else std::snprintf(buf, n, "%.2f", tsnum::rnd(v, 2));
  return true; }
static bool par_t2v(const clap_plugin_t *, clap_id id, const char *txt, double *out) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id];
  // Namen: zuerst genau gleich, sonst der längste Name, mit dem der Text beginnt („1/16“ vor „1/1“), sonst einer, der mit dem Text beginnt („2/1“ → „2/1 (breve)“)
  if (d.names) { for (int k = 0; k < d.nn; k++) if (std::strcmp(txt, d.names[k]) == 0) { *out = k; return true; }
    int best = -1; size_t bl = 0; for (int k = 0; k < d.nn; k++) { size_t l = std::strlen(d.names[k]); if (std::strncmp(txt, d.names[k], l) == 0 && l > bl) { best = k; bl = l; } }
    if (best < 0 && *txt) { const size_t tl = std::strlen(txt); for (int k = 0; k < d.nn; k++) if (std::strncmp(txt, d.names[k], tl) == 0) { best = k; break; } }
    if (best >= 0) { *out = best; return true; } }
  // BEAT als bloße Zahl: „4“ = 1/4 (ab 1.6; vorher Index 4 = 1/8)
  if (id == P_BEAT) { const double b = tsnum::parse(txt); const int bi = (int)b; if (std::isfinite(b) && b == bi) { const int m[17] = {-1, 1, 2, -1, 3, -1, -1, -1, 4, -1, -1, -1, -1, -1, -1, -1, 5}; if (bi >= 1 && bi <= 16 && m[bi] >= 0) { *out = m[bi]; return true; } } }
  const double v = tsnum::parse(txt); if (!std::isfinite(v)) return false;
  // Eingabe in der Einheit der Anzeige (ab 1.6): „500 Hz“, „1.2 kHz“, „100 ms“, „-6 dB“, „90 deg“. Eine bloße Zahl oder der Text der Anzeige
  // („96 (2.5 kHz)“) ist die Reglerstellung
  if (d.kind == 1 && !std::strchr(txt, '(')) { const char *u = txt; while (*u == ' ' || *u == '\t') u++; while (*u && (std::isdigit((unsigned char)*u) || std::strchr("+-.,", *u))) u++;
    if ((*u == 'e' || *u == 'E') && (std::isdigit((unsigned char)u[1]) || ((u[1] == '-' || u[1] == '+') && std::isdigit((unsigned char)u[2])))) { u++; if (*u == '-' || *u == '+') u++; while (std::isdigit((unsigned char)*u)) u++; }
    while (*u == ' ') u++; char un[8] = {}; for (int k = 0; k < 7 && u[k] && std::isalpha((unsigned char)u[k]); k++) un[k] = (char)std::tolower((unsigned char)u[k]);
    mfc::Law law; law.p = mfc::Parts(); law.fw = mfc::Fw(); double x = 0; bool got = true;
    auto hz = [&](double lo, double hi) { return std::log(v * (un[0] == 'k' ? 1000 : 1) / lo) / std::log(hi / lo); };
    if ((id == P_MCUT || id == P_SCUT) && (!std::strcmp(un, "hz") || !std::strcmp(un, "khz") || !std::strcmp(un, "k"))) x = tsnum::invert([&](double t) { return law.fOf(t); }, v * (un[0] == 'k' ? 1000 : 1), 0.0, 1.0);
    else if ((id == P_ATT || id == P_DEC || id == P_REL) && (!std::strcmp(un, "ms") || !std::strcmp(un, "s"))) x = tsnum::invert([&](double t) { return law.tOf(t); }, un[0] == 'm' ? v / 1000 : v, 0.0, 1.0);
    else if (id == P_RATE && !std::strcmp(un, "hz") && v > 0) x = hz(law.fw.rate_lo, law.fw.rate_hi);
    else if (id == P_PHSPD && !std::strcmp(un, "hz") && v > 0) x = hz(law.fw.ph_lo, law.fw.ph_hi);
    else if ((id == P_MLEV || id == P_SLEV || id == P_DISOUT) && !std::strcmp(un, "db")) x = tsnum::invert([&](double t) { return 20 * std::log10(std::max(1e-12, law.gain(law.cvLev(t * t)))); }, v, 0.0, 1.0);
    else if (id == P_LRPH && (!std::strcmp(un, "deg") || !std::strcmp(un, "d"))) x = v / 180;
    else got = false;
    // eine unbekannte Einheit ablehnen (sonst würde „500 Hz“ bei PAN still zur Stellung 127)
    if (got) { if (!std::isfinite(x)) return false; *out = std::max(d.lo, std::min(d.hi, 127 * std::max(0.0, std::min(1.0, x)))); return true; }
    if (un[0]) return false; }
  *out = std::max(d.lo, std::min(d.hi, v)); return true; }

// Ein Parameterereignis übernehmen. TRIGGER: nur der Übergang von losgelassen nach gedrückt startet die Hüllkurve (trigPulse; so auch ein Druck, der im
// selben Teilblock wieder losgelassen wird). Dass TRIGGER LFO/ENVELOPE abschaltet (Anleitung), macht nur die Taste der Oberfläche: ein Parameter, der
// einen anderen verstellt, widerspricht dem, was Hosts und Prüfprogramme (auval) erwarten.
static void apply_one(Plugin *pl, const clap_event_header_t *h) {
  if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) return; const clap_event_param_value_t *e = (const clap_event_param_value_t*)h;
  if (e->param_id >= P_COUNT || !std::isfinite(e->value)) return; const double v = std::max(PD[e->param_id].lo, std::min(PD[e->param_id].hi, e->value));
  if (e->param_id == P_TRIG && v >= 0.5 && pl->val[P_TRIG].load() < 0.5) pl->trigPulse = true;
  pl->val[e->param_id].store(v); pl->dirty = true; }
static void apply_events(Plugin *pl, const clap_input_events_t *in) { if (!in) return; const uint32_t n = in->size(in); for (uint32_t i = 0; i < n; i++) apply_one(pl, in->get(in, i)); }
static void emit_gui(Plugin *pl, const clap_output_events_t *out) {
  Plugin::GuiEv q; while (pl->guiQ.pop(q)) { if (!out) continue;
    if (q.kind) { clap_event_param_gesture_t g{}; g.header.size = sizeof g; g.header.type = q.kind == 1 ? CLAP_EVENT_PARAM_GESTURE_BEGIN : CLAP_EVENT_PARAM_GESTURE_END; g.header.space_id = CLAP_CORE_EVENT_SPACE_ID; g.param_id = q.id; out->try_push(out, &g.header); continue; }
    clap_event_param_value_t e{}; e.header.size = sizeof e; e.header.type = CLAP_EVENT_PARAM_VALUE; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID; e.param_id = q.id; e.value = q.v; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; out->try_push(out, &e.header); }
}
static void par_flush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out) { Plugin *pl = P(p); apply_events(pl, in); emit_gui(pl, out); }
static const clap_plugin_params_t EXT_PARAMS = {par_count, par_info, par_value, par_v2t, par_t2v, par_flush};

// ---- Audio-Ports ----
static uint32_t ap_count(const clap_plugin_t *, bool) { return 1; }
static bool ap_get(const clap_plugin_t *p, uint32_t i, bool is_input, clap_audio_port_info_t *info) { return portInfo(P(p)->ports, i, is_input, info); }
static bool cap_can(const clap_plugin_t *, const clap_audio_port_configuration_request *r, uint32_t n) { return portReqOk(r, n); }
static bool cap_apply(const clap_plugin_t *p, const clap_audio_port_configuration_request *r, uint32_t n) { if (!portReqOk(r, n)) return false; portApply(P(p)->ports, r, n); return true; }
static const clap_plugin_configurable_audio_ports_t EXT_CAP = {cap_can, cap_apply};
static const clap_plugin_audio_ports_t EXT_PORTS = {ap_count, ap_get};

// ---- Zustand ----
static bool st_save(const clap_plugin_t *p, const clap_ostream_t *s) { char buf[4096]; int len = 0; for (int i = 0; i < P_COUNT; i++) len += std::snprintf(buf + len, sizeof buf - len, "%d=%.17g\n", i, P(p)->val[i].load());
  tsnum::fixDot(buf, len); int done = 0; while (done < len) { int64_t w = s->write(s, buf + done, len - done); if (w <= 0) return false; done += (int)w; } return true; }
// Nach dem Laden des Zustands (ab 2026-11-27): dem Host melden, dass sich Parameterwerte geändert haben (CLAP_PARAM_RESCAN_VALUES) – sonst zeigt er
// bis zur nächsten Änderung die alten Werte (clap-validator state-reproducibility-*); clap-wrapper gibt das an VST3 als kParamValuesChanged weiter
static void rescanValues(Plugin *pl) { auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp && hp->rescan) hp->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES); }
static bool st_load(const clap_plugin_t *p, const clap_istream_t *s) { std::string all; char buf[256]; while (true) { int64_t r = s->read(s, buf, sizeof buf); if (r <= 0) break; all.append(buf, (size_t)r); if (all.size() > 65536) return false; }
  if (all.empty()) return false;   // leerer Zustand (ab 2026-11-27): nichts laden, Fehler melden (clap-validator state-invalid-empty)
  bool seen[P_COUNT] = {}, any = false; double got[P_COUNT] = {};
  size_t pos = 0; while (pos < all.size()) { size_t e = all.find('\n', pos); if (e == std::string::npos) e = all.size(); std::string line = all.substr(pos, e - pos); pos = e + 1;
    // Zeile „Nummer=Wert“: die Nummer muss ganz aus Ziffern bestehen; unlesbare Zeilen überspringen
    // Leerzeichen um Nummer und Wert sind erlaubt (ab 1.6; „0 = 70“ wurde vorher verworfen)
    size_t q = line.find('='); if (q == std::string::npos || q == 0) continue; std::string ns = line.substr(0, q); while (!ns.empty() && (ns.back() == ' ' || ns.back() == '\t' || ns.back() == '\r')) ns.pop_back();
    size_t b0 = 0; while (b0 < ns.size() && (ns[b0] == ' ' || ns[b0] == '\t')) b0++; ns = ns.substr(b0); if (ns.empty()) continue; char *end = nullptr; const long id = std::strtol(ns.c_str(), &end, 10);
    if (!end || *end != 0) continue; double v = tsnum::parse(line.substr(q + 1).c_str()); if (id >= 0 && id < P_COUNT && std::isfinite(v)) { got[id] = std::max(PD[id].lo, std::min(PD[id].hi, v)); seen[id] = true; any = true; } }
  if (!any) return false;   // nichts Lesbares: Zustand ablehnen, die Einstellung bleibt
  // fehlt Quality (vor dessen Einführung gespeichert), klingt der Zustand wie damals mit 2× (Grundwert ab 1.6 sonst 4×)
  for (int i = 0; i < P_COUNT; i++) P(p)->val[i].store(seen[i] ? got[i] : i == P_QUAL ? 0 : PD[i].def);
  P(p)->val[P_TRIG].store(0);   // TRIGGER ist eine gehaltene Taste: nie gedrückt aus einem gespeicherten Zustand übernehmen
  P(p)->dirty = true; rescanValues(P(p)); return true; }
static const clap_plugin_state_t EXT_STATE = {st_save, st_load};

// ---- Plugin ----
static bool pl_init(const clap_plugin_t *) { return true; }
static void pl_destroy(const clap_plugin_t *p) { Plugin *pl = P(p);
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  { auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId != CLAP_INVALID_ID) { ht->unregister_timer(pl->host, pl->timerId); pl->timerId = CLAP_INVALID_ID; } }
#endif
#ifndef TS_NO_GUI
  { TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) { pl->gui->destroy(); delete pl->gui; pl->gui = nullptr; }
#ifndef TS_OWNVIEW
  tsx::close(pl->dpy); pl->dpy = nullptr;
#endif
  }
#endif
  delete pl; }
static bool pl_activate(const clap_plugin_t *p, double sr, uint32_t, uint32_t maxf) { Plugin *pl = P(p); pl->fs = sr; pl->set = pl->target(); pl->unit.snapVin(vinOf(pl->val[P_LEVEL])); pl->unit.init(sr, 0, mfc::Parts(), pl->set);
  pl->m1.assign(maxf + 16, 0); pl->m2.assign(maxf + 16, 0); pl->d1.assign(maxf + 16, 0); pl->d2.assign(maxf + 16, 0); pl->fresh = true; pl->active = true; return true; }
static void pl_deactivate(const clap_plugin_t *p) { P(p)->active = false; }
static bool pl_start(const clap_plugin_t *p) { P(p)->fresh = true; return true; }
static void pl_stop(const clap_plugin_t *) {}
static void pl_reset(const clap_plugin_t *p) { P(p)->fresh = true; }
static void zeroOut(const clap_process_t *pr) { for (uint32_t k = 0; k < pr->audio_outputs_count; k++) { clap_audio_buffer_t &o = pr->audio_outputs[k]; for (uint32_t c = 0; c < o.channel_count; c++) { if (o.data32) std::memset(o.data32[c], 0, pr->frames_count * sizeof(float)); else if (o.data64) std::memset(o.data64[c], 0, pr->frames_count * sizeof(double)); } } }
// Zielwerte übernehmen, wenn sich Parameter geändert haben (auch mitten im Block, an der Stelle des Ereignisses)
static void take_params(Plugin *pl) {
  if (pl->dirty.exchange(false)) { pl->set = pl->target(); pl->unit.setTarget(pl->set); pl->unit.setVin(vinOf(pl->val[P_LEVEL])); pl->outg = std::pow(10, pl->val[P_OUT] / 20); pl->quiet = 0; pl->sleeping = false; }
  if (pl->trigPulse.exchange(false)) { pl->unit.trigger(); pl->quiet = 0; pl->sleeping = false; } }
static void set_transport(Plugin *pl, const clap_event_transport_t *t) { bool ok = t && (t->flags & CLAP_TRANSPORT_HAS_TEMPO); double beats = 0; bool play = false;
  if (t && (t->flags & CLAP_TRANSPORT_HAS_BEATS_TIMELINE)) { beats = (double)t->song_pos_beats / CLAP_BEATTIME_FACTOR; play = (t->flags & CLAP_TRANSPORT_IS_PLAYING) != 0; }
  pl->unit.transport(ok, ok ? t->tempo : 0, beats, play); }
static clap_process_status pl_process_impl(const clap_plugin_t *p, const clap_process_t *pr) {
  Plugin *pl = P(p); const clap_input_events_t *ev = pr->in_events; const uint32_t ne = ev ? ev->size(ev) : 0; uint32_t ei = 0;
  uint32_t n = pr->frames_count; if (!pl->active || pr->audio_inputs_count < 1 || pr->audio_outputs_count < 1 || n == 0) { apply_events(pl, ev); emit_gui(pl, pr->out_events); zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  // Ereignisse zum Zeitpunkt 0 vorab (Neubeginn und Schlafen sehen sie)
  while (ei < ne && ev->get(ev, ei)->time == 0) apply_one(pl, ev->get(ev, ei++));
  const clap_audio_buffer_t &in = pr->audio_inputs[0]; clap_audio_buffer_t &out = pr->audio_outputs[0];
  if (pl->m1.size() < n) { pl->m1.assign(n + 16, 0); pl->m2.assign(n + 16, 0); pl->d1.assign(n + 16, 0); pl->d2.assign(n + 16, 0); }
  float *a = pl->m1.data(), *b = pl->m2.data(), *da = pl->d1.data(), *db = pl->d2.data();
  // Neubeginn (activate, start, reset): Zustände leeren, Regler sofort am Ziel
  if (pl->fresh.exchange(false)) { pl->dirty = false; pl->set = pl->target(); pl->unit.snapVin(vinOf(pl->val[P_LEVEL])); pl->unit.setTarget(pl->set); pl->unit.reset(); pl->unit.snap();
    pl->outg = std::pow(10, pl->val[P_OUT] / 20); pl->outCur = -1; pl->quiet = 0; pl->sleeping = false; pl->winPk = 0; pl->winN = 0; pl->nWin = 0;
    pl->byp = pl->val[P_BYPASS].load() >= 0.5 ? 1 : 0; std::memset(pl->dly, 0, sizeof pl->dly); pl->dlyPos = 0; }
  take_params(pl);
  // Takt des Hosts (Tempo, Songposition in Viertelnoten, läuft)
  set_transport(pl, pr->transport);
  // Eingang; nicht endliche Werte (Fehler im Host) als Stille. Daneben der Eingang um die Laufzeit verzögert (für Bypass)
  const uint32_t nin = (in.data32 || in.data64) ? in.channel_count : 0; constexpr int LAT = mfc::Unit::LAT;
  for (uint32_t i = 0; i < n; i++) { double x = 0, x2 = 0; if (nin > 0) { if (in.data32) { x = in.data32[0][i]; x2 = nin > 1 ? in.data32[1][i] : x; } else { x = in.data64[0][i]; x2 = nin > 1 ? in.data64[1][i] : x; } }
    a[i] = std::isfinite(x) ? (float)x : 0.f; b[i] = std::isfinite(x2) ? (float)x2 : 0.f;
    da[i] = pl->dly[0][pl->dlyPos]; db[i] = pl->dly[1][pl->dlyPos]; pl->dly[0][pl->dlyPos] = a[i]; pl->dly[1][pl->dlyPos] = b[i]; if (++pl->dlyPos >= LAT) pl->dlyPos = 0; }
  float inPk = 0; for (uint32_t i = 0; i < n; i++) inPk = std::max(inPk, std::max(std::fabs(a[i]), std::fabs(b[i])));
  if (pl->sleeping && (inPk >= 1e-6f || ei < ne)) { pl->sleeping = false; pl->quiet = 0; }
  if (pl->sleeping) { pl->unit.idle((int)n);   // die Firmware (LFO, Hüllkurve) läuft im Schlaf weiter
    for (uint32_t c = 0; c < out.channel_count; c++) { if (out.data32) std::memset(out.data32[c], 0, n * sizeof(float)); else if (out.data64) std::memset(out.data64[c], 0, n * sizeof(double)); }
    emit_gui(pl, pr->out_events); return CLAP_PROCESS_CONTINUE; }
  auto t0 = std::chrono::steady_clock::now();
  // Bypass ganz an: nicht rechnen (die Firmware läuft weiter); beim Verlassen Zustände leeren und einblenden
  const bool bypT = pl->val[P_BYPASS].load() >= 0.5, skip = bypT && pl->byp >= 1;
  if (skip) { while (ei < ne) { const clap_event_header_t *h = ev->get(ev, ei++); if (h->space_id == CLAP_CORE_EVENT_SPACE_ID && h->type == CLAP_EVENT_TRANSPORT) set_transport(pl, (const clap_event_transport_t*)h); else apply_one(pl, h); }
    take_params(pl); pl->unit.idle((int)n); std::memset(a, 0, n * sizeof(float)); std::memset(b, 0, n * sizeof(float)); }
  else {
    if (pl->byp >= 1) pl->unit.reset();
    // Block an den Ereignissen teilen: Parameter und Transport wirken genau an ihrem Abtastwert
    uint32_t pos = 0;
    while (pos < n) { uint32_t next = n;
      while (ei < ne) { const clap_event_header_t *h = ev->get(ev, ei); if (h->time > pos) { next = std::min(n, h->time); break; }
        if (h->space_id == CLAP_CORE_EVENT_SPACE_ID && h->type == CLAP_EVENT_TRANSPORT) set_transport(pl, (const clap_event_transport_t*)h); else apply_one(pl, h); ei++; }
      take_params(pl); pl->unit.process(a + pos, b + pos, (int)(next - pos)); pl->unit.hostAdvance((int)(next - pos)); pos = next; }
    while (ei < ne) apply_one(pl, ev->get(ev, ei++)); }
  emit_gui(pl, pr->out_events);
  { double q[3]; pl->unit.takePeaks(q); for (int k = 0; k < 3; k++) if (q[k] > pl->pk[k].load()) pl->pk[k].store(q[k]); }
  pl->liveTempo = pl->unit.tempoNow; pl->liveMod = pl->unit.modNow; pl->livePhase = pl->unit.beatPhase();
  pl->liveHz = pl->set.clk == 0 ? pl->unit.clockHz() : pl->unit.tempoNow / 60; pl->liveT = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); pl->blocks.fetch_add(1);
  double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), ratio = dt / (n / pl->fs); pl->load = pl->load * 0.9 + ratio * 0.1;
  // Spitze des Rechenkerns vor OUTPUT (für das Schlafen)
  double rawPk = 0; for (uint32_t i = 0; i < n; i++) rawPk = std::max(rawPk, (double)std::max(std::fabs(a[i]), std::fabs(b[i])));
  const bool monoOut = out.channel_count < 2;
  { double g = pl->outCur < 0 ? pl->outg : pl->outCur, gt = pl->outg, k = 1 - std::exp(-1.0 / (0.02 * pl->fs)), bs = 1 / (0.005 * pl->fs), by = pl->byp;
    for (uint32_t i = 0; i < n; i++) { g += (gt - g) * k; by = bypT ? std::min(1.0, by + bs) : std::max(0.0, by - bs);
      double l = a[i] * g, r = b[i] * g, dl = da[i], dr = db[i]; if (monoOut) { l = 0.5 * (a[i] + b[i]) * g; dl = 0.5 * (da[i] + db[i]); }
      a[i] = (float)(l + (dl - l) * by); b[i] = (float)(r + (dr - r) * by); }
    pl->outCur = g; pl->byp = by; }
  for (uint32_t c = 0; c < out.channel_count; c++) { const float *src = c == 1 ? b : a; if (out.data32) for (uint32_t i = 0; i < n; i++) out.data32[c][i] = src[i]; else if (out.data64) for (uint32_t i = 0; i < n; i++) out.data64[c][i] = src[i]; }
  // Schlafen: Eingang still (< −120 dBFS) für 2 s und der Ausgang vor OUTPUT entweder abgeklungen (< −90 dBFS) oder ein gleichbleibendes Grundrauschen:
  // die letzten vier Spitzen je 0,25 s unter −40 dBFS und höchstens 3 dB auseinander (ab 1.6; vorher nur < −90 dBFS nach OUTPUT, das Grundrauschen
  // des Modells lag mit DISTORTION oder LEVEL 0 dBu knapp darüber und das Plugin schlief nie). Nicht, solange eine Zelle von selbst schwingt; aufwachen
  // bei Eingang oder Reglerbewegung
  if (inPk < 1e-6f) pl->quiet += n; else { pl->quiet = 0; pl->nWin = 0; pl->winPk = 0; pl->winN = 0; }
  pl->winPk = std::max(pl->winPk, rawPk); pl->winN += n;
  if (pl->winN >= (long)(0.25 * pl->fs)) { for (int k = 0; k < 3; k++) pl->wins[k] = pl->wins[k + 1]; pl->wins[3] = pl->winPk; pl->nWin = std::min(4, pl->nWin + 1); pl->winPk = 0; pl->winN = 0; }
  bool flat = false; if (pl->nWin >= 4) { double lo = pl->wins[0], hi = pl->wins[0]; for (double w : pl->wins) { lo = std::min(lo, w); hi = std::max(hi, w); } flat = hi < 3e-5 || (hi < 1e-2 && hi <= 1.4125 * lo); }
  if (pl->quiet >= (long)(2 * pl->fs) && flat && !pl->sleeping && !pl->unit.osc) { pl->sleeping = true; pl->load = 0; }
  return CLAP_PROCESS_CONTINUE;
}
static clap_process_status pl_process(const clap_plugin_t *p, const clap_process_t *pr) {
  DenormGuard dg; clap_process_status r;
  try { r = pl_process_impl(p, pr); } catch (...) { zeroOut(pr); r = CLAP_PROCESS_CONTINUE; }
  return r; }
static void pl_main(const clap_plugin_t *) {}
#ifndef TS_NO_GUI
static void gui_tick(Plugin *pl);
static void gui_setp(Plugin *pl, int id, double v) { if (!std::isfinite(v)) return; v = std::max(PD[id].lo, std::min(PD[id].hi, v)); if (pl->val[id].load() == v) return;
  // TRIGGER aus der Oberfläche: der Druck zählt auch, wenn das Loslassen vor dem nächsten Audioblock kommt
  if (id == P_TRIG && v >= 0.5 && pl->val[P_TRIG].load() < 0.5) pl->trigPulse = true;
  pl->val[id].store(v); pl->dirty = true;
  { bool g = pl->gestId == id; if (!g) pl->guiQ.push({id, 0, 1}); pl->guiQ.push({id, v, 0}); if (!g) pl->guiQ.push({id, 0, 2}); }
  auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp) hp->request_flush(pl->host); }
static void gui_gesture(Plugin *pl, int id, bool begin) { if (id < 0 || id >= P_COUNT) return;
  { if (begin) { if (pl->gestId >= 0) pl->guiQ.push({pl->gestId, 0, 2}); pl->gestId = id; pl->guiQ.push({id, 0, 1}); } else if (pl->gestId == id) { pl->gestId = -1; pl->guiQ.push({id, 0, 2}); } else return; }
  auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp) hp->request_flush(pl->host); }
static bool g_supported(const clap_plugin_t *, const char *api, bool floating) { return !std::strcmp(api, TS_WINAPI) && !floating; }
static bool g_preferred(const clap_plugin_t *, const char **api, bool *floating) { *api = TS_WINAPI; *floating = false; return true; }
// Frequenzgang (Kleinsignal, ohne Modulation): Filterkanal mit Ausgangs-EQ, 0 dB = Filter aus und EQ in der Mitte bei 1 kHz.
// Kurve: Stereokanal (bei „Mono channel“ der Monokanal); Bezug: bei „Both channels“ der Monokanal, sonst Filter aus (EQ wie eingestellt)
static void curves(Plugin *pl, std::vector<double> &cur, std::vector<double> &ref) { mfc::Setting s = pl->target(); mfc::Parts v; mfc::Fw fw; cur.resize(fegui::NF); ref.resize(fegui::NF);
  const double e0 = std::abs(mfc::Eq::resp(v, 0.5, 0.5, 1000)); const bool refMono = s.route == 2; const int ch = s.route == 1 ? 0 : 1;
  // Raster mit dem Punkt genau auf der Polfrequenz (Resonanzspitze, Kerbe), je Kurve eigenes
  std::vector<double> fc(fegui::NF), fr(fegui::NF); for (int i = 0; i < fegui::NF; i++) fc[i] = fr[i] = fegui::freqAt(i);
  mfc::snapPole(fc.data(), fegui::NF, mfc::channelPole(v, fw, s, ch)); if (refMono) mfc::snapPole(fr.data(), fegui::NF, mfc::channelPole(v, fw, s, 0));
  for (int i = 0; i < fegui::NF; i++) { const double f = fc[i], g = fr[i];
    cur[i] = 20 * std::log10(std::max(1e-12, std::abs(mfc::response(v, fw, s, ch, f)) * std::abs(mfc::Eq::resp(v, s.hi, s.lo, f)) / e0));
    ref[i] = 20 * std::log10(std::max(1e-12, (refMono ? std::abs(mfc::response(v, fw, s, 0, g)) : 1.0) * std::abs(mfc::Eq::resp(v, s.hi, s.lo, g)) / e0)); } }
static bool g_create(const clap_plugin_t *p, const char *api, bool floating) { Plugin *pl = P(p); TSX_GUARD; if (std::strcmp(api, TS_WINAPI) || floating) return false;
  { std::lock_guard<std::recursive_mutex> glk(pl->gm);
#ifndef TS_OWNVIEW
  if (!pl->dpy) pl->dpy = tsx::open(); if (!pl->dpy) return false;
#endif
  if (!pl->gui) { pl->gui = new fegui::Gui(); pl->gui->peaks = [pl](double *o) { for (int k = 0; k < 3; k++) { double p = pl->pk[k].exchange(0); pl->pkHold[k] = std::max(p, pl->pkHold[k] * 0.85); o[k] = pl->pkHold[k]; } }; pl->gui->getP = [pl](int i) { return pl->val[i].load(); }; pl->gui->setP = [pl](int i, double v) { gui_setp(pl, i, v); }; pl->gui->gesture = [pl](int i, bool b) { gui_gesture(pl, i, b); }; pl->gui->diag = [pl]() { return pl->diagTxt; }; pl->gui->rate = [pl]() { return pl->fs; };
    pl->gui->live = [pl](fegui::Live &l) { const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); const uint32_t b = pl->blocks.load();
      if (b != pl->guiBlocks) { pl->guiBlocks = b; pl->guiSeen = now; }
      l.running = !pl->sleeping && pl->active && now - pl->guiSeen < 0.3;   // Audio-Teil rechnet (nicht schlafend, nicht angehalten)
      // Taktphase zwischen den Audioblöcken mit dem Tempo fortschreiben (wie die Webseite), höchstens 0,5 s
      const double ph = pl->livePhase + std::min(0.5, std::max(0.0, now - pl->liveT.load())) * pl->liveHz.load();
      l.tempo = pl->liveTempo; l.mod = l.running ? pl->liveMod.load() : 0; l.phase = ph - std::floor(ph); l.hz = pl->liveHz; };
    pl->gui->computeCurves = [pl](std::vector<double> &cur, std::vector<double> &ref) { curves(pl, cur, ref); }; }
  pl->guiH = pl->guiW * fegui::TOTALH / fegui::FW;
  }
#ifdef TS_OWNVIEW
  { std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) pl->gui->onTick = [pl]() { gui_tick(pl); }; }
#else
  auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId == CLAP_INVALID_ID) ht->register_timer(pl->host, 33, &pl->timerId);
#endif
  return true; }
static void g_destroy(const clap_plugin_t *p) { Plugin *pl = P(p); TSX_GUARD; if (pl->gestId >= 0) gui_gesture(pl, pl->gestId, false); auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId != CLAP_INVALID_ID) { ht->unregister_timer(pl->host, pl->timerId); pl->timerId = CLAP_INVALID_ID; }
  std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) { pl->gui->destroy(); delete pl->gui; pl->gui = nullptr; }
#ifndef TS_OWNVIEW
  if (pl->dpy) { XSync(pl->dpy, False); }
#endif
  }
static void upd_diag(Plugin *pl) { char b[160]; std::snprintf(b, sizeof b, "CPU %.1f %% of one core · %.0f Hz%s", pl->load.load() * 100, pl->fs, pl->sleeping ? " · idle (silent input)" : "");
  { const char *m = std::strstr(b, " · "); std::string mode = m ? m : ""; if (++pl->diagCnt < 15 && mode == pl->diagMode && !pl->diagTxt.empty()) return; pl->diagCnt = 0; pl->diagMode = mode; pl->diagTxt = b; } }
static void gui_tick(Plugin *pl) { std::unique_lock<std::recursive_mutex> glk(pl->gm, std::try_to_lock); if (!glk.owns_lock() || !pl->gui) return; upd_diag(pl); }
#ifdef _WIN32   // bei 150 % Anzeigeskalierung startet die Oberfläche 1,5-mal so groß (CLAP: Größen unter Windows in Gerätepixeln)
static bool g_set_scale(const clap_plugin_t *p, double s) { Plugin *pl = P(p); if (!(s >= 0.5 && s <= 4)) return false; double k = s / pl->guiScale; if (k == 1) return true; pl->guiScale = s; pl->guiW *= k; pl->guiH *= k;
  // Fenster schon offen (z. B. auf einen Monitor mit anderer Skalierung gezogen): neue Größe beim Host anfordern, er antwortet mit set_size
  bool open; { std::lock_guard<std::recursive_mutex> glk(pl->gm); open = pl->gui && pl->gui->win; }
  if (open) { auto *hg = (const clap_host_gui_t*)pl->host->get_extension(pl->host, CLAP_EXT_GUI); if (hg && hg->request_resize) hg->request_resize(pl->host, (uint32_t)std::lround(pl->guiW), (uint32_t)std::lround(pl->guiH)); }
  return true; }
static double gscale(const clap_plugin_t *p) { return P(p)->guiScale; }   // Größengrenzen in Gerätepixeln wachsen mit der Skalierung
#else
static double gscale(const clap_plugin_t *) { return 1; }
static bool g_set_scale(const clap_plugin_t *, double) { return false; }
#endif
static bool g_get_size(const clap_plugin_t *p, uint32_t *w, uint32_t *h) { Plugin *pl = P(p); *w = (uint32_t)std::lround(pl->guiW); *h = (uint32_t)std::lround(pl->guiH); return true; }
static bool g_can_resize(const clap_plugin_t *) { return true; }
static bool g_resize_hints(const clap_plugin_t *, clap_gui_resize_hints_t *h) { h->can_resize_horizontally = true; h->can_resize_vertically = true; h->preserve_aspect_ratio = true; h->aspect_ratio_width = (uint32_t)fegui::FW; h->aspect_ratio_height = (uint32_t)fegui::TOTALH; return true; }
static bool g_adjust_size(const clap_plugin_t *p, uint32_t *w, uint32_t *h) { double ww = std::max(900.0 * gscale(p), std::min(2800.0 * gscale(p), (double)*w)); *w = (uint32_t)std::lround(ww); *h = (uint32_t)std::lround(ww * fegui::TOTALH / fegui::FW); return true; }
static bool g_set_size(const clap_plugin_t *p, uint32_t w, uint32_t h) { Plugin *pl = P(p); TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); pl->guiW = w; pl->guiH = h; if (pl->gui && pl->gui->win) { pl->gui->resize((int)w, (int)h); pl->gui->draw(); } return true; }
static bool g_set_parent(const clap_plugin_t *p, const clap_window_t *win) { Plugin *pl = P(p); TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (!pl->gui) return false; if (pl->gui->win) pl->gui->destroy();
#ifdef TS_OWNVIEW
  return pl->gui->attach(win->ptr, (int)std::lround(pl->guiW), (int)std::lround(pl->guiH)); }
#else
  if (!pl->dpy) return false; return pl->gui->init(pl->dpy, (Window)win->x11, (int)std::lround(pl->guiW), (int)std::lround(pl->guiH)); }
#endif
static bool g_set_transient(const clap_plugin_t *, const clap_window_t *) { return false; }
static void g_suggest_title(const clap_plugin_t *, const char *) {}
static bool g_show(const clap_plugin_t *p) { Plugin *pl = P(p); TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (!pl->gui) return false; pl->gui->show(); pl->gui->draw(); return true; }
static bool g_hide(const clap_plugin_t *p) { Plugin *pl = P(p); TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (!pl->gui) return false; pl->gui->hide(); return true; }
static const clap_plugin_gui_t EXT_GUI = {g_supported, g_preferred, g_create, g_destroy, g_set_scale, g_get_size, g_can_resize, g_resize_hints, g_adjust_size, g_set_size, g_set_parent, g_set_transient, g_suggest_title, g_show, g_hide};
#endif
static uint32_t g_latency(const clap_plugin_t *) { return mfc::Unit::LAT; }   // Überabtastfilter (bei 1x als Verzögerung), fest
static const clap_plugin_latency_t EXT_LATENCY = {g_latency};
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
static void on_timer(const clap_plugin_t *p, clap_id) { Plugin *pl = P(p); TSX_GUARD; std::unique_lock<std::recursive_mutex> glk(pl->gm, std::try_to_lock); if (!glk.owns_lock()) return;
  try { if (pl->gui) { gui_tick(pl); pl->gui->pump(); } } catch (...) {} }
static const clap_plugin_timer_support_t EXT_TIMER = {on_timer};
#endif

static const void *pl_ext(const clap_plugin_t *, const char *id) {
#ifndef TS_NO_GUI
  if (!std::strcmp(id, CLAP_EXT_GUI)) return &EXT_GUI;
#endif
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  if (!std::strcmp(id, CLAP_EXT_TIMER_SUPPORT)) return &EXT_TIMER;
#endif
  if (!std::strcmp(id, CLAP_EXT_LATENCY)) return &EXT_LATENCY; if (!std::strcmp(id, CLAP_EXT_PARAMS)) return &EXT_PARAMS; if (!std::strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &EXT_PORTS; if (!std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS) || !std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS_COMPAT)) return &EXT_CAP; if (!std::strcmp(id, CLAP_EXT_STATE)) return &EXT_STATE; return nullptr; }
static const char *FEATURES[] = {CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_FILTER, CLAP_PLUGIN_FEATURE_PHASER, CLAP_PLUGIN_FEATURE_DISTORTION, CLAP_PLUGIN_FEATURE_STEREO, nullptr};
static const clap_plugin_descriptor_t DESC = {CLAP_VERSION_INIT, "de.tonestack.fakeei-mfc42", "FakeEi MFC42 Filter (after Akai MFC42)", "tonestack", "", "", "", TS_VERSION, "Analog filter module simulated from the Akai MFC42 schematic: four state-variable cells (SSM2164) as mono 2/4/8-pole and stereo 2/4-pole low/high/band pass and notch with resonance up to self-oscillation, groove modulator (LFO, envelope, tempo, host sync), OTA phaser, diode distortion, output EQ; firmware curves estimated", FEATURES};
static const clap_plugin_t *create(const clap_plugin_factory_t *, const clap_host_t *host, const char *id) {
  if (std::strcmp(id, DESC.id)) return nullptr; Plugin *pl = new Plugin(); pl->host = host; for (int i = 0; i < P_COUNT; i++) pl->val[i].store(PD[i].def); for (auto &x : pl->pk) x.store(0);
  pl->plug = {&DESC, pl, pl_init, pl_destroy, pl_activate, pl_deactivate, pl_start, pl_stop, pl_reset, pl_process, pl_ext, pl_main}; return &pl->plug; }
static uint32_t fac_count(const clap_plugin_factory_t *) { return 1; }
static const clap_plugin_descriptor_t *fac_desc(const clap_plugin_factory_t *, uint32_t i) { return i == 0 ? &DESC : nullptr; }
static const clap_plugin_factory_t FACTORY = {fac_count, fac_desc, create};
static bool entry_init(const char *) { return true; } static void entry_deinit() {}
static const void *entry_factory(const char *id) { return std::strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &FACTORY; }
#ifdef TONESTACK_CLAP_FIRST
extern "C" bool fakeei_entry_init(const char *p) { return entry_init(p); }
extern "C" void fakeei_entry_deinit() { entry_deinit(); }
extern "C" const void *fakeei_entry_factory(const char *id) { return entry_factory(id); }
#else
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, entry_init, entry_deinit, entry_factory};
#endif
