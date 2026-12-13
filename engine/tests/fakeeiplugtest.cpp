// Prüfungen der Plugin-Hülle der FakeEi MFC42 (ab 1.6, Befunde der Baugruppenprüfung K3, W38, W40):
//   Texteingabe in den Einheiten der Anzeige, BEAT als Zahl, Zustand mit Leerzeichen und ohne Quality, Bypass (verzögerter Eingang, ohne Klick),
//   Schlafen bei gleichbleibendem Grundrauschen (DISTORTION, LEVEL 0 dBu).
//   fakeeiplugtest PLUGIN.clap      Rückgabe 0 = alles passt
#include "clap-1.2.2/include/clap/clap.h"
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int fails = 0;
static void chk(bool ok, const char *what) { if (!ok) { fails++; std::printf("  ABWEICHUNG: %s\n", what); } }
static std::vector<clap_event_param_value_t> EVS;
static uint32_t ev_size(const clap_input_events_t *) { return (uint32_t)EVS.size(); }
static const clap_event_header_t *ev_get(const clap_input_events_t *, uint32_t i) { return &EVS[i].header; }
static bool out_push(const clap_output_events_t *, const clap_event_header_t *) { return true; }
static const void *host_ext(const clap_host_t *, const char *) { return nullptr; }
static void host_nop(const clap_host_t *) {}
static void addParam(uint32_t id, double v) { clap_event_param_value_t e{}; e.header.size = sizeof e; e.header.type = CLAP_EVENT_PARAM_VALUE; e.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
  e.param_id = id; e.value = v; e.note_id = -1; e.port_index = -1; e.channel = -1; e.key = -1; EVS.push_back(e); }
struct MemIn { std::string d; size_t pos = 0; };
static int64_t memRead(const clap_istream_t *st, void *buf, uint64_t n) { MemIn *m = (MemIn*)st->ctx; uint64_t k = std::min<uint64_t>(n, m->d.size() - m->pos); std::memcpy(buf, m->d.data() + m->pos, k); m->pos += k; return (int64_t)k; }

struct Host {
  void *lib = nullptr; const clap_plugin_entry_t *entry = nullptr; const clap_plugin_t *p = nullptr; const clap_plugin_params_t *params = nullptr; const clap_plugin_state_t *state = nullptr;
  clap_host_t host = {CLAP_VERSION_INIT, nullptr, "fakeeiplugtest", "", "", "1", host_ext, host_nop, host_nop, host_nop};
  std::vector<float> l, r, ol, orr;
  bool open(const char *path) { lib = dlopen(path, RTLD_NOW); if (!lib) { std::printf("dlopen: %s\n", dlerror()); return false; }
    entry = (const clap_plugin_entry_t*)dlsym(lib, "clap_entry"); entry->init(path); auto *fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    p = fac->create_plugin(fac, &host, fac->get_plugin_descriptor(fac, 0)->id); p->init(p);
    params = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS); state = (const clap_plugin_state_t*)p->get_extension(p, CLAP_EXT_STATE); return p && params && state; }
  bool load(const std::string &s) { MemIn m; m.d = s; clap_istream_t is{&m, memRead}; return state->load(p, &is); }
  double get(uint32_t id) { double v = 0; params->get_value(p, id, &v); return v; }
  void activate(double fs, uint32_t maxb) { p->activate(p, fs, 1, maxb); p->start_processing(p); l.assign(maxb, 0); r.assign(maxb, 0); ol.assign(maxb, 0); orr.assign(maxb, 0); }
  void run(const float *x, float *y, int m) { for (int i = 0; i < m; i++) l[i] = r[i] = x ? x[i] : 0.f;
    float *ins[2] = {l.data(), r.data()}, *outs[2] = {ol.data(), orr.data()};
    clap_audio_buffer_t ib{}; ib.data32 = ins; ib.channel_count = 2; clap_audio_buffer_t ob{}; ob.data32 = outs; ob.channel_count = 2;
    clap_input_events_t in_ev = {nullptr, ev_size, ev_get}; clap_output_events_t out_ev = {nullptr, out_push};
    clap_process_t pr{}; pr.frames_count = (uint32_t)m; pr.steady_time = -1; pr.audio_inputs = &ib; pr.audio_outputs = &ob; pr.audio_inputs_count = 1; pr.audio_outputs_count = 1; pr.in_events = &in_ev; pr.out_events = &out_ev;
    p->process(p, &pr); EVS.clear(); if (y) for (int i = 0; i < m; i++) y[i] = ol[i]; }
  void close() { p->stop_processing(p); p->deactivate(p); p->destroy(p); entry->deinit(); dlclose(lib); }
};
// Parameter-Nummern wie engine/src/fakeei_params.hpp
enum { P_MCUT = 0, P_PAN = 3, P_MLEV = 2, P_SCUT = 6, P_LINK = 11, P_DEPTH = 18, P_RATE = 19, P_LRPH = 20, P_ATT = 21, P_REL = 24, P_CLK = 26, P_TEMPO = 27, P_BEAT = 28,
       P_PHSPD = 31, P_DISON = 33, P_DISOUT = 34, P_MAIN = 39, P_LEVEL = 41, P_QUAL = 43, P_BYPASS = 44 };

int main(int argc, char **argv) {
  if (argc < 2) { std::printf("fakeeiplugtest PLUGIN.clap\n"); return 2; }
  std::printf("[text] Eingabe in den Einheiten der Anzeige\n");
  { Host H; if (!H.open(argv[1])) return 2;
    auto t2v = [&](uint32_t id, const char *t, double &v) { return H.params->text_to_value(H.p, id, t, &v); };
    auto v2t = [&](uint32_t id, double v) { char b[128] = {}; H.params->value_to_text(H.p, id, v, b, sizeof b); return std::string(b); };
    // want: Text, der in der Anzeige vorkommen muss; bei Einheiten (x > 0) stattdessen der Wert in Klammern in dieser Einheit auf 1 % genau (die Anzeige
    // rechnet aus der auf 0,1 gerundeten Reglerstellung)
    struct C { uint32_t id; const char *in, *want; double x; } cs[] = { {P_MCUT, "500 Hz", " Hz)", 500}, {P_SCUT, "1.2 kHz", " kHz)", 1.2}, {P_MCUT, "2,5k", " kHz)", 2.5},
      {P_ATT, "100 ms", " ms)", 100}, {P_REL, "1.5 s", " s)", 1.5}, {P_RATE, "2 Hz", " Hz)", 2}, {P_PHSPD, "0.5 Hz", " Hz)", 0.5}, {P_MLEV, "-6 dB", " dB)", -6}, {P_DISOUT, "-12 dB", " dB)", -12},
      {P_LRPH, "90 deg", " deg)", 90}, {P_MCUT, "96", "96 (", 0}, {P_MCUT, "96 (2.5 kHz)", "96 (", 0}, {P_BEAT, "4", "1/4", 0}, {P_BEAT, "8", "1/8", 0}, {P_BEAT, "16", "1/16", 0},
      {P_BEAT, "1/2", "1/2", 0}, {P_BEAT, "2/1", "2/1", 0}, {P_TEMPO, "121.4", "121 BPM", 0} };
    for (auto &c : cs) { double v = -1; const bool ok = t2v(c.id, c.in, v); const std::string t = ok ? v2t(c.id, v) : std::string("(abgelehnt)"); bool good = ok && t.find(c.want) != std::string::npos;
      if (good && c.x != 0) { const size_t q = t.find('('); const double y = q == std::string::npos ? NAN : std::atof(t.c_str() + q + 1); good = std::fabs(y / c.x - 1) < 0.01; }
      std::printf("  %2u %-14s → %8.3f → %s\n", c.id, c.in, v, t.c_str()); chk(good, c.in); }
    double v; const bool pan = t2v(P_PAN, "500 Hz", v); std::printf("  PAN „500 Hz“: %s\n", pan ? "angenommen" : "abgelehnt"); chk(!pan, "unbekannte Einheit angenommen");
    H.p->destroy(H.p); H.entry->deinit(); dlclose(H.lib); }
  std::printf("[zustand] Leerzeichen, Quality fehlt / vorhanden\n");
  { Host H; if (!H.open(argv[1])) return 2; const double q0 = H.get(P_QUAL);
    const bool a = H.load(" 0 = 70\n6 =50\r\n"); const double m = H.get(P_MCUT), s = H.get(P_SCUT), q1 = H.get(P_QUAL); const bool b = H.load("43=1\n"); const double q2 = H.get(P_QUAL);
    std::printf("  neu: Quality %.0f; „ 0 = 70“, „6 =50“: %s, CUTOFF %.0f / %.0f, Quality ohne Eintrag %.0f; „43=1“: %s, Quality %.0f\n", q0, a ? "geladen" : "abgelehnt", m, s, q1, b ? "geladen" : "abgelehnt", q2);
    chk(q0 == 1 && a && m == 70 && s == 50 && q1 == 0 && b && q2 == 1, "Zustand");
    H.p->destroy(H.p); H.entry->deinit(); dlclose(H.lib); }
  std::printf("[bypass] Eingang um die Laufzeit verzögert, Umschalten ohne Klick\n");
  { Host H; if (!H.open(argv[1])) return 2; H.load("44=1\n"); const int B = 256, n = 256 * 188; H.activate(48000, B); std::vector<float> x(n), y(n);
    // Sinus nahe 220 Hz mit einer ganzen Zahl an Perioden je Durchgang, damit die Durchgänge lückenlos aneinanderpassen
    const double fq = std::round(220.0 * n / 48000) * 48000 / n; for (int i = 0; i < n; i++) x[i] = (float)(0.3 * std::sin(2 * M_PI * fq * i / 48000.0));
    for (int p = 0; p < n; p += B) H.run(&x[p], &y[p], B);
    int bad = 0; for (int i = 64; i < n; i++) bad += y[i] != x[i - 64]; std::printf("  Bypass an: %d von %d Abtastwerten ungleich dem Eingang (64 verzögert)\n", bad, n - 64); chk(bad == 0, "Bypass nicht bitgleich");
    // aus und wieder an: größter Schritt gegen den Lauf
    double run = 0; for (int i = 1; i < n; i++) run = std::max(run, (double)std::fabs(y[i] - y[i - 1]));
    double sw = 0; for (int k = 0; k < 2; k++) { addParam(P_BYPASS, k ? 1 : 0); for (int p = 0; p < n; p += B) H.run(&x[p], &y[p], B); for (int i = 1; i < n; i++) sw = std::max(sw, (double)std::fabs(y[i] - y[i - 1])); }
    std::printf("  aus und wieder an: größter Schritt %.4f (im Lauf %.4f)\n", sw, run); chk(sw < 3 * run, "Bypass klickt");
    H.close(); }
  std::printf("[schlafen] Stille am Eingang bei DISTORTION und LEVEL 0 dBu\n");
  { for (int k = 0; k < 2; k++) { Host H; if (!H.open(argv[1])) return 2;
      H.load(k == 0 ? "33=1\n34=127\n39=10\n" : "41=0\n39=10\n"); const int B = 512; H.activate(48000, B); std::vector<float> y(B); double pk1 = 0; long zero = 0;
      for (int b = 0; b < 48000 * 5 / B; b++) { H.run(nullptr, y.data(), B); bool z = true; for (float v : y) { if (v != 0) z = false; if (b > 48000 / B && b < 48000 * 2 / B) pk1 = std::max(pk1, (double)std::fabs(v)); } zero += z; }
      std::printf("  %s: Grundrauschen %.1f dBFS, nach 5 s %s (%ld stille Blöcke)\n", k == 0 ? "DISTORTION 127, MAIN 10" : "LEVEL 0 dBu, MAIN 10", 20 * std::log10(pk1 + 1e-30), zero > 0 ? "schläft" : "wach", zero);
      chk(pk1 > 3e-5 && zero > 0, "schläft nicht"); H.close(); } }
  std::printf(fails ? "fakeeiplugtest: %d ABWEICHUNG(EN)\n" : "fakeeiplugtest: bestanden\n", fails); return fails ? 1 : 0; }
