// Wisent Echoreck: Röhren-Echogerät mit Magnettrommel nach dem Schaltplan des Binson Echorec PE 603 T (wisent_core.hpp, docs/wisent/SCHALTPLAN.md)
// als CLAP-Plugin (Linux x86-64; auf dem Mac über clap-wrapper als VST3/Audio Unit). Eingang mono (bei Stereo der Mittelwert der Kanäle), Ausgang mono auf beiden Kanälen.
// Latenz: 3 Abtastwerte bis 48 kHz (Halbbänder der 2-fach-Überabtastung), ab 88,2 kHz 0, ab 176,4 kHz 8, ab 352,8 kHz 22 (Sammeln und Halbbänder).
#include "clap-1.2.2/include/clap/clap.h"
#define TS_VERSION "1.10"   // Plugin-Version: Deskriptor, Oberfläche, Paketnamen
#include "wisent_core.hpp"
#include "platform.hpp"
#include "numtext.hpp"
#include "ports.hpp"
#ifndef TS_NO_GUI
#include "wisentgui.hpp"
#else
namespace wisentgui { struct Gui; enum { P_INPUT, P_SWELL, P_VOLUME, P_BASS, P_TREBLE, P_MODE, P_OUT1, P_FB1 = P_OUT1 + 4, P_LEVEL = P_FB1 + 4, P_OUTDB, P_MAINS, P_DRY, P_SPEED, P_WOB, P_H1, P_H2, P_H3, P_H4, P_LINK, P_COUNT }; }
#endif
#include <array>
#include <deque>
#include <chrono>
#include <cstdio>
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
using namespace wisentgui;
struct PDef { const char *name; double lo, hi, def; const char *const *names; int nn; };
static const char *N_ONOFF[] = {"Off", "On"};
static const char *N_MODE[] = {"Echo", "Repeat", "Swell"};
static const char *N_MAINS[] = {"50 Hz", "60 Hz"};
static const PDef PD[P_COUNT] = { {"Input", 0, 10, 2.5, 0, 0}, {"Length of swell", 0, 10, 5, 0, 0}, {"Volume", 0, 10, 10, 0, 0}, {"Bass", 0, 10, 5, 0, 0}, {"Treble", 0, 10, 5, 0, 0},
  {"Mode", 0, 2, 1, N_MODE, 3}, {"Playback head 1", 0, 1, 0, N_ONOFF, 2}, {"Playback head 2", 0, 1, 1, N_ONOFF, 2}, {"Playback head 3", 0, 1, 0, N_ONOFF, 2}, {"Playback head 4", 0, 1, 0, N_ONOFF, 2},
  {"Feedback head 1", 0, 1, 0, N_ONOFF, 2}, {"Feedback head 2", 0, 1, 1, N_ONOFF, 2}, {"Feedback head 3", 0, 1, 0, N_ONOFF, 2}, {"Feedback head 4", 0, 1, 0, N_ONOFF, 2},
  {"Level (mV at 0 dBFS)", 20, 2000, 200, 0, 0}, {"Output (dB)", -24, 24, 0, 0, 0}, {"Mains (drum speed)", 0, 1, 0, N_MAINS, 2},
  {"Dry (trimmer TD)", 0, 10, 8.7, 0, 0}, {"Varispeed (mod)", 0.25, 2, 1, 0, 0},   // 1.1: hinten angehängt (gespeicherte Projekte von 1.0 bleiben gültig)
  {"Wobble (worn drum)", 0, 10, 0, 0, 0},   // 1.2: Taumeln der Scheibe (Verschleiß), hinten angehängt; ab 1.4 leiert die Trommel dabei auch
  // 1.4: Lage der vier Wiedergabeköpfe (Modell), als Verzögerung in ms bei 50 Hz ohne Varispeed; Original 74,4 / 148,8 / 223,2 / 297,6 ms
  {"Head 1 position (ms at 50 Hz)", wisent::Core::HEAD_MIN, wisent::Core::HEAD_MAX, wisent::Core::HEAD_MS0 * 1, 0, 0}, {"Head 2 position (ms at 50 Hz)", wisent::Core::HEAD_MIN, wisent::Core::HEAD_MAX, wisent::Core::HEAD_MS0 * 2, 0, 0},
  {"Head 3 position (ms at 50 Hz)", wisent::Core::HEAD_MIN, wisent::Core::HEAD_MAX, wisent::Core::HEAD_MS0 * 3, 0, 0}, {"Head 4 position (ms at 50 Hz)", wisent::Core::HEAD_MIN, wisent::Core::HEAD_MAX, wisent::Core::HEAD_MS0 * 4, 0, 0},
  // 1.5: LINK – auf der Oberfläche drehen die Kopfknöpfe gemeinsam im Verhältnis (ohne Wirkung auf den Klang; Automation einzelner Köpfe bleibt einzeln)
  {"Head link (heads move together)", 0, 1, 0, N_ONOFF, 2} };

struct Plugin {
  PortCfg ports;
  clap_plugin_t plug; const clap_host_t *host; double fs = 48000; wisent::Core *core = nullptr; std::atomic<double> val[P_COUNT]; std::atomic<bool> dirty{true}, fresh{true}, active{false};
  std::atomic<double> load{0}, eye{0}; std::vector<float> a, oa; long quiet = 0; std::atomic<bool> sleeping{false}; wisent::Setting cur; double outG = 1, outGT = 1, aOut = 0;
  // Abtastwerte seit dem letzten Gleitschritt (über Blockgrenzen, ab 1.10); zuletzt gemeldete Latenz
  long glideCnt = 0; uint32_t latRep = wisent::Core::LAT;
  wisentgui::Gui *gui = nullptr; Display *dpy = nullptr; clap_id timerId = CLAP_INVALID_ID; int fdReg = -1; std::mutex qm; std::recursive_mutex gm; struct GuiEv { int id; double v; int kind; }; std::deque<GuiEv> guiQ; int gestId = -1; double guiW = 1640, guiH = 0;
#ifdef _WIN32
  double guiScale = 1;   // Windows: Anzeigeskalierung des Hosts (set_scale); Fenstergrößen sind dort Gerätepixel
#endif
  std::string diagMode, diagTxt; int diagCnt = 0;
  std::array<double, 4> heads() const { return {val[P_H1].load(), val[P_H2].load(), val[P_H3].load(), val[P_H4].load()}; }   // Kopfstellungen (ms bei 50 Hz, ab 1.4)
  wisent::Setting target() const { wisent::Setting s; s.input = val[P_INPUT].load() / 10; s.swell = val[P_SWELL].load() / 10; s.volume = val[P_VOLUME].load() / 10; s.bass = val[P_BASS].load() / 10; s.treble = val[P_TREBLE].load() / 10; s.dry = val[P_DRY].load() / 10;
    s.mode = std::max(0, std::min(2, (int)std::lround(val[P_MODE].load()))); for (int k = 0; k < 4; k++) { s.out[k] = std::lround(val[P_OUT1 + k].load()) >= 1; s.fb[k] = std::lround(val[P_FB1 + k].load()) >= 1; } return s; }
  // gestufte Werte wie die Anzeige gerundet (ab 1.10; vorher 0,5 angezeigt „60 Hz“, gerechnet 50 Hz)
  int mains() const { return std::lround(val[P_MAINS].load()) >= 1 ? 60 : 50; }
};
static Plugin *P(const clap_plugin_t *p) { return (Plugin*)p->plugin_data; }

// ---- Parameter ----
static uint32_t par_count(const clap_plugin_t *) { return P_COUNT; }
static bool par_info(const clap_plugin_t *, uint32_t i, clap_param_info_t *info) {
  if (i >= P_COUNT) return false; const PDef &d = PD[i]; std::memset(info, 0, sizeof *info); info->id = i;
  info->flags = CLAP_PARAM_IS_AUTOMATABLE | (d.names ? CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_ENUM : 0);
  info->min_value = d.lo; info->max_value = d.hi; info->default_value = d.def; std::snprintf(info->name, sizeof info->name, "%s", d.name); std::snprintf(info->module, sizeof info->module, "%s", "Wisent Echoreck"); return true; }
static bool par_value(const clap_plugin_t *p, clap_id id, double *out) { if (id >= P_COUNT) return false; *out = P(p)->val[id]; return true; }
static bool par_v2t(const clap_plugin_t *, clap_id id, double v, char *buf, uint32_t n) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id];
  if (d.names) { int k = (int)std::lround(v); if (k < 0) k = 0; if (k >= d.nn) k = d.nn - 1; std::snprintf(buf, n, "%s", d.names[k]); return true; }
  switch (id) { case P_LEVEL: std::snprintf(buf, n, "%.0f mV", v); break; case P_OUTDB: std::snprintf(buf, n, "%+.1f dB", v); break; case P_SPEED: std::snprintf(buf, n, "%.2fx", v); break; default: std::snprintf(buf, n, "%.1f", v); }
  return true; }
// Text → Wert (ab 1.10): Namen ohne Rücksicht auf Groß-/Kleinschreibung, auch abgekürzt („50“ → „50 Hz“, „on“); Zahlen gerundet (gestuft) und auf den
// Bereich geklemmt; LEVEL in mV, „2 V“ = 2000 mV
static bool par_t2v(const clap_plugin_t *, clap_id id, const char *txt, double *out) {
  if (id >= P_COUNT || !txt) return false; const PDef &d = PD[id]; while (*txt == ' ') txt++; size_t n = std::strlen(txt); while (n && txt[n - 1] == ' ') n--;
  auto lower = [](char c) { return (char)(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c); };
  if (d.names && n) for (int k = 0; k < d.nn; k++) { const size_t m = std::strlen(d.names[k]); bool eq = n <= m; for (size_t i = 0; eq && i < n; i++) eq = lower(txt[i]) == lower(d.names[k][i]); if (eq) { *out = k; return true; } }
  double v = tsnum::parse(txt); if (!std::isfinite(v)) return false;
  // „50“/„60“ als Netzfrequenz
  if (id == P_MAINS) v = v >= 55 ? 1 : v > 1.5 ? 0 : v;
  if (id == P_LEVEL) { bool milli = false, volt = false; for (size_t i = 0; i < n; i++) { if (lower(txt[i]) == 'm' && i + 1 < n && lower(txt[i + 1]) == 'v') milli = true; if (lower(txt[i]) == 'v') volt = true; } if (volt && !milli) v *= 1000; }
  if (d.names) v = std::round(v); *out = std::max(d.lo, std::min(d.hi, v)); return true; }
// Wert eines Parameters setzen: geklemmt, gestufte gerundet (ab 1.10)
static double clampP(int id, double v) { v = std::max(PD[id].lo, std::min(PD[id].hi, v)); return PD[id].names ? std::round(v) : v; }
static void apply_event(Plugin *pl, const clap_event_header_t *h) {
  if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) return;
  const clap_event_param_value_t *e = (const clap_event_param_value_t*)h; if (e->param_id < P_COUNT && std::isfinite(e->value)) { pl->val[e->param_id].store(clampP(e->param_id, e->value)); pl->dirty = true; } }
static void apply_events(Plugin *pl, const clap_input_events_t *in) { if (!in) return; const uint32_t n = in->size(in); for (uint32_t i = 0; i < n; i++) apply_event(pl, in->get(in, i)); }
// audio: im Audio-Faden nicht warten (ab 1.10 try_lock; hält die Oberfläche die Warteschlange gerade, geht sie im nächsten Block hinaus)
static void emit_gui(Plugin *pl, const clap_output_events_t *out, bool audio = false) {
  std::unique_lock<std::mutex> lk(pl->qm, std::defer_lock); if (audio) { if (!lk.try_lock()) return; } else lk.lock();
  while (!pl->guiQ.empty()) { auto q = pl->guiQ.front(); pl->guiQ.pop_front(); if (!out) continue;
    if (q.kind) { clap_event_param_gesture_t g{}; g.header.size = sizeof g; g.header.type = q.kind == 1 ? CLAP_EVENT_PARAM_GESTURE_BEGIN : CLAP_EVENT_PARAM_GESTURE_END; g.header.space_id = CLAP_CORE_EVENT_SPACE_ID; g.param_id = q.id; out->try_push(out, &g.header); continue; }
    clap_event_param_value_t e{}; e.header.size = sizeof e; e.header.type = CLAP_EVENT_PARAM_VALUE; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID; e.param_id = q.id; e.value = q.v; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; out->try_push(out, &e.header); }
}
static void par_flush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out) { Plugin *pl = P(p); apply_events(pl, in); emit_gui(pl, out); }
static const clap_plugin_params_t EXT_PARAMS = {par_count, par_info, par_value, par_v2t, par_t2v, par_flush};

// ---- Audio-Ports ----
static uint32_t ap_count(const clap_plugin_t *, bool) { return 1; }
static bool ap_get(const clap_plugin_t *p, uint32_t i, bool is_input, clap_audio_port_info_t *info) { return portInfo(P(p)->ports, i, is_input, info); }
static bool cap_can(const clap_plugin_t *, const clap_audio_port_configuration_request *r, uint32_t n) { return portReqOk(r, n); }
// nur inaktiv (CLAP: apply_configuration darf nur bei deaktiviertem Plugin gerufen werden; ab 1.10 geprüft)
static bool cap_apply(const clap_plugin_t *p, const clap_audio_port_configuration_request *r, uint32_t n) { if (P(p)->active || !portReqOk(r, n)) return false; portApply(P(p)->ports, r, n); return true; }
static const clap_plugin_configurable_audio_ports_t EXT_CAP = {cap_can, cap_apply};
static const clap_plugin_audio_ports_t EXT_PORTS = {ap_count, ap_get};

// ---- Zustand ----
static bool st_save(const clap_plugin_t *p, const clap_ostream_t *s) { char buf[1024]; int len = 0; for (int i = 0; i < P_COUNT; i++) len += std::snprintf(buf + len, sizeof buf - len, "%d=%.17g\n", i, P(p)->val[i].load());
  tsnum::fixDot(buf, len); int done = 0; while (done < len) { int64_t w = s->write(s, buf + done, len - done); if (w <= 0) return false; done += (int)w; } return true; }
// Nach dem Laden des Zustands (ab 2026-11-27): dem Host melden, dass sich Parameterwerte geändert haben (CLAP_PARAM_RESCAN_VALUES) – sonst zeigt er
// bis zur nächsten Änderung die alten Werte (clap-validator state-reproducibility-*); clap-wrapper gibt das an VST3 als kParamValuesChanged weiter
static void rescanValues(Plugin *pl) { auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp && hp->rescan) hp->rescan(pl->host, CLAP_PARAM_RESCAN_VALUES); }
// Zustand laden (ab 1.10 streng): jede nicht leere Zeile muss „Nummer=Zahl“ sein (Nummer nur Ziffern, Zahl endlich), sonst wird nichts übernommen.
// Fehlende Nummern: Grundwert; fehlt DRY (17, Zustände von 1.0), gilt 6,7 wie damals (Grundwert seit 1.8: 8,7).
static bool st_load(const clap_plugin_t *p, const clap_istream_t *s) { std::string all; char buf[256]; while (true) { int64_t r = s->read(s, buf, sizeof buf); if (r <= 0) break; all.append(buf, (size_t)r); if (all.size() > 65536) return false; }
  if (all.empty()) return false;   // leerer Zustand (ab 2026-11-27): nichts laden, Fehler melden (clap-validator state-invalid-empty)
  bool seen[P_COUNT] = {}; double nv[P_COUNT]; int good = 0;
  size_t pos = 0; while (pos < all.size()) { size_t e = all.find('\n', pos); if (e == std::string::npos) e = all.size(); std::string line = all.substr(pos, e - pos); pos = e + 1;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back(); if (line.empty()) continue;
    const size_t q = line.find('='); if (q == std::string::npos || q == 0) return false;
    for (size_t i = 0; i < q; i++) if (line[i] < '0' || line[i] > '9') return false;
    char *end = nullptr; const long id = std::strtol(line.c_str(), &end, 10); if (end != line.c_str() + q) return false;
    const double v = tsnum::parse(line.c_str() + q + 1); if (!std::isfinite(v)) return false;
    // unbekannte Nummern (spätere Fassungen) überspringen
    if (id >= 0 && id < P_COUNT) { nv[id] = clampP((int)id, v); seen[id] = true; good++; } }
  if (!good) return false;
  for (int i = 0; i < P_COUNT; i++) P(p)->val[i].store(seen[i] ? nv[i] : i == P_DRY ? 6.7 : PD[i].def);
  P(p)->dirty = true; rescanValues(P(p)); return true; }
static const clap_plugin_state_t EXT_STATE = {st_save, st_load};

// ---- Plugin ----
static bool pl_init(const clap_plugin_t *) { return true; }
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
// Hosts ohne Timer (ab 1.10): das Fenster bekommt seine X-Ereignisse über posix-fd-support (Verbindung zum X-Server); vorher blieb es dann tot
static void unregFd(Plugin *pl) { if (pl->fdReg < 0) return; auto *hf = (const clap_host_posix_fd_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_POSIX_FD_SUPPORT); if (hf && hf->unregister_fd) hf->unregister_fd(pl->host, pl->fdReg); pl->fdReg = -1; }
#endif
static void stopAll(Plugin *pl) { delete pl->core; pl->core = nullptr; }
static void pl_destroy(const clap_plugin_t *p) { Plugin *pl = P(p);
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  { auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId != CLAP_INVALID_ID) { ht->unregister_timer(pl->host, pl->timerId); pl->timerId = CLAP_INVALID_ID; } }
  unregFd(pl);
#endif
#ifndef TS_NO_GUI
  { TSX_GUARD; std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) { pl->gui->destroy(); delete pl->gui; pl->gui = nullptr; }
#ifndef TS_OWNVIEW
  tsx::close(pl->dpy); pl->dpy = nullptr;
#endif
  }
#endif
  stopAll(pl); delete pl; }
// Hauptfaden: Netze übersetzen, Ruhezustand einschwingen (etwa 0,1 s), Trommel anlegen (etwa 1 s Draht bei doppelter Rate)
// ab 1.10: alle Einstellungen sofort (auch WOBBLE), dirty gesetzt, geänderte Latenz dem Host gemeldet (CLAP: in activate erlaubt)
static bool pl_activate(const clap_plugin_t *p, double sr, uint32_t, uint32_t maxf) { Plugin *pl = P(p); pl->fs = sr; stopAll(pl);
  try { pl->cur = pl->target(); pl->core = new wisent::Core(); pl->core->init(sr, pl->cur, pl->mains(), pl->val[P_LEVEL].load() / 1000, pl->val[P_SPEED].load()); pl->core->setHeads(pl->heads().data(), true);
    pl->core->setWobble(pl->val[P_WOB].load() / 10, true); }
  catch (...) { stopAll(pl); return false; }
  pl->outG = pl->outGT = std::pow(10.0, pl->val[P_OUTDB].load() / 20); pl->aOut = 1 - std::exp(-1 / (0.02 * sr)); pl->glideCnt = 0;
  for (auto *v : {&pl->a, &pl->oa}) v->assign(maxf + 16, 0); pl->fresh = true; pl->dirty = true; pl->active = true;
  const uint32_t lat = (uint32_t)pl->core->lat; if (lat != pl->latRep) { pl->latRep = lat; auto *hl = (const clap_host_latency_t*)pl->host->get_extension(pl->host, CLAP_EXT_LATENCY); if (hl && hl->changed) hl->changed(pl->host); }
  return true; }
static void pl_deactivate(const clap_plugin_t *p) { Plugin *pl = P(p); pl->active = false; stopAll(pl); }
static bool pl_start(const clap_plugin_t *p) { P(p)->fresh = true; return true; }
static void pl_stop(const clap_plugin_t *) {}
static void pl_reset(const clap_plugin_t *p) { P(p)->fresh = true; }
static void zeroOut(const clap_process_t *pr) { for (uint32_t k = 0; k < pr->audio_outputs_count; k++) { clap_audio_buffer_t &o = pr->audio_outputs[k]; for (uint32_t c = 0; c < o.channel_count; c++) { if (o.data32) std::memset(o.data32[c], 0, pr->frames_count * sizeof(float)); else if (o.data64) std::memset(o.data64[c], 0, pr->frames_count * sizeof(double)); } } }
// Reglerstellungen gleiten (0,01 je Schritt, ein Schritt alle 32 Abtastwerte bei 48 kHz, gleiche Zeit bei jeder Rate: etwa 67 ms über den ganzen Weg; ab 1.10
// zählt der Abstand über Blockgrenzen, unabhängig von der Blockgröße). Tasten wirken sofort; Drehzahl, WOBBLE, Köpfe, LEVEL und OUTPUT gleiten im Kern bzw. hier.
// apply ändert nur Widerstandswerte (ohne Speicheranforderung).
static void follow(Plugin *pl) { wisent::Core &c = *pl->core; wisent::Setting t = pl->target(); if (wisent::buttonsTo(pl->cur, t)) c.apply(pl->cur);
  c.setSpeed(pl->mains(), pl->val[P_SPEED].load()); c.setWobble(pl->val[P_WOB].load() / 10); c.setHeads(pl->heads().data()); c.setVin(pl->val[P_LEVEL].load() / 1000); pl->outGT = std::pow(10.0, pl->val[P_OUTDB].load() / 20); }
static void glideStep(Plugin *pl) { if (wisent::glideTo(pl->cur, pl->target())) pl->core->apply(pl->cur); }
static bool settled(const Plugin *pl) { return wisent::sameKnobs(pl->cur, pl->target()); }
static clap_process_status pl_process_impl(const clap_plugin_t *p, const clap_process_t *pr) {
  Plugin *pl = P(p); emit_gui(pl, pr->out_events, true);
  uint32_t n = pr->frames_count; if (!pl->active || !pl->core || pr->audio_inputs_count < 1 || pr->audio_outputs_count < 1 || n == 0) { apply_events(pl, pr->in_events); if (n) zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  wisent::Core &c = *pl->core; const clap_audio_buffer_t &in = pr->audio_inputs[0]; clap_audio_buffer_t &out = pr->audio_outputs[0];
  if (pl->a.size() < n) for (auto *v : {&pl->a, &pl->oa}) v->assign(n + 16, 0);
  float *a = pl->a.data(), *oa = pl->oa.data();
  // Neubeginn (activate, start, reset): Ruhezustand wie nach dem Einrichten (ab 1.10; vorher nur Trommel geleert)
  if (pl->fresh.exchange(false)) { c.rest(); pl->quiet = 0; pl->sleeping = false; }
  for (uint32_t i = 0; i < n; i++) { double x = 0; uint32_t nc = std::max(1u, in.channel_count); for (uint32_t ch = 0; ch < nc && ch < in.channel_count; ch++) x += in.data32 ? in.data32[ch][i] : in.data64 ? in.data64[ch][i] : 0; a[i] = (float)(x / nc); }
  float inPk = 0; for (uint32_t i = 0; i < n; i++) inPk = std::max(inPk, std::fabs(a[i]));
  const clap_input_events_t *ev = pr->in_events; const uint32_t nev = ev ? ev->size(ev) : 0;
  bool busy = pl->dirty.load() || !settled(pl) || nev > 0 || pl->outG != pl->outGT;
  if (pl->sleeping && (inPk >= 1e-6f || busy)) { pl->sleeping = false; pl->quiet = 0; }
  if (pl->sleeping) { apply_events(pl, ev); pl->eye = 0; zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  auto t0 = std::chrono::steady_clock::now(); double outPk = 0;
  // Ereignisse zu ihrer Zeit im Block (ab 1.10; vorher alle am Blockanfang)
  const long ck = std::max(32L, std::lround(32 * pl->fs / 48000)); uint32_t ei = 0;
  for (uint32_t i = 0; i < n; i++) {
    for (; ei < nev; ei++) { const clap_event_header_t *h = ev->get(ev, ei); if (h->time > i) break; apply_event(pl, h); }
    if (pl->dirty.exchange(false)) follow(pl);
    if (++pl->glideCnt >= ck) { pl->glideCnt = 0; if (!settled(pl)) glideStep(pl); }
    if (pl->outG != pl->outGT) { pl->outG += pl->aOut * (pl->outGT - pl->outG); if (std::fabs(pl->outG - pl->outGT) <= 1e-9 * pl->outGT) pl->outG = pl->outGT; }
    double y = c.tick(a[i]) * pl->outG; if (!std::isfinite(y)) y = 0; oa[i] = (float)y; outPk = std::max(outPk, std::fabs(y)); }
  for (; ei < nev; ei++) apply_event(pl, ev->get(ev, ei));
  pl->eye = c.eye;
  double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), ratio = dt / (n / pl->fs); pl->load = pl->load * 0.9 + ratio * 0.1;
  for (uint32_t ch = 0; ch < out.channel_count; ch++) for (uint32_t i = 0; i < n; i++) { if (out.data32) out.data32[ch][i] = oa[i]; else if (out.data64) out.data64[ch][i] = oa[i]; }
  // Schlafen: Eingang still (< −120 dBFS) und Ausgang eine Trommelumdrehung + 2 s unter −70 dBFS (Rauschen des Drahts liegt bei LEVEL 200 mV und OUTPUT 0 dB
  // weit darunter); ab 1.10 wandert die Schwelle mit LEVEL und OUTPUT (das Rauschen am Ausgang wächst mit 1/LEVEL; vorher schlief es unter etwa 25 mV nie)
  const double thr = 3e-4 * (0.2 / std::max(0.02, c.vinT)) * pl->outGT;
  if (inPk < 1e-6f && outPk < thr) pl->quiet += n; else pl->quiet = 0;
  if (pl->quiet >= (long)((c.drum.trev + 2) * pl->fs) && !pl->sleeping) { pl->sleeping = true; pl->load = 0; c.rest(); }
  return CLAP_PROCESS_CONTINUE;
}
static clap_process_status pl_process(const clap_plugin_t *p, const clap_process_t *pr) {
  DenormGuard dg; clap_process_status r;
  try { r = pl_process_impl(p, pr); } catch (...) { zeroOut(pr); r = CLAP_PROCESS_CONTINUE; }
  return r; }
static void pl_main(const clap_plugin_t *) {}
#ifndef TS_NO_GUI
static void gui_tick(Plugin *pl);
static void gui_setp(Plugin *pl, int id, double v) { v = clampP(id, v); if (pl->val[id].load() == v) return; pl->val[id].store(v); pl->dirty = true;
    { std::lock_guard<std::mutex> lk(pl->qm); bool g = pl->gestId == id; if (!g) pl->guiQ.push_back({id, 0, 1}); pl->guiQ.push_back({id, v, 0}); if (!g) pl->guiQ.push_back({id, 0, 2}); }
  auto *hp = (const clap_host_params_t*)pl->host->get_extension(pl->host, CLAP_EXT_PARAMS); if (hp) hp->request_flush(pl->host); }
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
  if (!pl->gui) { pl->gui = new wisentgui::Gui(); pl->gui->getP = [pl](int i) { return pl->val[i].load(); }; pl->gui->setP = [pl](int i, double v) { gui_setp(pl, i, v); }; pl->gui->gesture = [pl](int i, bool b) { gui_gesture(pl, i, b); }; pl->gui->diag = [pl]() { return pl->diagTxt; };
  }
  pl->guiH = pl->guiW * wisentgui::TOTALH / wisentgui::FW;
  }
#ifdef TS_OWNVIEW
  { std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) pl->gui->onTick = [pl]() { gui_tick(pl); }; }
#else
  auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && ht->register_timer && pl->timerId == CLAP_INVALID_ID) ht->register_timer(pl->host, 33, &pl->timerId);
  if (pl->timerId == CLAP_INVALID_ID && pl->fdReg < 0 && pl->dpy) { auto *hf = (const clap_host_posix_fd_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_POSIX_FD_SUPPORT);
    const int fd = ConnectionNumber(pl->dpy); if (hf && hf->register_fd && hf->register_fd(pl->host, fd, CLAP_POSIX_FD_READ)) pl->fdReg = fd; }
#endif
  return true; }
static void g_destroy(const clap_plugin_t *p) { Plugin *pl = P(p); TSX_GUARD; if (pl->gestId >= 0) gui_gesture(pl, pl->gestId, false); auto *ht = (const clap_host_timer_support_t*)pl->host->get_extension(pl->host, CLAP_EXT_TIMER_SUPPORT); if (ht && pl->timerId != CLAP_INVALID_ID) { ht->unregister_timer(pl->host, pl->timerId); pl->timerId = CLAP_INVALID_ID; }
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  unregFd(pl);
#endif
  std::lock_guard<std::recursive_mutex> glk(pl->gm); if (pl->gui) { pl->gui->destroy(); delete pl->gui; pl->gui = nullptr; }
#ifndef TS_OWNVIEW
  if (pl->dpy) { XSync(pl->dpy, False); }
#endif
  }
static void upd_diag(Plugin *pl) { char b[160]; std::snprintf(b, sizeof b, "CPU %.1f %% of one core · %.0f Hz%s", pl->load.load() * 100, pl->fs, pl->sleeping ? " · idle (silent input)" : "");
  { const char *m = std::strstr(b, " · "); std::string mode = m ? m : ""; if (++pl->diagCnt < 15 && mode == pl->diagMode && !pl->diagTxt.empty()) return; pl->diagCnt = 0; pl->diagMode = mode; pl->diagTxt = b; } }
static void gui_tick(Plugin *pl) { std::unique_lock<std::recursive_mutex> glk(pl->gm, std::try_to_lock); if (!glk.owns_lock() || !pl->gui) return; upd_diag(pl);
  pl->gui->eye = pl->active && !pl->sleeping ? pl->eye.load() : 0; }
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
static bool g_resize_hints(const clap_plugin_t *, clap_gui_resize_hints_t *h) { h->can_resize_horizontally = true; h->can_resize_vertically = true; h->preserve_aspect_ratio = true; h->aspect_ratio_width = (uint32_t)wisentgui::FW; h->aspect_ratio_height = (uint32_t)wisentgui::TOTALH; return true; }
static bool g_adjust_size(const clap_plugin_t *p, uint32_t *w, uint32_t *h) { double ww = std::max(700.0 * gscale(p), std::min(2600.0 * gscale(p), (double)*w)); *w = (uint32_t)std::lround(ww); *h = (uint32_t)std::lround(ww * wisentgui::TOTALH / wisentgui::FW); return true; }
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
static uint32_t g_latency(const clap_plugin_t *p) { Plugin *pl = P(p); return pl->core ? (uint32_t)pl->core->lat : wisent::Core::LAT; }   // nach activate gültig (Rate)
static const clap_plugin_latency_t EXT_LATENCY = {g_latency};
// Echo klingt nach (CLAP tail; ab 1.10 überarbeitet). ECHO oder ohne Rückkopplungskopf: bis zum spätesten gedrückten Kopf. REPEAT/SWELL mit mindestens einem
// Rückkopplungskopf: schwingt die Schleife (wisent::loopThreshold für die Zahl der gedrückten Köpfe, Originalstellung, sonst die Schranke für beliebige Stellungen;
// 0,02 darunter, unter 44,1 kHz weitere 0,035), ohne Ende; sonst Sockel von fünf Umläufen des spätesten Rückkopplungskopfs (REPEAT Kopf 4, LENGTH OF SWELL 0:
// über −60 dB bis 1,2 s) plus 30·(sw/Schwelle)³ s. WOBBLE dämpft die Schleife zusätzlich (nicht gerechnet: die Meldung liegt auf der sicheren Seite).
static uint32_t g_tail(const clap_plugin_t *p) { Plugin *pl = P(p); const int m = (int)std::lround(pl->val[P_MODE].load()); const double sw = pl->val[P_SWELL].load() / 10;
  const double r = (pl->mains() == 60 ? 1.2 : 1.0) * std::max(0.25, pl->val[P_SPEED].load()); int nfb = 0; bool orig = true; double tOut = 0, tFb = 0;
  for (int k = 0; k < 4; k++) { const double hm = wisent::Core::headMult(pl->val[P_H1 + k].load()), t = hm * wisent::Core::HEAD_MS0 / 1000 / r; if (hm != k + 1) orig = false;
    if (std::lround(pl->val[P_OUT1 + k].load()) >= 1) tOut = std::max(tOut, t); if (std::lround(pl->val[P_FB1 + k].load()) >= 1) { nfb++; tFb = std::max(tFb, t); } }
  if (m == 0 || nfb == 0) { const double t = std::max(0.4, std::max(tOut, tFb) + 0.1); return (uint32_t)std::lround(t * pl->fs); }
  const double thr = wisent::loopThreshold(r, nfb, orig) - 0.02 - (pl->fs < 44000 ? 0.035 : 0); if (sw >= thr) return UINT32_MAX;
  const double t = std::max(0.4, std::max(tOut, tFb) + 5 * tFb + 0.1) + 30 * std::pow(sw / std::min(1.0, std::max(0.05, thr)), 3); return (uint32_t)std::lround(std::min(t, 3600.0) * pl->fs); }
static const clap_plugin_tail_t EXT_TAIL = {g_tail};
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
static void on_timer(const clap_plugin_t *p, clap_id) { Plugin *pl = P(p); TSX_GUARD; std::unique_lock<std::recursive_mutex> glk(pl->gm, std::try_to_lock); if (!glk.owns_lock()) return;
  try { if (pl->gui) { gui_tick(pl); pl->gui->pump(); } } catch (...) {} }
static const clap_plugin_timer_support_t EXT_TIMER = {on_timer};
static void on_fd(const clap_plugin_t *p, int, clap_posix_fd_flags_t) { on_timer(p, CLAP_INVALID_ID); }
static const clap_plugin_posix_fd_support_t EXT_FD = {on_fd};
#endif

static const void *pl_ext(const clap_plugin_t *, const char *id) {
#ifndef TS_NO_GUI
  if (!std::strcmp(id, CLAP_EXT_GUI)) return &EXT_GUI;
#endif
#if !defined(TS_NO_GUI) && !defined(TS_OWNVIEW)
  if (!std::strcmp(id, CLAP_EXT_TIMER_SUPPORT)) return &EXT_TIMER;
  if (!std::strcmp(id, CLAP_EXT_POSIX_FD_SUPPORT)) return &EXT_FD;
#endif
  if (!std::strcmp(id, CLAP_EXT_LATENCY)) return &EXT_LATENCY; if (!std::strcmp(id, CLAP_EXT_TAIL)) return &EXT_TAIL; if (!std::strcmp(id, CLAP_EXT_PARAMS)) return &EXT_PARAMS; if (!std::strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &EXT_PORTS; if (!std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS) || !std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS_COMPAT)) return &EXT_CAP; if (!std::strcmp(id, CLAP_EXT_STATE)) return &EXT_STATE; return nullptr; }
static const char *FEATURES[] = {CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DELAY, CLAP_PLUGIN_FEATURE_MONO, nullptr};
static const clap_plugin_descriptor_t DESC = {CLAP_VERSION_INIT, "de.tonestack.wisent-echoreck", "Wisent Echoreck (after Binson Echorec PE 603 T)", "tonestack", "", "", "", TS_VERSION, "Tube echo with magnetic drum after the schematic of the Binson Echorec PE 603 T: input, mixer and record amplifier as tube circuits (ECC83, ECC82), steel-wire drum with four playback heads (74, 149, 223, 298 ms at 50 Hz), permanent-magnet erase, playback preamps, ECHO/REPEAT/SWELL, playback and feedback head buttons, length of swell, volume, bass, treble, magic eye; level, output and 50/60 Hz drum speed added, trimmer TD as dry control and varispeed (a later modification); mono", FEATURES};
static const clap_plugin_t *create(const clap_plugin_factory_t *, const clap_host_t *host, const char *id) {
  if (std::strcmp(id, DESC.id)) return nullptr; Plugin *pl = new Plugin(); pl->host = host; for (int i = 0; i < P_COUNT; i++) pl->val[i].store(PD[i].def);
  pl->plug = {&DESC, pl, pl_init, pl_destroy, pl_activate, pl_deactivate, pl_start, pl_stop, pl_reset, pl_process, pl_ext, pl_main}; return &pl->plug; }
static uint32_t fac_count(const clap_plugin_factory_t *) { return 1; }
static const clap_plugin_descriptor_t *fac_desc(const clap_plugin_factory_t *, uint32_t i) { return i == 0 ? &DESC : nullptr; }
static const clap_plugin_factory_t FACTORY = {fac_count, fac_desc, create};
static bool entry_init(const char *) { return true; } static void entry_deinit() {}
static const void *entry_factory(const char *id) { return std::strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &FACTORY; }
#ifdef TONESTACK_CLAP_FIRST
extern "C" bool wisent_entry_init(const char *p) { return entry_init(p); }
extern "C" void wisent_entry_deinit() { entry_deinit(); }
extern "C" const void *wisent_entry_factory(const char *id) { return entry_factory(id); }
#else
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, entry_init, entry_deinit, entry_factory};
#endif
