// GUI-Test (Mothers Drummer): Plugin laden, Fenster in ein Elternfenster einbetten (Xvfb), Audio rechnen, Mausereignisse senden, Bild speichern.
//   mothersguitest Mothers_Drummer.clap bild.png
// Prüft: Regler ziehen, Mausrad, Doppelklick, alle Schalter, Taster TRIGGER und RUN/STOP (mit Ton), Kabel im Patchfeld (stecken, abziehen, umgekehrt),
// Kästen CLOCK, EXT AUDIO, QUALITY, OUTPUT. Rückgabe 1 bei Abweichung.
#include "clap-1.2.2/include/clap/clap.h"
#include <X11/Xlib.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <dlfcn.h>
#include <cmath>
#include <string>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <cstdlib>
#include <atomic>
#include <vector>
#include "mothers_params.hpp"
using namespace mothers;
static std::atomic<bool> cbReq{false};
static bool ok_timer(const clap_host_t *, uint32_t, clap_id *id) { *id = 1; return true; }
static bool ok_untimer(const clap_host_t *, clap_id) { return true; }
static const clap_host_timer_support_t HT = {ok_timer, ok_untimer};
static void req_flush(const clap_host_t *) {} static void req_rescan(const clap_host_t *, clap_param_rescan_flags) {} static void req_clear(const clap_host_t *, clap_id, clap_param_clear_flags) {}
static const clap_host_params_t HP = {req_rescan, req_clear, req_flush};
static const void *host_ext(const clap_host_t *, const char *id) { if (!strcmp(id, CLAP_EXT_TIMER_SUPPORT)) return &HT; if (!strcmp(id, CLAP_EXT_PARAMS)) return &HP; return nullptr; }
static void host_nop(const clap_host_t *) {}
static void host_cb(const clap_host_t *) { cbReq = true; }
static uint32_t ev0(const clap_input_events_t *) { return 0; } static const clap_event_header_t *evg(const clap_input_events_t *, uint32_t) { return nullptr; }
static bool push(const clap_output_events_t *, const clap_event_header_t *) { return true; }
int main(int argc, char **argv) {
  if (argc < 3) { printf("mothersguitest PLUGIN bild.png\n"); return 1; }
  Display *d = XOpenDisplay(nullptr); if (!d) { printf("kein Display\n"); return 1; }
  Window root = RootWindow(d, DefaultScreen(d)); Window par = XCreateSimpleWindow(d, root, 0, 0, 1400, 800, 0, 0, 0x202020); XMapWindow(d, par); XFlush(d);
  void *lib = dlopen(argv[1], RTLD_NOW); if (!lib) { printf("%s\n", dlerror()); return 2; } auto *entry = (const clap_plugin_entry_t*)dlsym(lib, "clap_entry"); entry->init(argv[1]);
  auto *fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); const clap_plugin_descriptor_t *desc = fac->get_plugin_descriptor(fac, 0);
  clap_host_t host = {CLAP_VERSION_INIT, nullptr, "test", "", "", "1", host_ext, host_nop, host_nop, host_cb};
  const clap_plugin_t *p = fac->create_plugin(fac, &host, desc->id); p->init(p); p->activate(p, 48000, 32, 512); p->start_processing(p);
  auto *gui = (const clap_plugin_gui_t*)p->get_extension(p, CLAP_EXT_GUI); auto *tim = (const clap_plugin_timer_support_t*)p->get_extension(p, CLAP_EXT_TIMER_SUPPORT); auto *params = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS);
  std::vector<float> L(256), R(256), OL(256), OR(256); long pos = 0; double outPk = 0;
  auto audio = [&](int blocks) { for (int b = 0; b < blocks; b++) { for (int i = 0; i < 256; i++) L[i] = R[i] = (float)(0.5 * std::sin(2 * M_PI * 200 * (pos + i) / 48000.0)); pos += 256;
      float *ins[2] = {L.data(), R.data()}, *outs[2] = {OL.data(), OR.data()}; clap_audio_buffer_t ib{}; ib.data32 = ins; ib.channel_count = 2; clap_audio_buffer_t ob{}; ob.data32 = outs; ob.channel_count = 2;
      clap_input_events_t ie = {nullptr, ev0, evg}; clap_output_events_t oe = {nullptr, push}; clap_process_t pr{}; pr.frames_count = 256; pr.steady_time = -1; pr.audio_inputs = &ib; pr.audio_outputs = &ob; pr.audio_inputs_count = 1; pr.audio_outputs_count = 1; pr.in_events = &ie; pr.out_events = &oe;
      p->process(p, &pr); outPk = 0; for (int i = 0; i < 256; i++) outPk = std::max(outPk, (double)std::fabs(OL[i])); }
    if (cbReq.exchange(false)) p->on_main_thread(p); };
  printf("GUI x11: %d\n", gui->is_api_supported(p, CLAP_WINDOW_API_X11, false)); gui->create(p, CLAP_WINDOW_API_X11, false);
  uint32_t w, h; gui->get_size(p, &w, &h); printf("Größe %u x %u\n", w, h); XResizeWindow(d, par, w, h);
  clap_window_t cw{}; cw.api = CLAP_WINDOW_API_X11; cw.x11 = par; gui->set_parent(p, &cw); gui->show(p);
  for (int i = 0; i < 5; i++) { audio(4); tim->on_timer(p, 1); usleep(30000); }
  Window r, pr; Window *ch; unsigned nch; XQueryTree(d, par, &r, &pr, &ch, &nch); Window win = nch ? ch[0] : 0; printf("Kindfenster: %lu\n", (unsigned long)win);
  double tms = 1000; auto send = [&](int type, int x, int y, int button) { XEvent e{}; e.type = type; e.xbutton.window = win; e.xbutton.display = d; e.xbutton.x = x; e.xbutton.y = y; e.xbutton.button = button; tms += 500; e.xbutton.time = (Time)tms; e.xbutton.same_screen = True; if (type == MotionNotify) { e.xmotion.x = x; e.xmotion.y = y; } XSendEvent(d, win, False, 0, &e); XFlush(d); };
  auto tick = [&]() { audio(2); tim->on_timer(p, 1); };
  double s = w / 1600.0; auto kx = [&](double v) { return (int)(v * s); };
  double uu = w / 1200.0; auto ux = [&](double v) { return (int)(v * uu); }; auto uy = [&](double v) { return (int)(240 * s + v * uu); };
  auto click = [&](int x, int y) { send(ButtonPress, x, y, 1); tick(); send(ButtonRelease, x, y, 1); tick(); };
  auto dbl = [&](int x, int y) { XEvent e{}; for (int k = 0; k < 2; k++) { e = XEvent{}; e.type = ButtonPress; e.xbutton.window = win; e.xbutton.display = d; e.xbutton.x = x; e.xbutton.y = y; e.xbutton.button = 1; e.xbutton.time = (Time)(tms + 100 + k * 100); e.xbutton.same_screen = True; XSendEvent(d, win, False, 0, &e); XFlush(d); tick();
      e.type = ButtonRelease; XSendEvent(d, win, False, 0, &e); XFlush(d); tick(); } tms += 1000; };
  auto pv = [&](int id) { for (int i = 0; i < 3; i++) { usleep(10000); tick(); } double v; params->get_value(p, id, &v); return v; };
  int bad = 0; auto chk = [&](const char *what, double got, double want, double tol = 1e-6) { bool ok = std::fabs(got - want) <= tol; if (!ok) bad++; printf("%-46s %g (Soll %g)%s\n", what, got, want, ok ? "" : "   ABWEICHUNG"); };
  // Maße der Oberfläche (mothersgui.hpp): Breite 1600 Einheiten; Regler VCO 1 FREQUENCY 290/118, CUTOFF 200/290, PITCH 1 470/440, VELOCITY 1 470/506
  (void)ux; (void)uy;
  auto ky = kx; auto dragUp = [&](double x, double y, int steps) { send(ButtonPress, kx(x), ky(y), 1); for (int i = 1; i <= steps; i++) { send(MotionNotify, kx(x), ky(y) - i * 8, 0); tick(); } send(ButtonRelease, kx(x), ky(y) - steps * 8, 1); tick(); };
  dragUp(290, 118, 8); { double t = pv(P_VCO1); bool ok = t > 5.5 && t <= 10; if (!ok) bad++; printf("VCO 1 FREQUENCY nach oben gezogen: %g (Soll > 5,5)%s\n", t, ok ? "" : "   ABWEICHUNG"); }
  dbl(kx(290), ky(118)); chk("VCO 1 FREQUENCY Doppelklick: 5", pv(P_VCO1), 5);
  send(ButtonPress, kx(200), ky(290), 4); tick(); chk("CUTOFF Mausrad hoch: 7,2", pv(P_CUT), 7.2, 1e-9);
  send(ButtonPress, kx(200), ky(290), 5); tick(); chk("CUTOFF Mausrad runter: 7", pv(P_CUT), 7, 1e-9);
  send(ButtonPress, kx(470), ky(440), 4); tick(); chk("PITCH 1 Mausrad hoch: ein Halbton (1/12 V)", pv(P_PITCH1), 1.0 / 12, 1e-9);
  dbl(kx(470), ky(440)); chk("PITCH 1 Doppelklick: 0 V", pv(P_PITCH1), 0);
  send(ButtonPress, kx(470), ky(506), 5); tick(); chk("VELOCITY 1 Mausrad runter: 4,8 V", pv(P_VEL1), 4.8, 1e-9); dbl(kx(470), ky(506)); chk("VELOCITY 1 Doppelklick: 5 V", pv(P_VEL1), 5);
  click(kx(352), ky(118)); chk("WAVE VCO 1: Rechteck", pv(P_WAVE1), 1); click(kx(352), ky(118)); chk("WAVE VCO 1: Dreieck", pv(P_WAVE1), 0);
  click(kx(490), ky(118)); chk("HARD SYNC: an", pv(P_SYNC), 1); click(kx(490), ky(118)); chk("HARD SYNC: aus", pv(P_SYNC), 0);
  click(kx(46), ky(298 + 25)); chk("SEQ PITCH MOD unten geklickt: OFF", pv(P_SEQPITCH), 1); click(kx(46), ky(298 + 25)); chk("SEQ PITCH MOD: VCO 2", pv(P_SEQPITCH), 2);
  click(kx(46), ky(298 - 25)); click(kx(46), ky(298 - 25)); chk("SEQ PITCH MOD oben: VCO 1&2", pv(P_SEQPITCH), 0);
  click(kx(380), ky(290)); chk("MODE: HP", pv(P_HP), 1); click(kx(380), ky(290)); chk("MODE: LP", pv(P_HP), 0);
  click(kx(752), ky(290)); chk("VCA EG: SLOW", pv(P_VCAEG), 0); click(kx(752), ky(290)); chk("VCA EG: FAST", pv(P_VCAEG), 1);
  // Taster: TRIGGER im Stand gibt einen Ton, RUN/STOP setzt den Parameter
  audio(400); { bool ok = outPk < 1e-4; if (!ok) bad++; printf("Stand: Ausgang still (Spitze %.2g)%s\n", outPk, ok ? "" : "   ABWEICHUNG"); }
  click(kx(255), ky(462)); { double pkmax = 0; for (int k = 0; k < 20; k++) { audio(1); pkmax = std::max(pkmax, outPk); } bool ok = pkmax > 0.02; if (!ok) bad++; printf("TRIGGER-Taster: Ton (Spitze %.3f, Soll > 0,02)%s\n", pkmax, ok ? "" : "   ABWEICHUNG"); }
  click(kx(175), ky(462)); chk("RUN / STOP: läuft", pv(P_RUN), 1); { double pkmax = 0; for (int k = 0; k < 200; k++) { audio(1); pkmax = std::max(pkmax, outPk); } bool ok = pkmax > 0.02 && pkmax < 2; if (!ok) bad++; printf("Lauf: Ausgang Spitze %.3f (Soll 0,02 … 2)%s\n", pkmax, ok ? "" : "   ABWEICHUNG"); }
  // Patchfeld: Kabel von Ausgang VCO 2 (Spalte 3, Zeile 5) auf Eingang VCF MOD (Spalte 2, Zeile 1) ziehen; Klick auf den belegten Eingang nimmt es ab
  { const int x0 = kx(1490), y0 = ky(66 + 4 * 58), x1 = kx(1340), y1 = ky(66); send(ButtonPress, x0, y0, 1); tick(); for (int i = 1; i <= 6; i++) { send(MotionNotify, x0 + (x1 - x0) * i / 6, y0 + (y1 - y0) * i / 6, 0); tick(); } send(ButtonRelease, x1, y1, 1); tick();
    chk("Kabel VCO 2 → VCF MOD", pv(P_PATCH0 + dfam::I_VCF_MOD), dfam::O_VCO2 + 1);
    cairo_surface_t *xs1 = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); std::string f2 = std::string(argv[2]) + ".kabel.png"; cairo_surface_write_to_png(xs1, f2.c_str()); cairo_surface_destroy(xs1);
    send(ButtonPress, x1, y1, 1); tick(); send(MotionNotify, kx(1250), ky(540), 0); tick(); send(ButtonRelease, kx(1250), ky(540), 1); tick(); chk("Kabel abgezogen und ins Leere gelegt", pv(P_PATCH0 + dfam::I_VCF_MOD), 0);
    // umgekehrt: vom Eingang VCO 1 CV (Spalte 2, Zeile 2) zum Ausgang PITCH (Spalte 3, Zeile 8)
    send(ButtonPress, kx(1340), ky(66 + 58), 1); tick(); send(MotionNotify, kx(1400), ky(300), 0); tick(); send(ButtonRelease, kx(1490), ky(66 + 7 * 58), 1); tick(); chk("Kabel vom Eingang VCO 1 CV zum Ausgang PITCH", pv(P_PATCH0 + dfam::I_VCO1_CV), dfam::O_PITCH + 1);
    send(ButtonPress, kx(1340), ky(66 + 58), 1); tick(); send(ButtonRelease, kx(1340), ky(66 + 58), 1); tick(); chk("Klick auf den belegten Eingang: frei", pv(P_PATCH0 + dfam::I_VCO1_CV), 0);
    // Eingang auf Eingang: nichts
    send(ButtonPress, kx(1190), ky(66), 1); tick(); send(ButtonRelease, kx(1190), ky(66 + 58), 1); tick(); chk("Eingang auf Eingang gezogen: nichts", pv(P_PATCH0 + dfam::I_VCA_CV), 0); }
  click(kx(1160), ky(593)); chk("CLOCK: Host", pv(P_CLOCK), 1); click(kx(1160), ky(593)); chk("CLOCK: intern", pv(P_CLOCK), 0);
  click(kx(1160), ky(621)); chk("EXT AUDIO: Audioeingang", pv(P_PATCH0 + dfam::I_EXT_AUDIO), 10); click(kx(1160), ky(621)); chk("EXT AUDIO: Rauschen", pv(P_PATCH0 + dfam::I_EXT_AUDIO), 0);
  click(kx(1160), ky(649)); chk("QUALITY: 4x", pv(P_QUAL), 1); click(kx(1160), ky(649)); chk("QUALITY: 2x", pv(P_QUAL), 0);
  send(ButtonPress, kx(1470), ky(608), 4); tick(); chk("OUTPUT Mausrad: +0,5 dB", pv(P_OUT), 0.5, 1e-9); dbl(kx(1470), ky(608)); chk("OUTPUT Doppelklick: 0 dB", pv(P_OUT), 0);
  send(MotionNotify, kx(200), ky(290), 0); for (int i = 0; i < 6; i++) tick(); usleep(100000);
  char t[96]; int texts = 0; for (uint32_t id = 0; id < params->count(p); id++) { double v; params->get_value(p, id, &v); clap_param_info_t inf; params->get_info(p, id, &inf); if (params->value_to_text(p, id, v, t, 96)) texts++; if (id < 24 || id >= 55) printf("  %s = %s\n", inf.name, t); }
  chk("Parameter mit Text", texts, P_COUNT);
  cairo_surface_t *xs = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); cairo_surface_write_to_png(xs, argv[2]); cairo_surface_destroy(xs);
  gui->hide(p); gui->destroy(p); p->stop_processing(p); p->deactivate(p); p->destroy(p); entry->deinit(); dlclose(lib); XCloseDisplay(d);
  printf("%s\n", bad ? "FEHLER" : "alle Prüfungen bestanden"); return bad ? 1 : 0;
}
