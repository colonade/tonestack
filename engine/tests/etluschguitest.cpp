// GUI-Test (Etlusch): Plugin laden, Fenster in ein Elternfenster einbetten (Xvfb), Audio rechnen, Mausereignisse senden, Bild speichern.
//   etluschguitest Etlusch.clap bild.png
// Prüft: PHASING ziehen, Mausrad auf FEEDBACK, Doppelklick (Grundstellung), Kippschalter LFO/MANUAL, RESO-Trimmer (logarithmisch, Doppelklick 47 kΩ),
// Schalter QUALITY, ALLPASS C, OUTPUTS im Modellstreifen, LEVEL, OUTPUT; die Lampe glüht (Fenster heller als ohne Licht). Rückgabe 1 bei Abweichung.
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
  if (argc < 3) { printf("etluschguitest PLUGIN bild.png\n"); return 1; }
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
  // Parameter: 0 PHASING, 1 OSC. PERIOD, 2 FEEDBACK, 3 MODULATION, 4 MODE, 5 RESO, 6 LOWLIM, 7 RANGE, 8 C, 9 OUTPUTS, 10 LEVEL, 11 OUTPUT, 12 QUALITY
  // Knöpfe PHASING 520, OSC. PERIOD 680, FEEDBACK 840, MODULATION 1000 (y 132); Trimmer RESO 1300, LOWLIM 1410, RANGE 1520 (y 128); Kippschalter 1120/128
  send(ButtonPress, kx(520), kx(132), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(520), kx(132) - i * 10, 0); tick(); } send(ButtonRelease, kx(520), kx(32), 1); tick();
  { double t = pv(0); bool ok = t > 6 && t <= 10; if (!ok) bad++; printf("PHASING nach oben gezogen: %g (Soll > 6)%s\n", t, ok ? "" : "   ABWEICHUNG"); }
  dbl(kx(520), kx(132)); chk("PHASING Doppelklick: 6", pv(0), 6);
  send(ButtonPress, kx(840), kx(132), 4); tick(); chk("FEEDBACK Mausrad hoch: 3,2", pv(2), 3.2, 1e-9);
  send(ButtonPress, kx(1000), kx(132), 5); tick(); chk("MODULATION Mausrad runter: 4,8", pv(3), 4.8, 1e-9);
  click(kx(1120), kx(128)); chk("Kippschalter: MANUAL", pv(4), 1); click(kx(1120), kx(128)); chk("Kippschalter: LFO", pv(4), 0);
  send(ButtonPress, kx(1300), kx(128), 1); for (int i = 1; i <= 10; i++) { send(MotionNotify, kx(1300), kx(128) - i * 10, 0); tick(); } send(ButtonRelease, kx(1300), kx(28), 1); tick();
  { double r = pv(5); bool ok = r > 128 && r <= 470 && r == std::round(r); if (!ok) bad++; printf("RESO nach oben (über die Schwelle): %g kOhm (Soll > 128, ganz)%s\n", r, ok ? "" : "   ABWEICHUNG"); }
  dbl(kx(1300), kx(128)); chk("RESO Doppelklick: 47 kOhm", pv(5), 47);
  send(ButtonPress, kx(1520), kx(128), 4); tick(); chk("RANGE Mausrad: 490 Ohm", pv(7), 490);
  click(ux(1080), uy(54)); chk("QUALITY: 4x", pv(12), 1); click(ux(1080), uy(54)); chk("QUALITY: 2x", pv(12), 0);
  click(ux(1080), uy(82)); chk("ALLPASS C: 33 nF", pv(8), 3); for (int k = 0; k < 4; k++) click(ux(1080), uy(82)); chk("ALLPASS C: nach fünf Klicks wieder 22 nF", pv(8), 2);
  chk("OUTPUTS: Grundwert echtes Stereo (ab 1.1)", pv(9), 2); click(ux(1080), uy(110)); chk("OUTPUTS: Mischung auf beiden", pv(9), 0); click(ux(1080), uy(110)); chk("OUTPUTS: wie das Gerät", pv(9), 1); click(ux(1080), uy(110)); chk("OUTPUTS: echtes Stereo", pv(9), 2);
  send(ButtonPress, ux(820), uy(62), 1); for (int i = 1; i <= 5; i++) { send(MotionNotify, ux(820), uy(62) - i * 6, 0); tick(); } send(ButtonRelease, ux(820), uy(32), 1); tick(); { double l = pv(10); bool ok = l > 0; if (!ok) bad++; printf("LEVEL hoch: %g (Soll > 0)%s\n", l, ok ? "" : "   ABWEICHUNG"); }
  send(ButtonPress, ux(920), uy(62), 1); for (int i = 1; i <= 5; i++) { send(MotionNotify, ux(920), uy(62) - i * 6, 0); tick(); } send(ButtonRelease, ux(920), uy(32), 1); tick(); { double o = pv(11); bool ok = o > 0; if (!ok) bad++; printf("OUTPUT hoch: %g (Soll > 0)%s\n", o, ok ? "" : "   ABWEICHUNG"); }
  dbl(ux(820), uy(62)); dbl(ux(920), uy(62));
  audio(40); printf("Ausgang Spitze: %.3f\n", outPk); if (!(outPk > 0.01 && outPk < 5)) bad++;
  send(MotionNotify, kx(840), kx(132), 0); for (int i = 0; i < 6; i++) tick(); usleep(200000);
  // Lampenfenster: mittlere Helligkeit innen deutlich über dem dunklen Glas der Frontplatte (Lampe im LFO-Betrieb vorgeheizt)
  { cairo_surface_t *xs0 = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h); cairo_t *cc = cairo_create(im); cairo_set_source_surface(cc, xs0, 0, 0); cairo_paint(cc); cairo_destroy(cc); cairo_surface_flush(im);
    const unsigned char *px = cairo_image_surface_get_data(im); const int st = cairo_image_surface_get_stride(im); double sum = 0; int n = 0;
    for (int y = kx(110); y < kx(140); y++) for (int x = kx(335); x < kx(365); x++) { const unsigned char *q = px + y * st + x * 4; sum += q[2]; n++; }
    const double rmean = sum / std::max(1, n); bool ok = rmean > 90; if (!ok) bad++; printf("Lampenfenster glüht: Rotanteil %.0f (Soll > 90; dunkles Glas etwa 40)%s\n", rmean, ok ? "" : "   ABWEICHUNG");
    cairo_surface_destroy(im); cairo_surface_destroy(xs0); }
  char t[96]; for (uint32_t id = 0; id < params->count(p); id++) { double v; params->get_value(p, id, &v); clap_param_info_t inf; params->get_info(p, id, &inf); params->value_to_text(p, id, v, t, 96); printf("  %s = %s\n", inf.name, t); }
  cairo_surface_t *xs = cairo_xlib_surface_create(d, par, DefaultVisual(d, DefaultScreen(d)), w, h); cairo_surface_write_to_png(xs, argv[2]); cairo_surface_destroy(xs);
  gui->hide(p); gui->destroy(p); p->stop_processing(p); p->deactivate(p); p->destroy(p); entry->deinit(); dlclose(lib); XCloseDisplay(d);
  printf("%s\n", bad ? "FEHLER" : "alle Prüfungen bestanden"); return bad ? 1 : 0;
}
