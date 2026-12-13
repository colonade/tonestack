// GUI-Test (FakeEi MFC42): Plugin laden, Fenster in ein Elternfenster einbetten (Xvfb), Audio rechnen, Mausereignisse senden, Bild speichern.
//   fakeeiguitest FakeEi_MFC42.clap bild.png
// Prüft: CUTOFF ziehen (stufenlos 0 … 127, ab 1.4), Doppelklick, Mausrad auf RESONANCE, Poltasten (nochmals drücken = aus; Mono 8 und Stereo 4 lösen einander ab),
// Typtasten, LFO/ENV, WAVE, CLOCK, TAP (Tempo aus dem Abstand der letzten zwei Drücke), RATE (schaltet auf freien Takt), BEAT, TRIGGER (gehalten), INPUT ROUTING, LEVEL, OUTPUT, QUALITY. Rückgabe 1 bei Abweichung.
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
  if (argc < 3) { printf("fakeeiguitest PLUGIN bild.png\n"); return 1; }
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
  double s = w / 1840.0; auto kx = [&](double v) { return (int)(v * s); };
  double uu = w / 1200.0; auto ux = [&](double v) { return (int)(v * uu); }; auto uy = [&](double v) { return (int)(340 * s + v * uu); };
  auto click = [&](int x, int y) { send(ButtonPress, x, y, 1); tick(); send(ButtonRelease, x, y, 1); tick(); };
  auto dbl = [&](int x, int y) { XEvent e{}; for (int k = 0; k < 2; k++) { e = XEvent{}; e.type = ButtonPress; e.xbutton.window = win; e.xbutton.display = d; e.xbutton.x = x; e.xbutton.y = y; e.xbutton.button = 1; e.xbutton.time = (Time)(tms + 100 + k * 100); e.xbutton.same_screen = True; XSendEvent(d, win, False, 0, &e); XFlush(d); tick();
      e.type = ButtonRelease; XSendEvent(d, win, False, 0, &e); XFlush(d); tick(); } tms += 1000; };
  auto pv = [&](int id) { for (int i = 0; i < 3; i++) { usleep(10000); tick(); } double v; params->get_value(p, id, &v); return v; };
  int bad = 0; auto chk = [&](const char *what, double got, double want, double tol = 1e-6) { bool ok = std::fabs(got - want) <= tol; if (!ok) bad++; printf("%-46s %g (Soll %g)%s\n", what, got, want, ok ? "" : "   ABWEICHUNG"); };
  // Parameter (fakeeiparams.hpp): 0 Mono cutoff, 1 Mono res, 4 Mono poles, 5 Mono type, 9 Stereo poles, 10 Stereo type, 13 Modulation, 14 Wave, 25 Trigger,
  // 26 Clock, 27 Tempo, 28 Beat, 40 Routing, 41 LEVEL, 42 OUTPUT, 43 Quality. Lage: engine/gen/fakeeigeo_gen.h
  const int Y1 = 112, Y2 = 222, Y3 = 294;
  send(ButtonPress, kx(250), kx(Y1), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(250), kx(Y1) - i * 6, 0); tick(); } send(ButtonRelease, kx(250), kx(Y1) - 60, 1); tick();
  { double t = pv(0); bool ok = t > 96 && t <= 127; if (!ok) bad++; printf("Mono CUTOFF hoch gezogen: %g (Soll > 96)%s\n", t, ok ? "" : "   ABWEICHUNG"); }
  dbl(kx(250), kx(Y1)); chk("Mono CUTOFF Doppelklick", pv(0), 96);
  // stufenlos (ab 1.4): ein kurzer Zug ergibt keinen ganzen Wert
  send(ButtonPress, kx(250), kx(Y1), 1); for (int i = 1; i <= 3; i++) { send(MotionNotify, kx(250), kx(Y1) - i, 0); tick(); } send(ButtonRelease, kx(250), kx(Y1) - 3, 1); tick();
  { double t = pv(0); bool ok = t > 96 && t < 100 && t != std::round(t); if (!ok) bad++; printf("Mono CUTOFF 3 Pixel gezogen: %g (Soll stufenlos, 96 … 100)%s\n", t, ok ? "" : "   ABWEICHUNG"); }
  dbl(kx(250), kx(Y1)); chk("Mono CUTOFF Doppelklick", pv(0), 96);
  send(ButtonPress, kx(335), kx(Y1), 4); tick(); chk("Mono RESONANCE Mausrad hoch", pv(1), 26);
  click(kx(370), kx(Y2)); chk("Mono 4 Pole", pv(4), 2); click(kx(370), kx(Y2)); chk("Mono 4 Pole nochmals: aus", pv(4), 0);
  click(kx(790), kx(Y2)); chk("Stereo 4 Pole", pv(9), 2); click(kx(410), kx(Y2)); chk("Mono 8 Pole", pv(4), 3); chk("Stereo bleibt gewählt (gesperrt)", pv(9), 2);
  click(kx(790), kx(Y2)); chk("Stereo 4 Pole löst Mono 8 ab: Stereo", pv(9), 2); chk("Mono auf 4 Pole", pv(4), 2);
  click(kx(330), kx(Y2)); chk("Mono 2 Pole: Stereo auf 2 Pole", pv(9), 1); chk("Mono 2 Pole", pv(4), 1);
  click(kx(920), kx(Y2)); chk("Stereo Bandpass", pv(10), 2); click(kx(580), kx(Y2)); chk("Mono Notch", pv(5), 3);
  click(kx(1128), kx(Y2)); chk("LFO", pv(13), 1); click(kx(1172), kx(Y2)); chk("ENV", pv(13), 2); click(kx(1172), kx(Y2)); chk("ENV nochmals: aus", pv(13), 0);
  click(kx(1232), kx(Y2)); chk("WAVE: Rechteck", pv(14), 1);
  click(kx(1100), kx(Y3)); chk("CLOCK: Host → Rate", pv(26), 0);
  click(kx(1040), kx(Y3)); click(kx(1040), kx(Y3)); chk("TAP zweimal (1 s Abstand): 60 BPM", pv(27), 60); chk("TAP schaltet auf Tempo", pv(26), 1);
  // ab 1.6: Tempo aus den letzten zwei Drücken (Anleitung S. 15; ein Mittel über drei Drücke mit 1 s und 0,5 s ergäbe 80); Drehen an RATE schaltet auf RATE
  tms -= 500; click(kx(1040), kx(Y3)); chk("TAP dritter Druck nach 0,5 s: 120 BPM", pv(27), 120);
  { const double r0 = pv(19); send(ButtonPress, kx(1105), kx(Y1), 4); tick(); chk("RATE Mausrad hoch: zwei Schritte", pv(19), r0 + 2, 1e-9); chk("RATE schaltet auf freien Takt", pv(26), 0); }
  click(kx(1390), kx(Y3)); chk("BEAT 1/16", pv(28), 5);
  click(kx(1128), kx(Y2)); chk("LFO vor TRIGGER", pv(13), 1);
  send(ButtonPress, kx(1452), kx(Y2), 1); tick(); chk("TRIGGER gehalten", pv(25), 1); chk("TRIGGER schaltet LFO/ENV ab (Anleitung)", pv(13), 0); send(ButtonRelease, kx(1452), kx(Y2), 1); tick(); chk("TRIGGER losgelassen", pv(25), 0);
  click(kx(116), kx(Y3 - 4)); chk("INPUT ROUTING: Mono", pv(40), 1); click(kx(116), kx(Y3 - 4)); click(kx(116), kx(Y3 - 4)); chk("INPUT ROUTING: zurück auf Stereo", pv(40), 0);
  send(ButtonPress, ux(900), uy(62), 1); for (int i = 1; i <= 5; i++) { send(MotionNotify, ux(900), uy(62) - i * 6, 0); tick(); } send(ButtonRelease, ux(900), uy(32), 1); tick(); { double l = pv(41); bool ok = l > 16; if (!ok) bad++; printf("LEVEL hoch: %g (Soll > 16)%s\n", l, ok ? "" : "   ABWEICHUNG"); }
  send(ButtonPress, ux(1100), uy(62), 1); for (int i = 1; i <= 5; i++) { send(MotionNotify, ux(1100), uy(62) - i * 6, 0); tick(); } send(ButtonRelease, ux(1100), uy(32), 1); tick(); { double o = pv(42); bool ok = o > 0; if (!ok) bad++; printf("OUTPUT hoch: %g (Soll > 0)%s\n", o, ok ? "" : "   ABWEICHUNG"); }
  click(ux(1150), uy(134)); chk("QUALITY 2x (Grundwert ab 1.6: 4x)", pv(43), 0); click(ux(1150), uy(134)); chk("QUALITY zurück auf 4x", pv(43), 1);
  click(kx(840), kx(Y2)); chk("Stereo Tiefpass", pv(10), 0); click(kx(1128), kx(Y2)); click(kx(1560), kx(Y2));
  audio(80); printf("Ausgang Spitze: %.3f\n", outPk); if (!(outPk > 0.01 && outPk < 5)) bad++;
  // 96 kHz: QUALITY 4x läuft als 2x, die Oberfläche sagt es (ab 1.6)
  p->stop_processing(p); p->deactivate(p); p->activate(p, 96000, 32, 512); p->start_processing(p);
  send(MotionNotify, kx(250), kx(112), 0); for (int i = 0; i < 6; i++) tick(); usleep(200000);
  char t[96]; for (uint32_t id = 0; id < params->count(p); id++) { double v; params->get_value(p, id, &v); clap_param_info_t inf; params->get_info(p, id, &inf); params->value_to_text(p, id, v, t, 96); printf("  %s = %s\n", inf.name, t); }
  cairo_surface_t *xs = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); cairo_surface_write_to_png(xs, argv[2]); cairo_surface_destroy(xs);
  gui->hide(p); gui->destroy(p); p->stop_processing(p); p->deactivate(p); p->destroy(p); entry->deinit(); dlclose(lib); XCloseDisplay(d);
  printf("%s\n", bad ? "FEHLER" : "alle Prüfungen bestanden"); return bad ? 1 : 0;
}
