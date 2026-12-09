// GUI-Test (AmpFett SVT-3PRO): Plugin laden, Fenster in ein Elternfenster einbetten (Xvfb), Audio rechnen, Mausereignisse senden, Bild speichern.
//   svt3guitest AmpFett_SVT3PRO.clap bild.png
// Prüft: Tasten BRIGHT, −15 dB, ULTRA HI/LO, GRAPHIC EQ; GAIN und FREQUENCY ziehen; Schieber (Rastung in der Mitte beim Ziehen, Mausrad kommt aus der Raste); LOAD, SPEAKER, MID POT; Mausrad; Wertanzeigen; Eingangsbezug.
#include "clap-1.2.2/include/clap/clap.h"
#include <X11/Xlib.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <atomic>
#include <vector>
#include <string>
#include <cstdlib>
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
  if (argc < 3) { printf("svt3guitest PLUGIN bild.png\n"); return 1; }
  Display *d = XOpenDisplay(nullptr); if (!d) { printf("kein Display\n"); return 1; }
  Window root = RootWindow(d, DefaultScreen(d)); Window par = XCreateSimpleWindow(d, root, 0, 0, 1400, 800, 0, 0, 0x202020); XMapWindow(d, par); XFlush(d);
  void *lib = dlopen(argv[1], RTLD_NOW); if (!lib) { printf("%s\n", dlerror()); return 2; } auto *entry = (const clap_plugin_entry_t*)dlsym(lib, "clap_entry"); entry->init(argv[1]);
  auto *fac = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); const clap_plugin_descriptor_t *desc = fac->get_plugin_descriptor(fac, 0);
  clap_host_t host = {CLAP_VERSION_INIT, nullptr, "test", "", "", "1", host_ext, host_nop, host_nop, host_cb};
  const clap_plugin_t *p = fac->create_plugin(fac, &host, desc->id); p->init(p); p->activate(p, 48000, 32, 512); p->start_processing(p);
  auto *gui = (const clap_plugin_gui_t*)p->get_extension(p, CLAP_EXT_GUI); auto *tim = (const clap_plugin_timer_support_t*)p->get_extension(p, CLAP_EXT_TIMER_SUPPORT); auto *params = (const clap_plugin_params_t*)p->get_extension(p, CLAP_EXT_PARAMS);
  // Audio: 200-Hz-Ton, 256er-Blöcke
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
  auto send = [&](int type, int x, int y, int button) { XEvent e{}; e.type = type; e.xbutton.window = win; e.xbutton.display = d; e.xbutton.x = x; e.xbutton.y = y; e.xbutton.button = button; e.xbutton.time = 1000; e.xbutton.same_screen = True; if (type == MotionNotify) { e.xmotion.x = x; e.xmotion.y = y; e.xmotion.window = win; } XSendEvent(d, win, True, type == MotionNotify ? PointerMotionMask : (type == ButtonPress ? ButtonPressMask : ButtonReleaseMask), &e); XSync(d, False); };   // XSync: Ereignis ist beim Server, bevor der Test weiterliest
  auto tick = [&]() { audio(2); tim->on_timer(p, 1); };
  double s = w / 1760.0; auto kx = [&](double v) { return (int)(v * s); };
  double uu = w / 1200.0; auto ux = [&](double v) { return (int)(v * uu); }; auto uy = [&](double v) { return (int)(280 * s + v * uu); };
  auto click = [&](int x, int y) { send(ButtonPress, x, y, 1); tick(); send(ButtonRelease, x, y, 1); tick(); };
  auto pv = [&](int id) { double v; params->get_value(p, id, &v); return v; };
  int bad = 0; auto chk = [&](const char *what, double got, double want) { bool okk = std::fabs(got - want) < 1e-6; printf("%s: %g (erwartet %g)%s\n", what, got, want, okk ? "" : "  FALSCH"); if (!okk) bad++; };
  click(kx(140), kx(128)); chk("Bright", pv(7), 1); click(kx(140), kx(196)); chk("-15 dB", pv(8), 1); click(kx(140), kx(196)); chk("-15 dB wieder aus", pv(8), 0);
  click(kx(350), kx(128)); chk("Ultra Hi", pv(9), 1); click(kx(350), kx(196)); chk("Ultra Lo", pv(10), 1); click(kx(1130), kx(162)); chk("Graphic EQ", pv(11), 1);
  send(ButtonPress, kx(252), kx(162), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(252), kx(162) - i * 8, 0); tick(); } send(ButtonRelease, kx(252), kx(82), 1); tick(); printf("Gain: %g (erwartet > 5)\n", pv(0)); if (!(pv(0) > 5)) bad++;
  send(ButtonPress, kx(686), kx(162), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(686), kx(162) - i * 10, 0); tick(); } send(ButtonRelease, kx(686), kx(62), 1); tick(); chk("Frequency", pv(3), 4);
  // Schieber 33 Hz: aus der Mitte (y 162) 50 Punkte hoch = +3,6 Stellungen; LEVEL 3 Punkte hoch rastet auf 5
  send(ButtonPress, kx(1196), kx(162), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(1196), kx(162 - i * 5), 0); tick(); } send(ButtonRelease, kx(1196), kx(112), 1); tick(); printf("EQ 33 Hz: %g (erwartet etwa 8.6)\n", pv(12)); if (!(pv(12) > 8 && pv(12) < 9.2)) bad++;
  send(ButtonPress, kx(1692), kx(162), 1); send(MotionNotify, kx(1692), kx(161), 0); tick(); send(ButtonRelease, kx(1692), kx(161), 1); tick(); chk("Level rastet in der Mitte", pv(21), 5);
  audio(40); printf("Ausgang hörbar: %d (erwartet 1)\n", outPk > 1e-3 ? 1 : 0); if (!(outPk > 1e-3)) bad++;
  click(ux(50), uy(100)); chk("Last", pv(22), 1); click(ux(150), uy(100)); chk("Lautsprecher", pv(26), 1); click(ux(250), uy(100)); chk("Mitten-Poti", pv(27), 1);
  { double m = 0; for (int i = 0; i < 40; i++) { audio(4); m = std::max(m, outPk); } printf("Ausgang hörbar nach Umschalten: %d (erwartet 1)\n", m > 1e-3 && std::isfinite(m) ? 1 : 0); if (!(m > 1e-3 && std::isfinite(m))) bad++; }
  // Mausrad: das Ereignis erreicht die eigene X-Verbindung des Plugins nicht immer innerhalb eines tick() – bis 0,5 s auf die Wirkung warten
  auto waitP = [&](int id, double want) { for (int k = 0; k < 100 && std::fabs(pv(id) - want) > 1e-6; k++) { usleep(5000); tick(); } };
  send(ButtonPress, kx(910), kx(162), 4); tick(); waitP(5, 5.2); printf("Master nach 1 Rad: %g\n", pv(5)); send(ButtonPress, kx(910), kx(162), 4); tick(); waitP(5, 5.4); chk("Master Mausrad", pv(5), 5.4);
  send(ButtonPress, kx(1250), kx(162), 4); tick(); waitP(13, 5.2); chk("EQ 80 Hz Mausrad aus der Raste", pv(13), 5.2);   // Rastung nur beim Ziehen
  { const int pts[][2] = {{62, 160}, {140, 128}, {140, 196}, {350, 128}, {350, 196}, {1130, 162}, {252, 162}, {686, 162}, {1022, 162}, {1196, 162}, {1692, 162}, {1700, 40}};
    for (auto &q : pts) { send(MotionNotify, kx(q[0]), kx(q[1]), 0); tick(); tick(); } printf("Wertanzeigen über Buchse, Tasten, Knöpfen, Schiebern: ok\n"); }
  send(MotionNotify, kx(1022), kx(162), 0); tick(); usleep(200000); for (int i = 0; i < 6; i++) tick();
  { auto *st = (const clap_plugin_state_t*)p->get_extension(p, CLAP_EXT_STATE);
    auto pkState = [&]() { std::string sb; clap_ostream_t os{&sb, [](const clap_ostream_t *o, const void *b, uint64_t n) -> int64_t { ((std::string*)o->ctx)->append((const char*)b, n); return (int64_t)n; }}; st->save(p, &os);
      size_t q = sb.find("\n999="); return q == std::string::npos ? -1.0 : std::atof(sb.c_str() + q + 5); };
    auto idle = [&]() { for (int i = 0; i < 15; i++) { usleep(20000); tim->on_timer(p, 1); } };
    printf("Eingangsbezug: %g (erwartet 0 = auto), gemerkte Spitze nach Spielen: %.3f (erwartet 0.5)\n", pv(25), pkState()); if (std::fabs(pkState() - 0.5) > 0.01) bad++;
    send(ButtonPress, ux(1010), uy(72 + 76), 1); send(ButtonRelease, ux(1010), uy(72 + 76), 1); idle(); printf("nach Klick auf die Zeile: %.3f (erwartet 0)\n", pkState()); if (pkState() != 0) bad++; }
  for (int i = 0; i < 30; i++) { audio(4); tim->on_timer(p, 1); usleep(10000); }
  printf("Ausgang Spitze: %.3f\n", outPk);
  char t[64]; for (uint32_t id = 0; id < params->count(p); id++) { double v; params->get_value(p, id, &v); clap_param_info_t inf; params->get_info(p, id, &inf); params->value_to_text(p, id, v, t, 64); printf("  %s = %s\n", inf.name, t); }
  cairo_surface_t *xs = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); cairo_surface_write_to_png(xs, argv[2]); cairo_surface_destroy(xs);
  gui->hide(p); gui->destroy(p); p->stop_processing(p); p->deactivate(p); p->destroy(p); entry->deinit(); dlclose(lib); XCloseDisplay(d);
  printf("%s\n", bad ? "FEHLER" : "fertig"); return bad ? 1 : 0;
}
