// Prüft den Zwischenspeicher der ersten Impulsantwort im Blech-140-Plugin (ab 1.9): eine zweite Instanz mit derselben Abtastrate und DECAY-Stellung
// übernimmt die Impulsantwort der ersten und muss Bit für Bit dasselbe ausgeben wie eine, die sie selbst gerechnet hat; dazu die Zeiten fürs Aktivieren.
//   blechcache build/Blech_140.clap     Rückgabe 0 = bitgleich und aus dem Speicher deutlich schneller, 1 = Abweichung
#include "clap-1.2.2/include/clap/clap.h"
#include <dlfcn.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

static const void *host_ext(const clap_host_t *, const char *) { return nullptr; }
static void host_nop(const clap_host_t *) {}
struct Ev { clap_event_param_value_t e; };
static std::vector<Ev> g_ev;
static uint32_t isz(const clap_input_events_t *) { return (uint32_t)g_ev.size(); }
static const clap_event_header_t *iget(const clap_input_events_t *, uint32_t i) { return &g_ev[i].e.header; }
static bool opush(const clap_output_events_t *, const clap_event_header_t *) { return true; }
using Clock = std::chrono::steady_clock;

struct Run { std::vector<float> out; double actMs; };
// eine Instanz: DECAY setzen (vor dem Aktivieren über flush), aktivieren, 3 s Rauschstoß + Ausklang rendern
static Run render(const clap_plugin_factory_t *f, const char *id, double fs, double decay) {
  clap_host_t host{CLAP_VERSION_INIT, nullptr, "blechcache", "tonestack", "", "1", host_ext, host_nop, host_nop, host_nop};
  const clap_plugin_t *p = f->create_plugin(f, &host, id); p->init(p);
  auto *par = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS);
  g_ev.clear(); Ev ev{}; ev.e.header = {sizeof ev.e, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}; ev.e.param_id = 0; ev.e.note_id = -1; ev.e.port_index = -1; ev.e.channel = -1; ev.e.key = -1; ev.e.value = decay; g_ev.push_back(ev);
  clap_input_events_t ie{nullptr, isz, iget}; clap_output_events_t oe{nullptr, opush}; par->flush(p, &ie, &oe); g_ev.clear();
  auto t0 = Clock::now(); p->activate(p, fs, 1, 512); double act = std::chrono::duration<double, std::milli>(Clock::now() - t0).count(); p->start_processing(p);
  const int N = 512, blocks = (int)(4 * fs / N); std::vector<float> iL(N), iR(N), oL(N), oR(N); std::mt19937 rng(7); std::normal_distribution<float> g(0, 0.2f);
  Run r; r.actMs = act; r.out.reserve((size_t)blocks * N * 2);
  for (int b = 0; b < blocks; b++) {
    for (int k = 0; k < N; k++) { bool on = b * N + k < 0.3 * fs; iL[k] = on ? g(rng) : 0.f; iR[k] = on ? g(rng) : 0.f; }
    float *ip[2] = {iL.data(), iR.data()}, *op[2] = {oL.data(), oR.data()};
    clap_audio_buffer_t ib{ip, nullptr, 2, 0, 0}, ob{op, nullptr, 2, 0, 0};
    clap_process_t pr{}; pr.steady_time = (int64_t)b * N; pr.frames_count = N; pr.audio_inputs = &ib; pr.audio_inputs_count = 1; pr.audio_outputs = &ob; pr.audio_outputs_count = 1; pr.in_events = &ie; pr.out_events = &oe;
    p->process(p, &pr); for (int k = 0; k < N; k++) { r.out.push_back(oL[k]); r.out.push_back(oR[k]); }
  }
  p->stop_processing(p); p->deactivate(p); p->destroy(p); return r;
}

int main(int argc, char **argv) {
  if (argc < 2) { std::fprintf(stderr, "blechcache Blech_140.clap\n"); return 2; }
  void *h = dlopen(argv[1], RTLD_NOW); if (!h) { std::fprintf(stderr, "%s\n", dlerror()); return 2; }
  auto *entry = (const clap_plugin_entry_t*)dlsym(h, "clap_entry"); entry->init(argv[1]);
  auto *f = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); const char *id = f->get_plugin_descriptor(f, 0)->id;
  int bad = 0;
  for (double fs : {44100.0, 96000.0}) for (double decay : {2.0, 3.7}) {
    Run a = render(f, id, fs, decay);   // rechnet die Impulsantwort (erster Eintrag für fs/decay)
    Run b = render(f, id, fs, decay);   // aus dem Speicher
    double peak = 0; for (float v : a.out) peak = std::max(peak, (double)std::fabs(v));
    bool same = a.out.size() == b.out.size() && std::memcmp(a.out.data(), b.out.data(), a.out.size() * sizeof(float)) == 0;
    bool fast = b.actMs < 0.5 * a.actMs;
    std::printf("%6.0f Hz, DECAY %.1f s: aktivieren %.0f ms gerechnet, %.0f ms aus dem Speicher; Ausgabe %s (Spitze %.3f)%s\n", fs, decay, a.actMs, b.actMs,
                same ? "bitgleich" : "ABWEICHEND", peak, fast ? "" : " – NICHT SCHNELLER");
    if (!same || !fast || peak < 1e-3) bad = 1;
  }
  entry->deinit(); std::printf("%s\n", bad ? "Zwischenspeicher: FEHLER" : "Zwischenspeicher: bitgleich und schneller"); return bad;
}
