// AmpFett 76, Nachbau des UREI 1176LN (Schaltplan ab Seriennummer-Endung K; alle Transistoren und der FET gerechnet) mit Erweiterungen nach Origin Effects Cali76,
// als CLAP-Plugin (Linux x86-64; auf dem Mac über clap-wrapper als VST3/Audio Unit). Jeder Kanal ist ein eigenes Gerät (zweikanalig, nicht gekoppelt).
#include "clap-1.2.2/include/clap/clap.h"
#define TS_VERSION "1.9"   // Plugin-Version: Deskriptor, Oberfläche, Paketnamen
#include "u76_core.hpp"
#include "platform.hpp"
#include "numtext.hpp"
#include "ports.hpp"
#include "autoin.hpp"
#include <array>
#include "swapfade.hpp"
#ifndef TS_NO_GUI
#include "u76gui.hpp"
#else
namespace u76gui { struct Gui; }
#endif
#include <deque>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
#include <thread>
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
#include "x11safe.hpp"
#endif
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
#define TSX_GUARD tsx::Guard xg_   // eigene X-Fehlerbehandlung nur während unserer X-Aufrufe (x11safe.hpp)
#else
#define TSX_GUARD (void)0
#endif
using namespace u76;

enum { P_IN, P_OUTK, P_ATT, P_REL, P_RATIO, P_RVAR, P_METER, P_DRY, P_HPF, P_HPFF, P_STACK, P_THRU, P_ATT2, P_REL2, P_OUT2, P_VIN, P_INREF, P_OUT, P_TAPER, P_COUNT };
struct PDef { const char *name; double lo, hi, def; const char *const *names; int nn; };
static const char *N_ONOFF[] = {"Off", "On"}; static const char *N_RATIO[] = {"4:1", "8:1", "12:1", "20:1", "All buttons", "Variable (Cali76)"}; static const char *N_METER[] = {"GR", "+8", "+4", "Off"};
static const char *N_TAP[] = {"Log 15 %", "Log 10 %", "Linear"};
// Input level: Das Gerät ist ein Studiogerät für Leitungspegel (+4 dBu Nennpegel, höchstens +20 dBu; Schwelle laut Datenblatt bei vollem INPUT −30 … −24 dBu).
// Bis 1.1 war die Vorgabe 300 mV Spitze wie bei den Instrumentenverstärkern: etwa 20 dB zu wenig, die Regelung setzte erst bei extremen Stellungen hörbar ein.
// Ab 1.2: 3 V Spitze (etwa +9 dBu); dazu INPUT 2 und OUTPUT 9 als Grundstellung (am Bass etwa 11 dB Regelung bei etwa gleichem Pegel).
static const PDef PD[P_COUNT] = {
  {"Input", 0, 10, 2, 0, 0}, {"Output", 0, 10, 9, 0, 0},   /* Grundstellung ab 1.2 für Studiopegel (siehe Input level) */ {"Attack (0 = off, 1 slow ... 7 fast)", 0, 7, 4, 0, 0}, {"Release (1 slow ... 7 fast)", 1, 7, 4, 0, 0},
  {"Ratio", 0, 5, 0, N_RATIO, 6}, {"Variable ratio (Cali76)", 4, 20, 8, 0, 0}, {"Meter", 0, 3, 0, N_METER, 4}, {"Dry (Cali76)", 0, 10, 0, 0, 0},
  {"Sidechain HPF (Cali76 Bass)", 0, 1, 0, N_ONOFF, 2}, {"Sidechain HPF frequency (Hz)", 20, 600, 100, 0, 0},
  {"Stack (second stage, Cali76)", 0, 1, 0, N_ONOFF, 2}, {"Thru (stage 2 input)", 0, 10, 5, 0, 0}, {"Attack 2", 0, 7, 4, 0, 0}, {"Release 2", 1, 7, 4, 0, 0}, {"Output 2", 0, 10, 5, 0, 0},
  {"Input level (mV peak)", 10, 10000, 3000, 0, 0}, {"Input reference", 0, 1, 0, tsin::N_REF, 2}, {"Output level (dB)", -36, 24, 0, 0, 0}, {"Pot taper (input, output)", 0, 2, 0, N_TAP, 3} };
static const uint32_t LATENCY = 0;   // keine Überabtastung (wie SVT-CL ab 1.1: Aliasing der FET-Regelung und der Transistoren unter −80 dB, siehe docs/u76/SCHALTPLAN.md)
static int osFactor(int) { return 1; }
// Knöpfe → Kern: ATTACK 0 = OFF (S9), 1 … 7 → Schleifer 0 … 1 (rechts schnell); RELEASE 1 … 7 → 0 … 1; stufenlose Ratio 4/8/12/20 → 0, 1/3, 2/3, 1 (stückweise linear)
inline double attOf(double a) { return a < 0.5 ? -1 : std::max(0.0, std::min(1.0, (a - 1) / 6)); }
inline double relOf(double r) { return std::max(0.0, std::min(1.0, (r - 1) / 6)); }
inline double rvarOf(double q) { const double p[4] = {4, 8, 12, 20}; q = std::max(4.0, std::min(20.0, q)); for (int k = 0; k < 3; k++) if (q <= p[k + 1]) return (k + (q - p[k]) / (p[k + 1] - p[k])) / 3; return 1; }
inline double hpfOf(double f) { return std::log(std::max(20.0, std::min(600.0, f)) / 20) / std::log(30.0); }

// Eingeschwungener Verstärker je Abtastrate und Überabtastung (Netzteil und Arbeitspunkte brauchen 1,5 s Rechenzeit): einmal rechnen, dann kopieren
static std::mutex g_protoM;
// Einschwingen außerhalb der Sperre (andere Instanzen warten nicht); nie im Audio-Faden aufrufen
// cancel (ab 1.14): Hintergrund-Fäden brechen auf Wunsch ab (nullptr zurück, nichts gespeichert), damit deactivate/destroy nicht bis zu Sekunden warten
static Amp *newAmp(double fs, int cfg, const std::atomic<bool> *cancel = nullptr) { static std::map<std::pair<double,int>, std::unique_ptr<Amp>> cache;   // cfg: nur 1 (ohne Überabtastung)
  { std::lock_guard<std::mutex> lk(g_protoM); auto it = cache.find({fs, cfg}); if (it != cache.end()) return new Amp(*it->second); }
  std::unique_ptr<Amp> a(new Amp()); Setting s0; s0.attack = attOf(4); s0.release = relOf(4); a->init(fs, Parts(), s0, s0, cancel); a->cfg = cfg; if (cancel && cancel->load()) return nullptr;
  std::lock_guard<std::mutex> lk(g_protoM); auto &p = cache[{fs, cfg}]; if (!p) p = std::move(a); return new Amp(*p); }
struct Pend { Amp *a, *proto; Pend *next = nullptr; std::array<double, P_COUNT> vals{}; int cfg = 0; };   // vals: Stellungen, auf denen der Kern eingeschwungen ist   // fertig eingeschwungener Kern für eine neue Überabtastung samt Ruhezustand (für reset)

struct Plugin {
  tsin::AutoIn ain;   // Eingangsbezug: gemerkte Spitze (autoin.hpp)
  tsfx::Trash<Pend> trash; Pend *swapQ = nullptr; tsfx::Fade fade;
  double swSeen[P_COUNT] = {}; bool swHold = false;   // Schalter ohne Knacks (swapfade.hpp): zuletzt übernommene Stellungen, Umschalten wartet aufs Ausblenden
  bool swIs(int id) const { return PD[id].names && id != P_INREF && id != P_METER && id != P_STACK; }   // stufige Parameter (Ratio, Hochpass, Kennlinie); STACK blendet der Kern selbst über
  bool swDiff() const { for (int i = 0; i < P_COUNT; i++) if (swIs(i) && val[i].load() != swSeen[i]) return true; return false; }
  void swTake() { for (int i = 0; i < P_COUNT; i++) swSeen[i] = val[i].load(); }   // vor applyTo: eine Änderung danach fällt beim nächsten Block auf
  // Ruhezustand auf den aktuellen Stellungen (ab AmpFett 1.20 / SVT-CL 1.7): proto ist der Startpunkt nach jeder Pause (Play, FX an). Bisher stand er auf der
  // Grundstellung; beim Neubeginn sprangen die Regler dann auf die Projektstellung, und die Schaltung schwang hörbar ein (SVT bis −31 dBFS „Plopp“).
  // Ändern sich die Stellungen und bleiben 0,5 s stehen, schwingt ein Hilfsfaden einen neuen proto ein (1,5 s Rechenzeit im Hintergrund).
  std::array<double, P_COUNT> protoVals{}, seenVals{}; bool protoValsOK = false; long seenFor = 0; std::atomic<bool> resettleReq{false}, resettling{false}; std::atomic<Pend*> protoNew{nullptr};
  std::array<double, P_COUNT> circuitVals() const { std::array<double, P_COUNT> v{}; for (int i = 0; i < P_COUNT; i++) v[i] = (i == P_OUT || i == P_VIN || i == P_INREF || i == P_METER || i == P_DRY || i == P_STACK) ? 0 : val[i].load(); return v; }   // Kernwechsel: Papierkorb (Hauptfaden löscht), wartender neuer Kern, Aus-/Einblenden (swapfade.hpp)
  PortCfg ports;   // Kanalzahl Eingang/Ausgang (mono oder stereo)
  clap_plugin_t plug; const clap_host_t *host; double fs = 48000; Amp *eng = nullptr, *eng2 = nullptr; std::atomic<double> val[P_COUNT]; std::atomic<bool> dirty{true};
  std::atomic<double> load{0}; std::atomic<double> grA{0}, grB{0}, outRms{0}; int pkCnt = 0; std::vector<float> mono, mono2; double outg = 1, outCur = -1; bool monoOK = true, eng2Stale = true;
  long quiet = 0; std::atomic<bool> sleeping{false};
  std::mutex hm; std::vector<double> histA, histB;   // Verlauf der GR für die Oberfläche (60 je Sekunde)
  // Überabtastung umschalten: neuer Kern entsteht in einem Hilfsfaden (Einschwingen dauert), der Audio-Faden übernimmt ihn fertig
  std::atomic<int> cfgAct{1}; std::atomic<Pend*> pending{nullptr}; std::thread worker; std::mutex wm; std::atomic<bool> building{false}, cbAsked{false}; std::atomic<bool> active{false};
  std::atomic<bool> fresh{true}; std::chrono::steady_clock::time_point lastEnd{};   // fresh: beim nächsten process aus dem Ruhezustand neu beginnen (Start, reset, Lücke in der Zeit)
  Amp *proto = nullptr;   // Ruhezustand des laufenden Kerns: reset kopiert ihn (im Audio-Faden kein Einschwingen, keine Sperre)
  u76gui::Gui *gui = nullptr; Display *dpy = nullptr; clap_id timerId = CLAP_INVALID_ID; std::mutex qm; std::recursive_mutex gm; struct GuiEv { int id; double v; int kind; }; std::deque<GuiEv> guiQ; int gestId = -1; double guiW = 1200, guiH = 0; std::string diagMode; int diagCnt = 0; std::string diagTxt;
#ifdef _WIN32
  double guiScale = 1;   // Windows: Anzeigeskalierung des Hosts (set_scale); Fenstergrößen sind dort Gerätepixel
#endif
  std::atomic<bool> cancelJobs{false};
  int cfgWant() const { return 1; }   // nur ein Aufbau (keine Überabtastung); Maschinerie für Kernwechsel bleibt wie bei den Verstärkern
  static int ix(double v, int hi) { return std::max(0, std::min(hi, (int)std::lround(v))); }
  Setting setting(int stage) const { Setting s; s.input = (stage ? val[P_THRU] : val[P_IN]) / 10; s.output = (stage ? val[P_OUT2] : val[P_OUTK]) / 10;
    s.attack = attOf(stage ? val[P_ATT2] : val[P_ATT]); s.release = relOf(stage ? val[P_REL2] : val[P_REL]); s.ratio = ix(val[P_RATIO], 5); s.rvar = rvarOf(val[P_RVAR]);
    s.hpf = val[P_HPF] > 0.5; s.hpfF = hpfOf(val[P_HPFF]); s.taper = ix(val[P_TAPER], 2); return s; }
  Setting target() const { return setting(0); }
  bool sameTarget(const Amp *a) const { return Amp::sameAll(a->c[0].cur, setting(0)) && Amp::sameAll(a->c[1].cur, setting(1)); }
  void applyTo(Amp *a, bool snap = false) const { if (!a) return; a->vin = val[P_VIN] / 1000; a->stack = val[P_STACK] > 0.5; a->dry = potTaper(std::max(0.0, std::min(1.0, val[P_DRY] / 10.0)), 0); a->setTarget(setting(0), setting(1)); if (snap) a->snap(); }
  void joinWorker() { std::lock_guard<std::mutex> lk(wm); cancelJobs = true; if (worker.joinable()) worker.join(); cancelJobs = false; building = false; if (Pend *q = pending.exchange(nullptr)) { delete q->a; delete q->proto; delete q; }
    trash.freeAll(); if (swapQ) { delete swapQ->a; delete swapQ->proto; delete swapQ; swapQ = nullptr; } fade = tsfx::Fade(); swHold = false;
    if (Pend *q = protoNew.exchange(nullptr)) { delete q->a; delete q->proto; delete q; } resettleReq = false; resettling = false; protoValsOK = false; seenFor = 0; }   // nur bei stehendem Audio-Faden (activate, deactivate, destroy)
};
static Plugin *P(const clap_plugin_t *p) { return (Plugin*)p->plugin_data; }

// ---- Parameter ----
static uint32_t par_count(const clap_plugin_t *) { return P_COUNT; }
static bool par_info(const clap_plugin_t *, uint32_t i, clap_param_info_t *info) {
  if (i >= P_COUNT) return false; const PDef &d = PD[i]; std::memset(info, 0, sizeof *info); info->id = i;
  info->flags = CLAP_PARAM_IS_AUTOMATABLE | (d.names ? CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_ENUM : 0);
  info->min_value = d.lo; info->max_value = d.hi; info->default_value = d.def; std::snprintf(info->name, sizeof info->name, "%s", d.name); std::snprintf(info->module, sizeof info->module, "%s", "AmpFett 76"); return true; }
static bool par_value(const clap_plugin_t *p, clap_id id, double *out) { if (id >= P_COUNT) return false; *out = P(p)->val[id]; return true; }
static bool par_v2t(const clap_plugin_t *, clap_id id, double v, char *buf, uint32_t n) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id];
  if (d.names) { int k = (int)std::lround(v); if (k < 0) k = 0; if (k >= d.nn) k = d.nn - 1; std::snprintf(buf, n, "%s", d.names[k]); }
  else if (id == P_OUT) std::snprintf(buf, n, "%+.1f dB", v); else if (id == P_VIN) tsin::hostText(buf, (int)n, v); else if ((id == P_ATT || id == P_ATT2) && v < 0.5) std::snprintf(buf, n, "Off");
  else if (id == P_RVAR) std::snprintf(buf, n, "%.1f:1", v); else if (id == P_HPFF) std::snprintf(buf, n, "%.0f Hz", v); else std::snprintf(buf, n, "%.1f", v);
  return true; }
static bool par_t2v(const clap_plugin_t *, clap_id id, const char *txt, double *out) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id];
  if (d.names) { for (int k = 0; k < d.nn; k++) if (std::strncmp(txt, d.names[k], std::strlen(d.names[k])) == 0) { *out = k; return true; } }
  if ((id == P_ATT || id == P_ATT2) && std::strncmp(txt, "Off", 3) == 0) { *out = 0; return true; }   // Anzeige „Off“ (par_v2t) zurück
  *out = tsnum::parse(txt); return std::isfinite(*out); }
static void apply_events(Plugin *pl, const clap_input_events_t *in) {
  if (!in) return; uint32_t n = in->size(in);
  for (uint32_t i = 0; i < n; i++) { const clap_event_header_t *h = in->get(in, i);
    if (h->space_id != CLAP_CORE_EVENT_SPACE_ID) continue;
    if (h->type == CLAP_EVENT_PARAM_VALUE) { const clap_event_param_value_t *e = (const clap_event_param_value_t*)h; if (e->param_id < P_COUNT && std::isfinite(e->value)) { pl->val[e->param_id].store(std::max(PD[e->param_id].lo, std::min(PD[e->param_id].hi, e->value))); pl->dirty = true; } } }
}
static void emit_gui(Plugin *pl, const clap_output_events_t *out) {
  std::lock_guard<std::mutex> lk(pl->qm);
  while (!pl->guiQ.empty()) { auto q = pl->guiQ.front(); pl->guiQ.pop_front(); if (!out) continue;
    if (q.kind) { clap_event_param_gesture_t g{}; g.header.size = sizeof g; g.header.type = q.kind == 1 ? CLAP_EVENT_PARAM_GESTURE_BEGIN : CLAP_EVENT_PARAM_GESTURE_END; g.header.space_id = CLAP_CORE_EVENT_SPACE_ID; g.param_id = q.id; out->try_push(out, &g.header); continue; }
    clap_event_param_value_t e{}; e.header.size = sizeof e; e.header.type = CLAP_EVENT_PARAM_VALUE; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID; e.param_id = q.id; e.value = q.v; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; out->try_push(out, &e.header); }
}
static void ask_main(Plugin *pl) { if (!pl->cbAsked.exchange(true)) pl->host->request_callback(pl->host); }
static void par_flush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out) { Plugin *pl = P(p); apply_events(pl, in); emit_gui(pl, out); if (pl->active && pl->cfgWant() != pl->cfgAct) ask_main(pl); }
static const clap_plugin_params_t EXT_PARAMS = {par_count, par_info, par_value, par_v2t, par_t2v, par_flush};

// ---- Audio-Ports ----
static uint32_t ap_count(const clap_plugin_t *, bool) { return 1; }
static bool ap_get(const clap_plugin_t *p, uint32_t i, bool is_input, clap_audio_port_info_t *info) { return portInfo(P(p)->ports, i, is_input, info); }
static bool cap_can(const clap_plugin_t *, const clap_audio_port_configuration_request *r, uint32_t n) { return portReqOk(r, n); }
static bool cap_apply(const clap_plugin_t *p, const clap_audio_port_configuration_request *r, uint32_t n) { if (!portReqOk(r, n)) return false; portApply(P(p)->ports, r, n); return true; }   // nur im deaktivierten Zustand (CLAP)
static const clap_plugin_configurable_audio_ports_t EXT_CAP = {cap_can, cap_apply};
static const clap_plugin_audio_ports_t EXT_PORTS = {ap_count, ap_get};

// ---- Zustand ----
static bool st_save(const clap_plugin_t *p, const clap_ostream_t *s) { char buf[1024]; int len = 0; for (int i = 0; i < P_COUNT; i++) len += std::snprintf(buf + len, sizeof buf - len, "%d=%.17g\n", i, P(p)->val[i].load());
  len += tsin::saveLine(buf + len, (int)sizeof buf - len, P(p)->ain.pk.load()); tsnum::fixDot(buf, len); int done = 0; while (done < len) { int64_t w = s->write(s, buf + done, len - done); if (w <= 0) return false; done += (int)w; } return true; }
// Nach dem Laden des Zustands (ab 2026-11-27): dem Host melden, dass sich Parameterwerte geändert haben (CLAP_PARAM_RESCAN_VALUES) – sonst zeigt er
// bis zur nächsten Änderung die alten Werte (clap-validator state-reproducibility-*); clap-wrapper gibt das an VST3 als kParamValuesChanged weiter
static void rescanValues(Plugin *pl) { auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp && hp->rescan) hp->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES); }
static bool st_load(const clap_plugin_t *p, const clap_istream_t *s) { std::string all; char buf[256]; while (true) { int64_t r = s->read(s, buf, sizeof buf); if (r <= 0) break; all.append(buf, (size_t)r); if (all.size() > 65536) return false; }
  if (all.empty()) return false;   // leerer Zustand (ab 2026-11-27): nichts laden, Fehler melden (clap-validator state-invalid-empty)
  bool seen[P_COUNT] = {}; P(p)->ain.pk = 0;
  size_t pos = 0; while (pos < all.size()) { size_t e = all.find('\n', pos); if (e == std::string::npos) e = all.size(); std::string line = all.substr(pos, e - pos); pos = e + 1;
    size_t q = line.find('='); if (q == std::string::npos) continue; int id = std::atoi(line.substr(0, q).c_str()); double v = tsnum::parse(line.substr(q + 1).c_str()); if (id == tsin::STATE_ID) { P(p)->ain.pk = tsin::clampPk(v); continue; } if (id >= 0 && id < P_COUNT && std::isfinite(v)) { P(p)->val[id].store(std::max(PD[id].lo, std::min(PD[id].hi, v))); seen[id] = true; } }
  for (int i = 0; i < P_COUNT; i++) if (!seen[i]) P(p)->val[i].store(PD[i].def);
  Plugin *pl = P(p); pl->dirty = true; if (pl->active && pl->cfgWant() != pl->cfgAct) ask_main(pl); rescanValues(P(p)); return true; }
static const clap_plugin_state_t EXT_STATE = {st_save, st_load};

// ---- Plugin ----
// Hauptfaden (activate): Kerne aus dem eingeschwungenen Vorrat; reset im Audio-Faden kopiert nur noch proto
static void newEngines(Plugin *pl, int cfg) { delete pl->eng; delete pl->eng2; delete pl->proto; pl->proto = newAmp(pl->fs, cfg); pl->eng = new Amp(*pl->proto); pl->eng2 = new Amp(*pl->proto); pl->cfgAct = cfg; pl->dirty = true; pl->monoOK = true; pl->eng2Stale = true; pl->quiet = 0; pl->sleeping = false; pl->fresh = true; pl->lastEnd = {}; }
static bool pl_init(const clap_plugin_t *) { return true; }
static void pl_destroy(const clap_plugin_t *p) { Plugin *pl = P(p); pl->joinWorker();
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  { auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId != CLAP_INVALID_ID) { ht->unregister_timer(pl->host, pl->timerId); pl->timerId = CLAP_INVALID_ID; } }   // Host ohne gui.destroy: Takt nicht auf ein gelöschtes Plugin laufen lassen
#endif
#ifndef TS_NO_GUI
  { TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) { pl->gui->destroy(); delete pl->gui; pl->gui = nullptr; }
#ifndef TS_OWNVIEW
  tsx::close(pl->dpy); pl->dpy = nullptr;
#endif
  }
#endif
  delete pl->eng; delete pl->eng2; delete pl->proto; delete pl; }
static bool pl_activate(const clap_plugin_t *p, double sr, uint32_t, uint32_t maxf) { Plugin *pl = P(p); pl->joinWorker(); pl->fs = sr; newEngines(pl, pl->cfgWant()); pl->mono.assign(maxf + 16, 0); pl->mono2.assign(maxf + 16, 0); pl->active = true; return true; }
static void pl_deactivate(const clap_plugin_t *p) { Plugin *pl = P(p); pl->active = false; pl->joinWorker(); delete pl->eng; pl->eng = nullptr; delete pl->eng2; pl->eng2 = nullptr; delete pl->proto; pl->proto = nullptr; }
static bool pl_start(const clap_plugin_t *p) { P(p)->fresh = true; return true; }   // REAPER: FX wieder eingeschaltet
static void pl_stop(const clap_plugin_t *) {}
static void pl_reset(const clap_plugin_t *p) { P(p)->fresh = true; }   // Audio-Faden: Neubeginn beim nächsten process
static void zeroOut(const clap_process_t *pr) { for (uint32_t k = 0; k < pr->audio_outputs_count; k++) { clap_audio_buffer_t &o = pr->audio_outputs[k]; for (uint32_t c = 0; c < o.channel_count; c++) { if (o.data32) std::memset(o.data32[c], 0, pr->frames_count * sizeof(float)); else if (o.data64) std::memset(o.data64[c], 0, pr->frames_count * sizeof(double)); } } }
static clap_process_status pl_process_impl(const clap_plugin_t *p, const clap_process_t *pr) {
  Plugin *pl = P(p); apply_events(pl, pr->in_events); emit_gui(pl, pr->out_events);
  if (!pl->eng) { zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  uint32_t n = pr->frames_count; if (pr->audio_inputs_count < 1 || pr->audio_outputs_count < 1) { zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  if (n == 0) return CLAP_PROCESS_CONTINUE;   // nur Ereignisse (sonst Last = 0/0)
  const clap_audio_buffer_t &in = pr->audio_inputs[0]; clap_audio_buffer_t &out = pr->audio_outputs[0];
  if (pl->mono.size() < n) { pl->mono.assign(n + 16, 0); pl->mono2.assign(n + 16, 0); }
  float *m = pl->mono.data(), *m2 = pl->mono2.data(); bool stereo = in.channel_count > 1 && out.channel_count > 1;
  // fertig eingeschwungener Kern mit neuer Überabtastung
  // fertig eingeschwungener Kern (neue Überabtastung/Schaltung): alter Kern 3 ms ausblenden, dann tauschen und einblenden; der alte geht in den Papierkorb (swapfade.hpp)
  if (!pl->swapQ && !pl->swHold) if (Pend *q = pl->pending.exchange(nullptr)) { if (q->a->cfg == pl->cfgWant()) { pl->swapQ = q; pl->fade.start(-1, pl->fs); } else { pl->trash.push(q); pl->building = false; ask_main(pl); } }   // inzwischen anders gewählt: weg damit, neu anstoßen
  if (pl->swapQ && (pl->fade.outDone() || pl->fresh.load())) { Pend *q = pl->swapQ; pl->swapQ = nullptr; std::swap(pl->eng, q->a); std::swap(pl->proto, q->proto); pl->protoVals = q->vals; pl->protoValsOK = true; pl->trash.push(q);
    pl->cfgAct = pl->eng->cfg; pl->eng2Stale = true; pl->monoOK = true; pl->dirty = true; pl->quiet = 0; pl->building = false; pl->fade.start(1, pl->fs); ask_main(pl); }   // Hauptfaden: Papierkorb leeren, ggf. weitere Wahl bauen
  // neuer Ruhezustand auf den aktuellen Stellungen aus dem Hilfsfaden; sonst nach 0,5 s unveränderter, abweichender Stellungen anfordern
  if (Pend *q = pl->protoNew.exchange(nullptr)) { if (q->cfg == pl->cfgAct && q->vals == pl->circuitVals()) { std::swap(pl->proto, q->proto); pl->protoVals = q->vals; pl->protoValsOK = true; } pl->trash.push(q); pl->resettling = false; pl->building = false; ask_main(pl); }
  else if (pl->proto && !pl->swapQ && !pl->building && !pl->resettling) { auto cv = pl->circuitVals(); if (!pl->sameTarget(pl->proto)) {
      if (cv != pl->seenVals) { pl->seenVals = cv; pl->seenFor = 0; } else if ((pl->seenFor += n) >= (long)(0.5 * pl->fs)) { pl->seenFor = 0; pl->resettling = true; pl->resettleReq = true; ask_main(pl); } } }
  // Neubeginn: eingeschwungener Ruhezustand (wie ein Verstärker, der während der Pause still weiterlief), Regler und Schalter sofort am Ziel.
  // Auslöser: activate, start_processing, reset oder eine Pause zwischen zwei Aufrufen von über 0,2 s (bzw. drei Blocklängen) (FX aus und wieder an, ohne dass der Host es meldet).
  // steady_time taugt dafür nicht: clap-wrapper (VST3, AU) liefert dort die Projektposition, die bei stehendem Transport steht und bei Schleifen springt.
  { auto now = std::chrono::steady_clock::now(); double gap = std::chrono::duration<double>(now - pl->lastEnd).count();
    if (pl->lastEnd.time_since_epoch().count() && gap > std::max(0.2, 3.0 * n / pl->fs) && !pl->sleeping) pl->fresh = true; }   // große Puffer: erst ab dreifacher Blockdauer; im Schlaf darf der Host aussetzen (ab 1.14 wie Laney: kein Neubeginn)
  if (pl->fresh.exchange(false) && pl->proto) { *pl->eng = *pl->proto; bool at = pl->sameTarget(pl->proto); pl->applyTo(pl->eng, !at); pl->dirty = false; pl->fade = tsfx::Fade(); pl->swHold = false; pl->swTake(); if (!at) pl->fade.start(1, pl->fs, 0.15);   // Ruhezustand noch nicht auf diesen Stellungen: Einschwingen 150 ms einblenden   // nur der erste Kern; der zweite wird bei Bedarf von ihm kopiert (eng2Stale)
    pl->monoOK = true; pl->eng2Stale = true; pl->quiet = 0; pl->sleeping = false; pl->outg = std::pow(10, pl->val[P_OUT] / 20); pl->outCur = -1; }
  // Schalter umgelegt (läuft, kein anderes Blenden): erst 3 ms ausblenden, umgeschaltet wird im Block an der Stelle, an der es still ist
  if (pl->dirty.exchange(false)) { if (!pl->swHold && pl->fade.dir == 0 && pl->outCur >= 0 && !pl->sleeping && pl->swDiff()) { pl->swHold = true; pl->fade.start(-1, pl->fs); }
    if (!pl->swHold) { pl->swTake(); pl->applyTo(pl->eng); if (!pl->eng2Stale) pl->applyTo(pl->eng2); } pl->outg = std::pow(10, pl->val[P_OUT] / 20); pl->quiet = 0; if (pl->cfgWant() != pl->cfgAct) ask_main(pl); }
  auto t0 = std::chrono::steady_clock::now();
  for (uint32_t i = 0; i < n; i++) { double x = 0, x2 = 0; if (in.channel_count > 0 && in.data32) { x = in.data32[0][i]; x2 = in.channel_count > 1 ? in.data32[1][i] : x; } else if (in.channel_count > 0 && in.data64) { x = in.data64[0][i]; x2 = in.channel_count > 1 ? in.data64[1][i] : x; } m[i] = (float)x; m2[i] = (float)x2; }
  // gleiche Kanäle (Mono-Spur auf Stereo): einmal rechnen; unterscheiden sie sich, übernimmt der zweite Kern den Zustand des ersten
  bool same = stereo && std::memcmp(m, m2, n * sizeof(float)) == 0;
  if (!stereo) { pl->monoOK = true; pl->eng2Stale = true; }
  if (stereo && !same) { pl->monoOK = false; if (pl->eng2Stale) { *pl->eng2 = *pl->eng; pl->eng2Stale = false; } }
  bool dual = stereo && !(same && pl->monoOK);
  float inPk = 0; for (uint32_t i = 0; i < n; i++) inPk = std::max(inPk, std::max(std::fabs(m[i]), std::fabs(m2[i])));
  if (pl->sleeping && inPk >= 1e-6f) { pl->sleeping = false; pl->quiet = 0; }   // Aufwachen: Kern rechnet vom angehaltenen Ruhezustand weiter
  if (pl->sleeping) { for (uint32_t c = 0; c < out.channel_count; c++) { if (out.data32) std::memset(out.data32[c], 0, n * sizeof(float)); else if (out.data64) std::memset(out.data64[c], 0, n * sizeof(double)); }
    return CLAP_PROCESS_CONTINUE; }
  if (pl->val[P_INREF].load() < 0.5) pl->ain.apply(m, stereo ? m2 : nullptr, n);   // Eingangsbezug: gemerkte Spitze = eingestellte mV (autoin.hpp)
  // Ausgang wieder auf den Bezug des Eingangs: der Kern liefert Volt / vin; ohne Regelung gleicher Pegel wie am Eingang bei gleicher Verstärkung (die gemerkte Spitze wird zurückgerechnet)
  double back = pl->val[P_INREF].load() < 0.5 ? std::max(pl->ain.pk.load(), tsin::FLOOR) : 1.0;
  auto run = [&](uint32_t o, uint32_t len) { if (!len) return; pl->eng->process(m + o, (int)len); if (dual) pl->eng2->process(m2 + o, (int)len); };
  uint32_t cut = pl->swHold ? (uint32_t)std::max(0, std::min((int)n, pl->fade.len - pl->fade.pos)) : n; int swAt = -1;   // cut: hier ist das Ausblenden fertig
  run(0, cut);
  if (pl->swHold && cut < n) { pl->swHold = false; swAt = (int)cut; pl->swTake(); pl->applyTo(pl->eng); if (!pl->eng2Stale) pl->applyTo(pl->eng2); }   // still: jetzt umschalten, ab swAt einblenden
  run(cut, n - cut);
  if (dual) {
    if (same) { bool eq = true; for (uint32_t i = 0; i < n; i++) if (std::fabs(m[i] - m2[i]) > 1e-7f) { eq = false; break; } if (eq) { pl->monoOK = true; pl->eng2Stale = true; } } }
  else if (stereo) std::memcpy(m2, m, n * sizeof(float));
  double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), ratio = dt / (n / pl->fs); pl->load = pl->load * 0.9 + ratio * 0.1;
  double outPk = 0; for (uint32_t i = 0; i < n; i++) outPk = std::max(outPk, std::max(std::fabs((double)m[i]), stereo ? std::fabs((double)m2[i]) : 0.0));
  { double g = pl->outCur < 0 ? pl->outg : pl->outCur, gt = pl->outg, k = 1 - std::exp(-1.0 / (0.02 * pl->fs));
    for (uint32_t i = 0; i < n; i++) { if ((int)i == swAt) pl->fade.start(1, pl->fs, 0.004, (int)LATENCY); g += (gt - g) * k; double gf = g * pl->fade.next() * back; m[i] = (float)(m[i] * gf); if (stereo) m2[i] = (float)(m2[i] * gf); } pl->outCur = g; }
  for (uint32_t c = 0; c < out.channel_count; c++) { const float *src = (c == 1 && stereo) ? m2 : m; if (out.data32) for (uint32_t i = 0; i < n; i++) out.data32[c][i] = src[i]; else if (out.data64) for (uint32_t i = 0; i < n; i++) out.data64[c][i] = src[i]; }
  // Anzeigen: 60-mal je Sekunde GR je Stufe (Spitze; bei zwei Kanälen die größere) und Ausgang eff. (Volt am Übertrager)
  if ((pl->pkCnt += n) >= pl->fs / 60) { pl->pkCnt = 0; double g[2], g2[2], pk, rms, pk2, rms2; pl->eng->takeGR(g); pl->eng->takeOut(&pk, &rms);
    if (dual) { pl->eng2->takeGR(g2); pl->eng2->takeOut(&pk2, &rms2); g[0] = std::max(g[0], g2[0]); g[1] = std::max(g[1], g2[1]); rms = std::max(rms, rms2); }
    pl->grA = g[0]; pl->grB = g[1]; pl->outRms = rms;
    { std::unique_lock<std::mutex> lk(pl->hm, std::try_to_lock); if (lk.owns_lock()) { pl->histA.push_back(g[0]); pl->histB.push_back(g[1]); if (pl->histA.size() > 600) { pl->histA.erase(pl->histA.begin(), pl->histA.begin() + 300); pl->histB.erase(pl->histB.begin(), pl->histB.begin() + 300); } } } }
  // Schlafen: Eingang still (< −120 dBFS) und Ausgang fast still (< −70 dBFS) für 2 s; der Kern wird dann angehalten
  // Ab Laney 3.38 / Yamaha 1.17 / AmpFett 1.17 / GK 1.2 / G100 1.5 / B100-III 1.2 / SVT-CL 1.2 nur noch intern: Rückgabe CONTINUE statt SLEEP. REAPER rief das Plugin nach SLEEP
  // bei Live-Eingang (Spur scharf, Transport steht) erst nach einem Druck auf Play wieder auf; der Schlaf kostet so nur die Prüfung des Eingangs.
  if (inPk < 1e-6f && outPk < 3e-4 && !pl->building) pl->quiet += n; else pl->quiet = 0;
  if (pl->quiet >= (long)(2 * pl->fs)) { if (!pl->sleeping) { pl->sleeping = true; pl->load = 0; pl->grA = 0; pl->grB = 0; pl->outRms = 0; } return CLAP_PROCESS_CONTINUE; }
  return CLAP_PROCESS_CONTINUE;
}
static clap_process_status pl_process(const clap_plugin_t *p, const clap_process_t *pr) {
  DenormGuard dg; clap_process_status r;
  try { r = pl_process_impl(p, pr); } catch (...) { zeroOut(pr); r = CLAP_PROCESS_CONTINUE; }
  P(p)->lastEnd = std::chrono::steady_clock::now();   // Ende des Aufrufs: Maß für Pausen des Hosts
  return r; }
// Hauptfaden (vom Host nach request_callback): neuen Kern für die gewählte Überabtastung im Hilfsfaden einschwingen lassen
// Sperre wm: pl_main kann vom Host und von der Oberfläche kommen (VST3: Timer evtl. aus einem Hilfsfaden), nie zwei Hilfsfäden zugleich
static void pl_main(const clap_plugin_t *p) { Plugin *pl = P(p); pl->cbAsked = false; pl->trash.freeAll(); std::lock_guard<std::mutex> lk(pl->wm); if (!pl->active) return; int want = pl->cfgWant();
  if (pl->building) return; if (want == pl->cfgAct) { if (!pl->resettleReq.exchange(false)) return;   // nur Ruhezustand auf den aktuellen Stellungen neu einschwingen
    if (pl->worker.joinable()) pl->worker.join(); pl->building = true; double fs = pl->fs;
    try { pl->worker = std::thread([pl, fs, want]() { DenormGuard dg; Amp *a = nullptr;
        try { a = newAmp(fs, want, &pl->cancelJobs); if (a) { auto cv = pl->circuitVals(); pl->applyTo(a); a->resettle(1.5, &pl->cancelJobs);
            if (!pl->cancelJobs) { Pend *q = new Pend{nullptr, a}; a = nullptr; q->vals = cv; q->cfg = want; if (Pend *old = pl->protoNew.exchange(q)) { delete old->a; delete old->proto; delete old; } return; } } } catch (...) {}
        delete a; pl->resettling = false; pl->building = false; });   // abgebrochen/gescheitert: Audio-Faden fragt später neu an
    } catch (...) { pl->resettling = false; pl->building = false; } return; }
  if (pl->worker.joinable()) pl->worker.join();
  pl->building = true; double fs = pl->fs;
  try {
  pl->worker = std::thread([pl, fs, want]() { DenormGuard dg; Pend *q = nullptr;
    try { Amp *a = newAmp(fs, want, &pl->cancelJobs); if (!a) { pl->building = false; return; } auto cv = pl->circuitVals(); pl->applyTo(a); a->resettle(1.5, &pl->cancelJobs); if (pl->cancelJobs) { delete a; pl->building = false; return; }
      q = new Pend{a, nullptr}; q->proto = new Amp(*q->a); q->vals = cv; q->cfg = want; } catch (...) { if (q) { delete q->a; delete q; } q = nullptr; pl->building = false; return; }
    if (Pend *old = pl->pending.exchange(q)) { delete old->a; delete old->proto; delete old; } });
  } catch (...) { pl->building = false; } }
#ifndef TS_NO_GUI
static void gui_tick(Plugin *pl);
static void gui_setp(Plugin *pl, int id, double v) { if (!std::isfinite(v)) return; v = std::max(PD[id].lo, std::min(PD[id].hi, v)); if (pl->val[id].load() == v) return; pl->val[id].store(v); pl->dirty = true;
  { std::lock_guard<std::mutex> lk(pl->qm); bool g = pl->gestId == id; if (!g) pl->guiQ.push_back({id, 0, 1}); pl->guiQ.push_back({id, v, 0}); if (!g) pl->guiQ.push_back({id, 0, 2}); }
  auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp) hp->request_flush(pl->host);
}
static void gui_gesture(Plugin *pl, int id, bool begin) { if (id < 0 || id >= P_COUNT) return;
  { std::lock_guard<std::mutex> lk(pl->qm); if (begin) { if (pl->gestId >= 0) pl->guiQ.push_back({pl->gestId, 0, 2}); pl->gestId = id; pl->guiQ.push_back({id, 0, 1}); } else if (pl->gestId == id) { pl->gestId = -1; pl->guiQ.push_back({id, 0, 2}); } else return; }
  auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp) hp->request_flush(pl->host); }
static bool g_supported(const clap_plugin_t *, const char *api, bool floating) { return !std::strcmp(api, TS_WINAPI) && !floating; }
static bool g_preferred(const clap_plugin_t *, const char **api, bool *floating) { *api = TS_WINAPI; *floating = false; return true; }
static bool g_create(const clap_plugin_t *p, const char *api, bool floating) { Plugin *pl = P(p); TSX_GUARD; if (std::strcmp(api, TS_WINAPI) || floating) return false;
  { std::lock_guard<std::recursive_mutex> glk(pl->gm);
#ifndef TS_OWNVIEW
  if (!pl->dpy) pl->dpy = tsx::open(); if (!pl->dpy) return false;
#endif
  if (!pl->gui) { pl->gui = new u76gui::Gui(); pl->gui->getP = [pl](int i) { return pl->val[i].load(); }; pl->gui->setP = [pl](int i, double v) { gui_setp(pl, i, v); }; pl->gui->resetPeak = [pl]() { pl->ain.requestReset(); }; pl->gui->gesture = [pl](int i, bool b) { gui_gesture(pl, i, b); }; pl->gui->diag = [pl]() { return pl->diagTxt; }; }
  pl->guiH = pl->guiW * u76gui::TOTALH / u76gui::FW;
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
static void upd_diag(Plugin *pl) { char b[160]; std::snprintf(b, sizeof b, "CPU %.0f %% of one core · %.0f Hz%s", pl->load.load() * 100, pl->fs, pl->sleeping ? " · idle (silent input)" : ""); { const char *m = std::strstr(b, " · "); std::string mode = m ? m : "";   // CPU-Wert höchstens zweimal je Sekunde neu (jede Änderung zeichnet das Fenster neu), Modus sofort
    if (++pl->diagCnt < 15 && mode == pl->diagMode && !pl->diagTxt.empty()) return; pl->diagCnt = 0; pl->diagMode = mode; pl->diagTxt = b; } }
// Oberflächentakt (etwa 30 je Sekunde): GR-Verlauf übernehmen, VU-Nadel mit Ballistik (300 ms Anstieg, gleich schneller Rücklauf)
static void gui_tick(Plugin *pl) { std::unique_lock<std::recursive_mutex> glk(pl->gm, std::try_to_lock); if (!glk.owns_lock() || !pl->gui) return; pl->gui->inPk = tsin::pkDb(pl->ain.pk.load()); upd_diag(pl);
  u76gui::Gui &g = *pl->gui; g.meterOn = pl->active && !pl->sleeping; g.gr = pl->grA.load(); g.gr2 = pl->grB.load();
  { std::lock_guard<std::mutex> lk(pl->hm); for (size_t i = 0; i < pl->histA.size(); i++) { g.hist.push_back(pl->histA[i]); g.hist2.push_back(pl->histB[i]); } pl->histA.clear(); pl->histB.clear(); }
  if (!g.meterOn) { g.hist.push_back(0); g.hist2.push_back(0); }
  while ((int)g.hist.size() > u76gui::NF) g.hist.erase(g.hist.begin()); while ((int)g.hist2.size() > u76gui::NF) g.hist2.erase(g.hist2.begin());
  int m = (int)std::lround(pl->val[P_METER].load()); double tgt = m == 0 ? -g.gr : m == 3 ? -40 : 20 * std::log10(std::max(1e-6, pl->outRms.load()) / 0.775) - (m == 1 ? 8 : 4);
  if (!g.meterOn) tgt = m == 0 ? 0 : -25; tgt = std::max(-26.0, std::min(5.0, tgt)); g.needle += (tgt - g.needle) * (1 - std::exp(-0.033 / 0.065)); }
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
static bool g_resize_hints(const clap_plugin_t *, clap_gui_resize_hints_t *h) { h->can_resize_horizontally = true; h->can_resize_vertically = true; h->preserve_aspect_ratio = true; h->aspect_ratio_width = (uint32_t)u76gui::FW; h->aspect_ratio_height = (uint32_t)u76gui::TOTALH; return true; }
static bool g_adjust_size(const clap_plugin_t *p, uint32_t *w, uint32_t *h) { double ww = std::max(700.0 * gscale(p), std::min(2600.0 * gscale(p), (double)*w)); *w = (uint32_t)std::lround(ww); *h = (uint32_t)std::lround(ww * u76gui::TOTALH / u76gui::FW); return true; }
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
static uint32_t g_latency(const clap_plugin_t *) { return LATENCY; }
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
static const char *FEATURES[] = {CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_COMPRESSOR, CLAP_PLUGIN_FEATURE_LIMITER, CLAP_PLUGIN_FEATURE_STEREO, nullptr};
static const clap_plugin_descriptor_t DESC = {CLAP_VERSION_INIT, "de.tonestack.ampfett-76", "AmpFett 76 (after UREI 1176LN)", "tonestack", "", "", "", TS_VERSION, "FET limiting amplifier after the UREI 1176LN schematic (every transistor and the FET computed): input, output, attack, release, ratio 4/8/12/20 and all buttons; extensions after Origin Effects Cali76: variable ratio, dry blend, sidechain high-pass, second stage", FEATURES};
static const clap_plugin_t *create(const clap_plugin_factory_t *, const clap_host_t *host, const char *id) {
  if (std::strcmp(id, DESC.id)) return nullptr; Plugin *pl = new Plugin(); pl->host = host; for (int i = 0; i < P_COUNT; i++) pl->val[i].store(PD[i].def);
  pl->plug = {&DESC, pl, pl_init, pl_destroy, pl_activate, pl_deactivate, pl_start, pl_stop, pl_reset, pl_process, pl_ext, pl_main}; return &pl->plug; }
static uint32_t fac_count(const clap_plugin_factory_t *) { return 1; }
static const clap_plugin_descriptor_t *fac_desc(const clap_plugin_factory_t *, uint32_t i) { return i == 0 ? &DESC : nullptr; }
static const clap_plugin_factory_t FACTORY = {fac_count, fac_desc, create};
static bool entry_init(const char *) { return true; } static void entry_deinit() {}
static const void *entry_factory(const char *id) { return std::strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &FACTORY; }
#ifdef TONESTACK_CLAP_FIRST
extern "C" bool u76_entry_init(const char *p) { return entry_init(p); }
extern "C" void u76_entry_deinit() { entry_deinit(); }
extern "C" const void *u76_entry_factory(const char *id) { return entry_factory(id); }
#else
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, entry_init, entry_deinit, entry_factory};
#endif
