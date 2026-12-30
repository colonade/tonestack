// Prüfprogramm für das Plugin Mothers Drummer (wie ein Host, ohne Oberfläche): Takt des Hosts (Sechzehntel auf den Abtastwert, unabhängig von der
// Blockgröße, Schritt folgt der Liedposition), RUN/STOP als Parameterereignis mitten im Block, Zustand speichern und laden.
//   motherstest Mothers_Drummer.clap        Rückgabe 1 bei Abweichung
//   motherstest Mothers_Drummer.clap render datei.f32   2 s Ablauf als f32 (mono) für den Vergleich mit dem WebAssembly-Kern
#include "clap-1.2.2/include/clap/clap.h"
#include "mothers_params.hpp"
#include <dlfcn.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace mothers;
static int bad = 0;
static void chk(const char *what, double got, double lo, double hi) { const bool ok = got >= lo && got <= hi; if (!ok) bad++; std::printf("%s %-64s %10.6g  [%g … %g]\n", ok ? "ok  " : "FEHL", what, got, lo, hi); }
static const void *host_ext(const clap_host_t *, const char *) { return nullptr; }
static void host_nop(const clap_host_t *) {}
struct Ev { uint32_t at; int id; double v; };   // id −1: Note an (v = Taste)
union AnyEv { clap_event_header_t h; clap_event_param_value_t p; clap_event_note_t n; };
struct EvList { std::vector<AnyEv> e; };
static uint32_t ev_size(const clap_input_events_t *l) { return (uint32_t)((EvList*)l->ctx)->e.size(); }
static const clap_event_header_t *ev_get(const clap_input_events_t *l, uint32_t i) { return &((EvList*)l->ctx)->e[i].h; }
static bool ev_push(const clap_output_events_t *, const clap_event_header_t *) { return true; }
struct Buf { std::string s; size_t pos = 0; };
static int64_t st_write(const clap_ostream_t *o, const void *b, uint64_t n) { ((Buf*)o->ctx)->s.append((const char*)b, (size_t)n); return (int64_t)n; }
static int64_t st_read(const clap_istream_t *i, void *b, uint64_t n) { Buf *q = (Buf*)i->ctx; const size_t k = std::min((size_t)n, q->s.size() - q->pos); std::memcpy(b, q->s.data() + q->pos, k); q->pos += k; return (int64_t)k; }

struct Inst {
  const clap_plugin_t *p = nullptr; const clap_plugin_params_t *par = nullptr; const clap_plugin_state_t *st = nullptr; double fs = 48000; long long pos = 0; std::vector<Ev> pend;
  void open(const clap_plugin_factory_t *fac, const clap_host_t *host) { pos = 0; const clap_plugin_descriptor_t *d = fac->get_plugin_descriptor(fac, 0); p = fac->create_plugin(fac, host, d->id); p->init(p); p->activate(p, fs, 1, 4096); p->start_processing(p);
    par = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS); st = (const clap_plugin_state_t*)p->get_extension(p, CLAP_EXT_STATE); }
  void close() { p->stop_processing(p); p->deactivate(p); p->destroy(p); }
  void set(int id, double v, uint32_t at = 0) { pend.push_back({at, id, v}); }
  // n Abtastwerte in Blöcken; playing: Host läuft ab Schlag beat0 (beim ersten Aufruf) mit bpm; blockOf(i) = Größe des i-ten Blocks
  template <class F> void render(std::vector<float> &y, long n, bool playing, double bpm, double beat0, F blockOf) {
    long done = 0; int bi = 0; std::vector<float> l(4096), r(4096), in(4096, 0.f);
    while (done < n) { const uint32_t bs = (uint32_t)std::min<long>(n - done, std::max(1, std::min(4096, blockOf(bi++))));
      EvList el; for (const Ev &e : pend) if (e.at < bs) { AnyEv a; std::memset(&a, 0, sizeof a);
        if (e.id < 0) { clap_event_note_t &q = a.n; q.header.size = sizeof q; q.header.type = CLAP_EVENT_NOTE_ON; q.header.space_id = CLAP_CORE_EVENT_SPACE_ID; q.header.time = e.at; q.note_id = -1; q.port_index = 0; q.channel = 0; q.key = (int16_t)e.v; q.velocity = 0.8; }
        else { clap_event_param_value_t &v = a.p; v.header.size = sizeof v; v.header.type = CLAP_EVENT_PARAM_VALUE; v.header.space_id = CLAP_CORE_EVENT_SPACE_ID; v.header.time = e.at; v.param_id = (clap_id)e.id; v.value = e.v; v.note_id = -1; v.port_index = -1; v.channel = -1; v.key = -1; }
        el.e.push_back(a); }
      std::stable_sort(el.e.begin(), el.e.end(), [](const AnyEv &x, const AnyEv &y) { return x.h.time < y.h.time; });
      { std::vector<Ev> rest; for (Ev e : pend) if (e.at >= bs) { e.at -= bs; rest.push_back(e); } pend.swap(rest); }
      clap_input_events_t ie = {&el, ev_size, ev_get}; clap_output_events_t oe = {nullptr, ev_push};
      float *ins[2] = {in.data(), in.data()}, *outs[2] = {l.data(), r.data()}; clap_audio_buffer_t ib{}; ib.data32 = ins; ib.channel_count = 2; clap_audio_buffer_t ob{}; ob.data32 = outs; ob.channel_count = 2;
      clap_event_transport_t tr{}; tr.header.size = sizeof tr; tr.header.type = CLAP_EVENT_TRANSPORT; tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | (playing ? CLAP_TRANSPORT_IS_PLAYING : 0); tr.tempo = bpm;
      tr.song_pos_beats = (clap_beattime)std::llround((beat0 + (double)pos * bpm / 60 / fs) * (double)CLAP_BEATTIME_FACTOR);
      clap_process_t pr{}; pr.frames_count = bs; pr.steady_time = -1; pr.transport = &tr; pr.audio_inputs = &ib; pr.audio_outputs = &ob; pr.audio_inputs_count = 1; pr.audio_outputs_count = 1; pr.in_events = &ie; pr.out_events = &oe;
      p->process(p, &pr); for (uint32_t i = 0; i < bs; i++) { y.push_back(l[i]); if (l[i] != r[i]) bad++; } done += bs; if (playing) pos += bs; } }
};
// Einsätze: erster Abtastwert über der Schwelle nach mindestens gap Abtastwerten darunter
static std::vector<long> onsets(const std::vector<float> &y, double thr, long gap) { std::vector<long> o; long quiet = gap; for (size_t i = 0; i < y.size(); i++) { if (std::fabs(y[i]) > thr) { if (quiet >= gap) o.push_back((long)i); quiet = 0; } else quiet++; } return o; }
static void drums(Inst &a) { a.set(P_VCADEC, 0); a.set(P_VCFDEC, 1); a.set(P_VCODEC, 1); a.set(P_VOL, 10); a.set(P_LVL1, 10); a.set(P_CUT, 10); a.set(P_WAVE1, 1); }

int main(int argc, char **argv) {
  if (argc < 2) { std::printf("motherstest PLUGIN\n"); return 1; }
  void *lib = dlopen(argv[1], RTLD_NOW); if (!lib) { std::printf("%s\n", dlerror()); return 2; } auto *entry = (const clap_plugin_entry_t*)dlsym(lib, "clap_entry"); entry->init(argv[1]);
  auto *fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); clap_host_t host = {CLAP_VERSION_INIT, nullptr, "test", "", "", "1", host_ext, host_nop, host_nop, host_nop};
  const long SIX = 6000;   // Sechzehntel bei 120 BPM und 48 kHz
  // Ablauf für den Vergleich mit dem WebAssembly-Kern (engine/tests/motherswasm.js): motherstest PLUGIN render datei.f32
  if (argc >= 4 && !std::strcmp(argv[2], "render")) { Inst a; a.open(fac, &host); a.set(P_LVL2, 5); a.set(P_FM, 3); a.set(P_SYNC, 1); a.set(P_VCO2, 6.3); a.set(P_RES, 6); a.set(P_VCFEG, 3); a.set(P_TEMPO, 6); a.set(P_LVLN, 2); a.set(P_VCFMOD, 1);
    for (int i = 0; i < 8; i++) { a.set(P_PITCH1 + i, ((i * 5) % 8 - 3.5) * 0.4); a.set(P_VEL1 + i, 1 + (i * 3) % 5); } a.set(P_PATCH0 + dfam::I_VCA_DECAY, dfam::O_VELOCITY + 1); a.set(P_RUN, 1); a.set(P_QUAL, 1, 48000);
    std::vector<float> y; a.render(y, 96000, false, 120, 0, [](int) { return 128; }); a.close(); FILE *f = std::fopen(argv[3], "wb"); if (!f) return 2; std::fwrite(y.data(), sizeof(float), y.size(), f); std::fclose(f);
    entry->deinit(); dlclose(lib); std::printf("%zu Abtastwerte nach %s\n", y.size(), argv[3]); return 0; }
  // 1. Takt des Hosts: 16 Einsätze in 2 s, jeder 12 Abtastwerte (Laufzeit) nach dem Sechzehntel; gleich bei jeder Blockgröße
  std::vector<float> ref;
  { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); a.render(ref, 96000, true, 120, 0, [](int) { return 64; }); a.close();
    const std::vector<long> o = onsets(ref, 0.01, 400); chk("Host-Takt: Einsätze in 2 s", (double)o.size(), 16, 16); long worst = 0; for (size_t k = 0; k < o.size(); k++) worst = std::max(worst, std::labs(o[k] - ((long)k * SIX + 12)));
    chk("Host-Takt: größte Abweichung vom Sechzehntel + Laufzeit (Abtastwerte; Schwelle 0,01 im Anstieg)", (double)worst, 0, 12);
    long jit = 0; for (size_t k = 1; k < o.size(); k++) jit = std::max(jit, std::labs((o[k] - o[k - 1]) - SIX)); chk("Host-Takt: Abstand der Einsätze weicht von 6000 ab um (Abtastwerte)", (double)jit, 0, 0); }
  { const int sizes[] = {1, 333, 4096, 77}; for (int z = 0; z < 4; z++) { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); std::vector<float> y; unsigned x = 7u + z;
      a.render(y, 96000, true, 120, 0, [&](int) { if (z == 3) { x = x * 1664525u + 1013904223u; return (int)(1 + (x >> 16) % 700); } return sizes[z]; }); a.close();
      char t[80]; std::snprintf(t, sizeof t, z == 3 ? "Host-Takt: zufällige Blockgrößen bitgleich zu 64" : "Host-Takt: Blockgröße %d bitgleich zu 64", sizes[z]);
      chk(t, y.size() == ref.size() && std::memcmp(y.data(), ref.data(), ref.size() * sizeof(float)) == 0, 1, 1); } }
  // 2. Host steht: still; RUN aus bei laufendem Host: still
  { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); std::vector<float> y; a.render(y, 24000, false, 120, 0, [](int) { return 256; }); a.close(); double pk = 0; for (float v : y) pk = std::max(pk, (double)std::fabs(v)); chk("Host steht: Ausgang still", pk, 0, 1e-9); }
  { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 0); std::vector<float> y; a.render(y, 24000, true, 120, 0, [](int) { return 256; }); a.close(); double pk = 0; for (float v : y) pk = std::max(pk, (double)std::fabs(v)); chk("Host läuft, RUN aus: Ausgang still", pk, 0, 1e-9); }
  // 3. Start mitten im Sechzehntel (Schlag 0,1): erster Einsatz am nächsten Sechzehntel (Schlag 0,25 = 3600 Abtastwerte)
  { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); std::vector<float> y; a.render(y, 24000, true, 120, 0.1, [](int) { return 100; }); a.close(); const std::vector<long> o = onsets(y, 0.01, 400);
    chk("Start bei Schlag 0,1: erster Einsatz (Abtastwert)", o.empty() ? -1 : (double)o[0], 3600 + 8, 3600 + 24); }
  // 4. Schritt folgt der Liedposition: nur Schritt 5 hat VELOCITY; Start bei Schlag 1 → sofort, Start bei Schlag 0 → nach vier Sechzehnteln
  for (int k = 0; k < 2; k++) { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); for (int i = 0; i < 8; i++) a.set(P_VEL1 + i, i == 4 ? 5 : 0); std::vector<float> y; a.render(y, 48000, true, 120, k ? 0 : 1, [](int) { return 128; }); a.close();
    const std::vector<long> o = onsets(y, 0.01, 400); const long want = (k ? 4 * SIX : 0) + 12; chk(k ? "Start bei Schlag 0: Schritt 5 nach vier Sechzehnteln" : "Start bei Schlag 1: Schritt 5 sofort", o.empty() ? -1 : (double)o[0], (double)want - 4, (double)want + 12);
    chk(k ? "  Einsätze in 1 s (ein Durchlauf)" : "  Einsätze in 1 s (Schritt 5 einmal)", (double)o.size(), 1, 1); }
  // 5. Eigener Takt: RUN als Ereignis bei Abtastwert 1000 mitten im Block → Einsatz dort (+ Laufzeit); Stopp danach: still
  { Inst a; a.open(fac, &host); drums(a); a.set(P_TEMPO, 5); a.set(P_RUN, 1, 1000); std::vector<float> y; a.render(y, 48000, false, 120, 0, [](int) { return 4096; }); const std::vector<long> o = onsets(y, 0.01, 400);
    chk("RUN bei Abtastwert 1000: erster Einsatz", o.empty() ? -1 : (double)o[0], 1008, 1024); chk("eigener Takt TEMPO 5 (22,1 Schritte/s): Einsätze in 1 s", (double)o.size(), 21, 23);
    a.set(P_RUN, 0); std::vector<float> z; a.render(z, 48000, false, 120, 0, [](int) { return 512; }); double pk = 0; for (size_t i = 24000; i < z.size(); i++) pk = std::max(pk, (double)std::fabs(z[i])); chk("RUN aus: nach 0,5 s still", pk, 0, 1e-6); a.close(); }
  // 5a. Takt des Hosts bei krummen Werten (44,1 kHz, 137,3 BPM, Start bei Schlag 0,37): die Sechzehntel liegen zwischen den Abtastwerten
  { std::vector<float> r0; for (int z = 0; z < 3; z++) { Inst a; a.fs = 44100; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); std::vector<float> y; unsigned x = 5u;
      a.render(y, 88200, true, 137.3, 0.37, [&](int) { if (z == 2) { x = x * 1664525u + 1013904223u; return (int)(1 + (x >> 16) % 900); } return z ? 1 : 64; }); a.close();
      if (z == 0) { r0 = y; const std::vector<long> o = onsets(y, 0.01, 400); chk("Host-Takt 137,3 BPM / 44,1 kHz: Einsätze in 2 s", (double)o.size(), 18, 19); }
      else chk(z == 1 ? "  Blockgröße 1 bitgleich zu 64" : "  zufällige Blockgrößen bitgleich zu 64", y.size() == r0.size() && std::memcmp(y.data(), r0.data(), r0.size() * sizeof(float)) == 0, 1, 1); } }
  // 5b. Buchse RUN/STOP: belegt bestimmt das Gate, nach dem Ziehen des Kabels gilt wieder der Parameter RUN
  { const int PRUN = P_PATCH0 + dfam::I_RUN_STOP; Inst a; a.open(fac, &host); drums(a); a.set(P_TEMPO, 5); a.set(PRUN, dfam::O_VELOCITY + 1); std::vector<float> y; a.render(y, 24000, false, 120, 0, [](int) { return 256; });
    chk("RUN/STOP ← VELOCITY (5 V), RUN aus: läuft (Einsätze in 0,5 s)", (double)onsets(y, 0.01, 400).size(), 9, 12);
    a.set(PRUN, 0); y.clear(); a.render(y, 48000, false, 120, 0, [](int) { return 256; }); std::vector<float> tail(y.begin() + 12000, y.end()); chk("Kabel gezogen, RUN aus: steht (Einsätze nach 0,25 s)", (double)onsets(tail, 0.01, 400).size(), 0, 0);
    a.set(PRUN, dfam::O_VCA_EG + 1); a.set(P_RUN, 1); y.clear(); a.render(y, 24000, false, 120, 0, [](int) { return 256; }); chk("RUN/STOP ← VCA EG (0 V), RUN an: steht", (double)onsets(y, 0.01, 400).size(), 0, 0);
    a.set(PRUN, 0); y.clear(); a.render(y, 48000, false, 120, 0, [](int) { return 256; }); chk("Kabel gezogen, RUN an: läuft (Einsätze in 1 s)", (double)onsets(y, 0.01, 400).size(), 21, 23); a.close(); }
  // 5c. QUALITY im Lauf umschalten: der Lauf geht ohne Neubeginn weiter (Einsätze im gleichen Abstand über den Wechsel hinweg)
  { Inst a; a.open(fac, &host); drums(a); a.set(P_CLOCK, 1); a.set(P_RUN, 1); a.set(P_QUAL, 1, 30000); a.set(P_QUAL, 0, 60000); std::vector<float> y; a.render(y, 96000, true, 120, 0, [](int) { return 512; }); a.close();
    const std::vector<long> o = onsets(y, 0.01, 400); long jit = 0; for (size_t k = 1; k < o.size(); k++) jit = std::max(jit, std::labs((o[k] - o[k - 1]) - SIX)); chk("QUALITY 2x → 4x → 2x im Lauf: 16 Einsätze", (double)o.size(), 16, 16); chk("  Abstand weicht von 6000 ab um höchstens", (double)jit, 0, 2); }
  // 5d. Instrument: ein Noteneingang; Note an löst im Stand den aktuellen Schritt aus (wie TRIGGER), auf den Abtastwert
  { Inst a; a.open(fac, &host); auto *np = (const clap_plugin_note_ports_t*)a.p->get_extension(a.p, CLAP_EXT_NOTE_PORTS); chk("Noteneingang vorhanden", np && np->count(a.p, true) == 1 && np->count(a.p, false) == 0, 1, 1);
    drums(a); a.set(-1, 60, 2000); a.set(-1, 64, 14000); std::vector<float> y; a.render(y, 24000, false, 120, 0, [](int) { return 4096; }); a.close(); const std::vector<long> o = onsets(y, 0.01, 400);
    chk("zwei Noten: zwei Einsätze", (double)o.size(), 2, 2); chk("erste Note bei Abtastwert 2000: Einsatz", o.empty() ? -1 : (double)o[0], 2008, 2024); chk("zweite Note bei 14000: Einsatz", o.size() < 2 ? -1 : (double)o[1], 14008, 14024); }
  // 6. Zustand: speichern, in einer neuen Instanz laden, alle Werte gleich; unlesbarer Zustand wird abgelehnt
  { Inst a; a.open(fac, &host); uint32_t n = a.par->count(a.p); unsigned x = 99; std::vector<double> want(n);
    for (uint32_t id = 0; id < n; id++) { clap_param_info_t inf; a.par->get_info(a.p, id, &inf); x = x * 1664525u + 1013904223u; double v = inf.min_value + (inf.max_value - inf.min_value) * ((x >> 8) % 1000) / 999.0; if (inf.flags & CLAP_PARAM_IS_STEPPED) v = std::round(v); want[id] = v; a.set((int)id, v); }
    std::vector<float> y; a.render(y, 512, false, 120, 0, [](int) { return 256; }); Buf b; clap_ostream_t os = {&b, st_write}; chk("Zustand speichern", a.st->save(a.p, &os), 1, 1);
    Inst c; c.open(fac, &host); clap_istream_t is = {&b, st_read}; chk("Zustand laden", c.st->load(c.p, &is), 1, 1); double worst = 0; for (uint32_t id = 0; id < n; id++) { double v = 0; c.par->get_value(c.p, id, &v); worst = std::max(worst, std::fabs(v - want[id])); }
    chk("Zustand: größte Abweichung der 58 Werte", worst, 0, 1e-12); chk("Zahl der Parameter", n, P_COUNT, P_COUNT);
    Buf g; g.s = "kein Zustand"; clap_istream_t ig = {&g, st_read}; chk("unlesbarer Zustand: abgelehnt", c.st->load(c.p, &ig), 0, 0); a.close(); c.close(); }
  entry->deinit(); dlclose(lib); std::printf("%d Abweichungen\n", bad); return bad ? 1 : 0;
}
