// Mothers Drummer: Nachbau eines halbmodularen analogen Percussion-Synthesizers (Vorlage: Moog DFAM) als CLAP-Plugin (Linux, Windows; auf dem Mac über
// clap-wrapper als VST3/Audio Unit). Rechenkern engine/src/dfam_core.hpp, Unterlagen docs/dfam/SCHALTPLAN.md.
// Ein Schaltplan der Vorlage liegt nicht vor: Bereiche und Ablauf nach dem Handbuch, alles Klangprägende geschätzt (dfam::Est).
// Klangerzeuger (Instrument): Ausgang mono auf beide Kanäle; Noteneingang: jede Note löst wie der Taster TRIGGER den aktuellen Schritt aus.
// Der Audioeingang speist auf Wunsch EXT AUDIO (Linux, Windows; auf dem Mac hat das Instrument keinen Audioeingang, damit die Audio Unit vom
// Typ aumu den Regeln für Instrumente entspricht). Zusätze gegenüber der Vorlage: RUN/STOP als
// Parameter, CLOCK „Host“ (Schritt folgt der Liedposition in Sechzehnteln), OUTPUT, QUALITY.
#include "clap-1.2.2/include/clap/clap.h"
#define TS_VERSION "1.0"   // Plugin-Version: Deskriptor, Oberfläche, Paketnamen
#include "mothers_params.hpp"
#include "platform.hpp"
#include "numtext.hpp"
#include "ports.hpp"
#ifndef TS_NO_GUI
#include "mothersgui.hpp"
#else
namespace mdgui { struct Gui; }
#endif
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
using namespace mothers;

struct Plugin {
  PortCfg ports;
  clap_plugin_t plug; const clap_host_t *host; double fs = 48000; dfam::Core core; std::atomic<double> val[P_COUNT]; std::atomic<bool> dirty{true}, fresh{true}, active{false};
  std::atomic<double> load{0}; std::vector<float> m1, m2; double outg = 1, outCur = -1; dfam::Setting set;
  std::atomic<int> pendBtn{0};                                  // Taster TRIGGER/ADVANCE aus der Oberfläche
  // Takt des Hosts: zuletzt ausgelöstes Sechzehntel, ob der Host im letzten Block lief
  long long hostK = 0; bool hostWas = false;
  std::atomic<int> liveStep{0}; std::atomic<bool> liveRun{false}, livePlaying{false}; std::atomic<unsigned> liveTrig{0}; std::atomic<double> liveEg[3];
  mdgui::Gui *gui = nullptr; Display *dpy = nullptr; clap_id timerId = CLAP_INVALID_ID; std::mutex qm; std::recursive_mutex gm; struct GuiEv { int id; double v; int kind; }; std::deque<GuiEv> guiQ; int gestId = -1; double guiW = 1500, guiH = 0;
#ifdef _WIN32
  double guiScale = 1;   // Windows: Anzeigeskalierung des Hosts (set_scale); Fenstergrößen sind dort Gerätepixel
#endif
  std::string diagMode, diagTxt; int diagCnt = 0;
  dfam::Setting target() const { return settingOf([this](int i) { return val[i].load(); }); }
  void publish(bool hostRun) { liveStep = core.step; liveRun = set.hostClock ? hostRun : core.run; liveTrig = (unsigned)core.trigCount; liveEg[0] = core.gVco.e; liveEg[1] = core.gVcf.e; liveEg[2] = core.gVca.e; }
};
static Plugin *P(const clap_plugin_t *p) { return (Plugin*)p->plugin_data; }

// ---- Parameter ----
static uint32_t par_count(const clap_plugin_t *) { return P_COUNT; }
static bool par_info(const clap_plugin_t *, uint32_t i, clap_param_info_t *info) {
  if (i >= P_COUNT) return false; const PDef &d = PD[i]; std::memset(info, 0, sizeof *info); info->id = i;
  info->flags = CLAP_PARAM_IS_AUTOMATABLE | (d.names ? CLAP_PARAM_IS_STEPPED | CLAP_PARAM_IS_ENUM : 0);
  info->min_value = d.lo; info->max_value = d.hi; info->default_value = d.def; std::snprintf(info->name, sizeof info->name, "%s", d.name); std::snprintf(info->module, sizeof info->module, "%s", "Mothers Drummer"); return true; }
static bool par_value(const clap_plugin_t *p, clap_id id, double *out) { if (id >= P_COUNT) return false; *out = P(p)->val[id]; return true; }
// Texte: Potis 0 … 10 mit der Bedeutung (Hz, s, Schritte je Sekunde), beidseitige mit Vorzeichen, PITCH und VELOCITY in Volt
static bool par_v2t(const clap_plugin_t *, clap_id id, double v, char *buf, uint32_t n) {
  if (id >= P_COUNT || !std::isfinite(v)) return false; const PDef &d = PD[id]; v = std::max(d.lo, std::min(d.hi, v));
  if (d.names) { int k = (int)std::lround(v); if (k < 0) k = 0; if (k >= d.nn) k = d.nn - 1; std::snprintf(buf, n, "%s", d.names[k]); return true; }
  if (id == P_OUT) { std::snprintf(buf, n, "%+.1f dB", tsnum::rnd(v, 1)); return true; }
  if (id >= P_PITCH1 && id < P_VEL1) { std::snprintf(buf, n, "%+.3f V", tsnum::rnd(v, 3)); return true; }
  if (id >= P_VEL1 && id < P_PATCH0) { std::snprintf(buf, n, "%.2f V", tsnum::rnd(v, 2)); return true; }
  const double r = tsnum::rnd(v, 2); char m[64]; meaning((int)id, r, m, sizeof m);
  if (d.kind == 3) std::snprintf(buf, n, "%+.2f", r); else if (m[0]) std::snprintf(buf, n, "%.2f (%s)", r, m); else std::snprintf(buf, n, "%.2f", r);
  return true; }
static bool par_t2v(const clap_plugin_t *, clap_id id, const char *txt, double *out) {
  if (id >= P_COUNT) return false; const PDef &d = PD[id];
  // Namen: zuerst genau gleich, sonst der längste Name, mit dem der Text beginnt („1/16“ vor „1/1“), sonst einer, der mit dem Text beginnt („2/1“ → „2/1 (breve)“)
  if (d.names) { for (int k = 0; k < d.nn; k++) if (std::strcmp(txt, d.names[k]) == 0) { *out = k; return true; }
    int best = -1; size_t bl = 0; for (int k = 0; k < d.nn; k++) { size_t l = std::strlen(d.names[k]); if (std::strncmp(txt, d.names[k], l) == 0 && l > bl) { best = k; bl = l; } }
    if (best < 0 && *txt) { const size_t tl = std::strlen(txt); for (int k = 0; k < d.nn; k++) if (std::strncmp(txt, d.names[k], tl) == 0) { best = k; break; } }
    if (best >= 0) { *out = best; return true; } }
  const double v = tsnum::parse(txt); if (!std::isfinite(v)) return false; *out = std::max(d.lo, std::min(d.hi, v)); return true; }

// Ein Parameterereignis übernehmen
static void apply_one(Plugin *pl, const clap_event_header_t *h) {
  if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) return; const clap_event_param_value_t *e = (const clap_event_param_value_t*)h;
  if (e->param_id >= P_COUNT || !std::isfinite(e->value)) return; const double v = std::max(PD[e->param_id].lo, std::min(PD[e->param_id].hi, e->value));
  pl->val[e->param_id].store(v); pl->dirty = true; }
// Noten (nur im Audio-Teil): Note an = Taster TRIGGER (aktueller Schritt, Höhe nach dessen VELOCITY-Regler; Tonhöhe und Anschlag der Note zählen nicht)
static void note_one(Plugin *pl, const clap_event_header_t *h) {
  if (h->space_id != CLAP_CORE_EVENT_SPACE_ID) return;
  if (h->type == CLAP_EVENT_NOTE_ON) pl->pendBtn.fetch_or(dfam::B_TRIGGER);
  else if (h->type == CLAP_EVENT_MIDI) { const clap_event_midi_t *m = (const clap_event_midi_t*)h; if ((m->data[0] & 0xF0) == 0x90 && m->data[2] > 0) pl->pendBtn.fetch_or(dfam::B_TRIGGER); } }
static void apply_events(Plugin *pl, const clap_input_events_t *in) { if (!in) return; const uint32_t n = in->size(in); for (uint32_t i = 0; i < n; i++) apply_one(pl, in->get(in, i)); }
static void emit_gui(Plugin *pl, const clap_output_events_t *out) {
  std::lock_guard<std::mutex> lk(pl->qm);
  while (!pl->guiQ.empty()) { auto q = pl->guiQ.front(); pl->guiQ.pop_front(); if (!out) continue;
    if (q.kind) { clap_event_param_gesture_t g{}; g.header.size = sizeof g; g.header.type = q.kind == 1 ? CLAP_EVENT_PARAM_GESTURE_BEGIN : CLAP_EVENT_PARAM_GESTURE_END; g.header.space_id = CLAP_CORE_EVENT_SPACE_ID; g.param_id = q.id; out->try_push(out, &g.header); continue; }
    clap_event_param_value_t e{}; e.header.size = sizeof e; e.header.type = CLAP_EVENT_PARAM_VALUE; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID; e.param_id = q.id; e.value = q.v; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; out->try_push(out, &e.header); }
}
static void par_flush(const clap_plugin_t *p, const clap_input_events_t *in, const clap_output_events_t *out) { Plugin *pl = P(p); apply_events(pl, in); emit_gui(pl, out); }
static const clap_plugin_params_t EXT_PARAMS = {par_count, par_info, par_value, par_v2t, par_t2v, par_flush};
// ---- Audio-Ports ----
#ifdef __APPLE__   // Instrument ohne Audioeingang (siehe oben)
static uint32_t ap_count(const clap_plugin_t *, bool is_input) { return is_input ? 0 : 1; }
static bool noInput(const clap_audio_port_configuration_request *r, uint32_t n) { for (uint32_t k = 0; k < n; k++) if (r[k].is_input) return false; return true; }
#else
static uint32_t ap_count(const clap_plugin_t *, bool) { return 1; }
static bool noInput(const clap_audio_port_configuration_request *, uint32_t) { return true; }
#endif
static bool ap_get(const clap_plugin_t *p, uint32_t i, bool is_input, clap_audio_port_info_t *info) { return portInfo(P(p)->ports, i, is_input, info); }
static bool cap_can(const clap_plugin_t *, const clap_audio_port_configuration_request *r, uint32_t n) { return noInput(r, n) && portReqOk(r, n); }
static bool cap_apply(const clap_plugin_t *p, const clap_audio_port_configuration_request *r, uint32_t n) { if (!noInput(r, n) || !portReqOk(r, n)) return false; portApply(P(p)->ports, r, n); return true; }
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
    size_t q = line.find('='); if (q == std::string::npos || q == 0) continue; const std::string ns = line.substr(0, q); char *end = nullptr; const long id = std::strtol(ns.c_str(), &end, 10);
    if (!end || *end != 0) continue; double v = tsnum::parse(line.substr(q + 1).c_str()); if (id >= 0 && id < P_COUNT && std::isfinite(v)) { got[id] = std::max(PD[id].lo, std::min(PD[id].hi, v)); seen[id] = true; any = true; } }
  if (!any) return false;   // nichts Lesbares: Zustand ablehnen, die Einstellung bleibt
  for (int i = 0; i < P_COUNT; i++) P(p)->val[i].store(seen[i] ? got[i] : PD[i].def);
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
static bool pl_activate(const clap_plugin_t *p, double sr, uint32_t, uint32_t maxf) { Plugin *pl = P(p); pl->fs = sr; pl->set = pl->target(); pl->core.init(sr, pl->set); pl->hostWas = false; pl->publish(false);
  pl->m1.assign(maxf + 16, 0); pl->m2.assign(maxf + 16, 0); pl->fresh = true; pl->active = true; return true; }
static void pl_deactivate(const clap_plugin_t *p) { P(p)->active = false; }
static bool pl_start(const clap_plugin_t *) { return true; }   // kein Neubeginn: der Sequencer bleibt auf seinem Schritt
static void pl_stop(const clap_plugin_t *) {}
static void pl_reset(const clap_plugin_t *p) { P(p)->fresh = true; }
static void zeroOut(const clap_process_t *pr) { for (uint32_t k = 0; k < pr->audio_outputs_count; k++) { clap_audio_buffer_t &o = pr->audio_outputs[k]; for (uint32_t c = 0; c < o.channel_count; c++) { if (o.data32) std::memset(o.data32[c], 0, pr->frames_count * sizeof(float)); else if (o.data64) std::memset(o.data64[c], 0, pr->frames_count * sizeof(double)); } } }
// Zielwerte übernehmen, wenn sich Parameter geändert haben (auch mitten im Block, an der Stelle des Ereignisses); QUALITY wechselt im Kern ohne
// Neubeginn und ohne Speicheranforderung (beide Abwärtstaster liegen seit activate bereit)
static void take_params(Plugin *pl) {
  if (pl->dirty.exchange(false)) { const dfam::Setting t = pl->target(); pl->core.set(t); pl->set = t; pl->outg = std::pow(10, pl->val[P_OUT] / 20); }
  // RUN/STOP: der Parameter setzt den Lauf (Start löst wie der Taster den stehenden Schritt aus); beim Takt des Hosts steht der eigene Lauf
  // Verglichen wird mit dem Lauf des Kerns selbst: ist die Buchse RUN/STOP belegt, bestimmt das Gate; wird das Kabel gezogen, gilt wieder der Parameter
  const bool want = pl->val[P_RUN].load() >= 0.5 && !pl->set.hostClock; if (!pl->core.patched(dfam::I_RUN_STOP) && want != pl->core.run) pl->core.press(want ? dfam::B_START : dfam::B_STOP);
  const int b = pl->pendBtn.exchange(0); if (b) pl->core.press(b); }
// Takt des Hosts: Stellen im Block, an denen ein neues Sechzehntel beginnt (Abtastwert, Nummer des Sechzehntels)
struct HostTick { uint32_t at; long long k; };
static int host_ticks(Plugin *pl, const clap_process_t *pr, HostTick *out, int cap, bool &playing) {
  const clap_event_transport_t *tr = pr->transport; playing = tr && (tr->flags & CLAP_TRANSPORT_IS_PLAYING) && (tr->flags & CLAP_TRANSPORT_HAS_BEATS_TIMELINE) && (tr->flags & CLAP_TRANSPORT_HAS_TEMPO) && tr->tempo > 0;
  if (!playing) { pl->hostWas = false; return 0; }
  const double b0 = (double)tr->song_pos_beats / (double)CLAP_BEATTIME_FACTOR, bps = tr->tempo / 60.0 / pl->fs, q0 = b0 * 4; const long long kb = (long long)std::floor(q0 + 1e-9); int n = 0;
  // Beginn des Blocks: beim Start des Hosts nur, wenn der Block auf einem Sechzehntel beginnt; im Lauf, wenn das Sechzehntel seit dem letzten Block gewechselt hat (Sprung, Schleife, Rundung)
  if (!pl->hostWas) { if (q0 - kb < 4 * bps) out[n++] = {0, kb}; } else if (kb != pl->hostK) out[n++] = {0, kb};
  pl->hostK = kb; pl->hostWas = true;
  // Die Liedposition kommt als Festkommazahl (2^-31 Schläge, etwa 1e-5 Abtastwerte): Sechzehntel, die rechnerisch bis zu 1/1000 Abtastwert hinter
  // einem Abtastwert liegen, gelten als auf ihm – sonst hinge die Stelle von der Rundung und damit von der Blockgröße ab
  for (long long k = kb + 1; n < cap; k++) { const double x = (k / 4.0 - b0) / bps; const double c = std::ceil(x - 1e-3); if (!(c < (double)pr->frames_count)) break; out[n++] = {(uint32_t)std::max(0.0, c), k}; pl->hostK = k; }
  return n; }
static clap_process_status pl_process_impl(const clap_plugin_t *p, const clap_process_t *pr) {
  Plugin *pl = P(p); const clap_input_events_t *ev = pr->in_events; const uint32_t ne = ev ? ev->size(ev) : 0; uint32_t ei = 0;
  uint32_t n = pr->frames_count; if (!pl->active || pr->audio_outputs_count < 1 || n == 0) { apply_events(pl, ev); emit_gui(pl, pr->out_events); zeroOut(pr); return CLAP_PROCESS_CONTINUE; }
  while (ei < ne && ev->get(ev, ei)->time == 0) { note_one(pl, ev->get(ev, ei)); apply_one(pl, ev->get(ev, ei++)); }
  clap_audio_buffer_t &out = pr->audio_outputs[0];
  if (pl->m1.size() < n) { pl->m1.assign(n + 16, 0); pl->m2.assign(n + 16, 0); }
  float *a = pl->m1.data(), *b = pl->m2.data();
  // Neubeginn (activate, reset): Kern leeren, Sequencer auf Schritt 1, Regler sofort am Ziel
  if (pl->fresh.exchange(false)) { pl->dirty = false; pl->set = pl->target(); pl->core.set(pl->set); pl->core.reset(); pl->hostWas = false; pl->pendBtn = 0;   // ohne Speicheranforderung (init lief in activate)
    pl->outg = std::pow(10, pl->val[P_OUT] / 20); pl->outCur = -1; }
  take_params(pl);
  // Audioeingang (für EXT AUDIO): Mittel der Kanäle; nicht endliche Werte (Fehler im Host) als Stille
  { const clap_audio_buffer_t *in = pr->audio_inputs_count >= 1 ? &pr->audio_inputs[0] : nullptr; const uint32_t nin = in && (in->data32 || in->data64) ? in->channel_count : 0;
    for (uint32_t i = 0; i < n; i++) { double x = 0; if (nin > 0) { if (in->data32) { x = in->data32[0][i]; if (nin > 1) x = 0.5 * (x + in->data32[1][i]); } else { x = in->data64[0][i]; if (nin > 1) x = 0.5 * (x + in->data64[1][i]); } }
      a[i] = std::isfinite(x) ? (float)std::max(-8.0, std::min(8.0, x)) : 0.f; } }
  auto t0 = std::chrono::steady_clock::now();
  HostTick ht[64]; bool playing = false; int nt = host_ticks(pl, pr, ht, 64, playing), ti = 0; const bool hostRun = playing && pl->val[P_RUN].load() >= 0.5;
  // Block an den Ereignissen und an den Sechzehnteln des Hosts teilen
  uint32_t pos = 0;
  while (pos < n) { uint32_t next = n;
    while (ei < ne) { const clap_event_header_t *h = ev->get(ev, ei); if (h->time > pos) { next = std::min(n, h->time); break; }
      note_one(pl, h); apply_one(pl, h); ei++; }
    take_params(pl);
    while (ti < nt && ht[ti].at <= pos) { if (pl->set.hostClock && pl->val[P_RUN].load() >= 0.5) pl->core.hostStep((int)(((ht[ti].k % 8) + 8) % 8)); ti++; }
    if (ti < nt) next = std::min(next, ht[ti].at);
    pl->core.process(a + pos, b + pos, (int)(next - pos)); pos = next; }
  while (ei < ne) apply_one(pl, ev->get(ev, ei++));
  emit_gui(pl, pr->out_events);
  pl->livePlaying = playing; pl->publish(hostRun);
  double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), ratio = dt / (n / pl->fs); pl->load = pl->load * 0.9 + ratio * 0.1;
  { double g = pl->outCur < 0 ? pl->outg : pl->outCur, gt = pl->outg, k = 1 - std::exp(-1.0 / (0.02 * pl->fs));
    for (uint32_t i = 0; i < n; i++) { g += (gt - g) * k; double y = b[i] * g; if (!std::isfinite(y)) y = 0; b[i] = (float)y; } pl->outCur = g; }
  for (uint32_t c = 0; c < out.channel_count; c++) { if (out.data32) for (uint32_t i = 0; i < n; i++) out.data32[c][i] = b[i]; else if (out.data64) for (uint32_t i = 0; i < n; i++) out.data64[c][i] = b[i]; }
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
  pl->val[id].store(v); pl->dirty = true;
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
  if (!pl->gui) { pl->gui = new mdgui::Gui(); pl->gui->getP = [pl](int i) { return pl->val[i].load(); }; pl->gui->setP = [pl](int i, double v) { gui_setp(pl, i, v); }; pl->gui->gesture = [pl](int i, bool b) { gui_gesture(pl, i, b); }; pl->gui->diag = [pl]() { return pl->diagTxt; };
    pl->gui->action = [pl](int b) { pl->pendBtn.fetch_or(b); };
    pl->gui->live = [pl](mdgui::Live &l) { l.step = pl->liveStep; l.run = pl->liveRun; l.trig = pl->liveTrig; l.playing = pl->livePlaying; for (int k = 0; k < 3; k++) l.eg[k] = pl->liveEg[k]; }; }
  pl->guiH = pl->guiW * mdgui::TOTALH / mdgui::FW;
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
static void upd_diag(Plugin *pl) { char b[160]; std::snprintf(b, sizeof b, "CPU %.1f %% of one core · %.0f Hz", pl->load.load() * 100, pl->fs);
  if (++pl->diagCnt < 15 && !pl->diagTxt.empty()) return; pl->diagCnt = 0; pl->diagTxt = b; }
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
static bool g_resize_hints(const clap_plugin_t *, clap_gui_resize_hints_t *h) { h->can_resize_horizontally = true; h->can_resize_vertically = true; h->preserve_aspect_ratio = true; h->aspect_ratio_width = (uint32_t)mdgui::FW; h->aspect_ratio_height = (uint32_t)mdgui::TOTALH; return true; }
static bool g_adjust_size(const clap_plugin_t *p, uint32_t *w, uint32_t *h) { double ww = std::max(900.0 * gscale(p), std::min(2800.0 * gscale(p), (double)*w)); *w = (uint32_t)std::lround(ww); *h = (uint32_t)std::lround(ww * mdgui::TOTALH / mdgui::FW); return true; }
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
static uint32_t g_latency(const clap_plugin_t *) { return dfam::LAT; }   // Abwärtstaster der Überabtastung, bei 2- und 4-fach gleich (fest, unabhängig vom Zustand)
static const clap_plugin_latency_t EXT_LATENCY = {g_latency};
// Noteneingang (Instrument): ein Port, CLAP-Noten oder MIDI
static uint32_t np_count(const clap_plugin_t *, bool is_input) { return is_input ? 1 : 0; }
static bool np_get(const clap_plugin_t *, uint32_t i, bool is_input, clap_note_port_info_t *info) { if (!is_input || i != 0) return false; std::memset(info, 0, sizeof *info); info->id = 0;
  info->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI; info->preferred_dialect = CLAP_NOTE_DIALECT_CLAP; std::snprintf(info->name, sizeof info->name, "%s", "Trigger"); return true; }
static const clap_plugin_note_ports_t EXT_NOTES = {np_count, np_get};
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
  if (!std::strcmp(id, CLAP_EXT_NOTE_PORTS)) return &EXT_NOTES; if (!std::strcmp(id, CLAP_EXT_LATENCY)) return &EXT_LATENCY; if (!std::strcmp(id, CLAP_EXT_PARAMS)) return &EXT_PARAMS; if (!std::strcmp(id, CLAP_EXT_AUDIO_PORTS)) return &EXT_PORTS; if (!std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS) || !std::strcmp(id, CLAP_EXT_CONFIGURABLE_AUDIO_PORTS_COMPAT)) return &EXT_CAP; if (!std::strcmp(id, CLAP_EXT_STATE)) return &EXT_STATE; return nullptr; }
static const char *FEATURES[] = {CLAP_PLUGIN_FEATURE_INSTRUMENT, CLAP_PLUGIN_FEATURE_SYNTHESIZER, CLAP_PLUGIN_FEATURE_DRUM_MACHINE, nullptr};
static const clap_plugin_descriptor_t DESC = {CLAP_VERSION_INIT, "de.tonestack.mothersdrummer", "Mothers Drummer (analog percussion synthesizer model)", "tonestack", "", "", "", TS_VERSION, "Semi-modular analog percussion synthesizer modelled on the Moog DFAM: two VCOs with hard sync and FM, noise, 4-pole ladder filter (LP/HP), three decay envelopes, 8-step sequencer with pitch and velocity per step, 24-point patchbay. No schematic of the original is available: ranges and behaviour follow its manual, all tone-shaping values are estimates until measured. Not affiliated with Moog Music.", FEATURES};
static const clap_plugin_t *create(const clap_plugin_factory_t *, const clap_host_t *host, const char *id) {
  if (std::strcmp(id, DESC.id)) return nullptr; Plugin *pl = new Plugin(); pl->host = host; for (int i = 0; i < P_COUNT; i++) pl->val[i].store(PD[i].def); for (auto &x : pl->liveEg) x.store(0);
  pl->plug = {&DESC, pl, pl_init, pl_destroy, pl_activate, pl_deactivate, pl_start, pl_stop, pl_reset, pl_process, pl_ext, pl_main}; return &pl->plug; }
static uint32_t fac_count(const clap_plugin_factory_t *) { return 1; }
static const clap_plugin_descriptor_t *fac_desc(const clap_plugin_factory_t *, uint32_t i) { return i == 0 ? &DESC : nullptr; }
static const clap_plugin_factory_t FACTORY = {fac_count, fac_desc, create};
static bool entry_init(const char *) { return true; } static void entry_deinit() {}
static const void *entry_factory(const char *id) { return std::strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &FACTORY; }
#ifdef TONESTACK_CLAP_FIRST
extern "C" bool mothers_entry_init(const char *p) { return entry_init(p); }
extern "C" void mothers_entry_deinit() { entry_deinit(); }
extern "C" const void *mothers_entry_factory(const char *id) { return entry_factory(id); }
#else
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, entry_init, entry_deinit, entry_factory};
#endif
