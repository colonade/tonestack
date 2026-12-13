// Oberfläche der FakeEi MFC42, gezeichnet mit Cairo (drawTo): unter Linux im X11-Fenster (im Host eingebettet), auf dem Mac über cairo_cg.hpp/macview.mm,
// unter Windows über cairo_win.hpp/winview.cpp.
// Oben die gezeichnete Frontplatte (engine/tools/fakeei_panel.py, eigene Gestaltung) mit Zeigern, Leuchten und Tempoanzeige; darunter der Modellstreifen
// (Aussteuerung der Filterzellen und des Ausgangs, LEVEL, OUTPUT, Zustand) und der Frequenzgang der Filter mit Ausgangs-EQ (Kleinsignal, ohne Modulation).
#pragma once
#ifndef TS_VERSION
#define TS_VERSION "?"
#endif
#include "platform.hpp"
#if defined(__APPLE__)
#include "cairo_cg.hpp"
#include "macview.h"
#elif defined(_WIN32)
#include "cairo_win.hpp"
#include "macview.h"
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#endif
#include <chrono>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <functional>
#include "fakeei_params.hpp"
#include "fakeeigeo_gen.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "fakeeipanel_jpg.h"
#include "widgets.hpp"

namespace fegui {
using namespace fakeei;
constexpr double PI = 3.14159265358979323846;
static const int KPARAM[KK_N] = {P_MCUT, P_MRES, P_MLEV, P_PAN, P_MINP, P_SCUT, P_SRES, P_SLEV, P_SINP, P_DEPTH, P_RATE, P_LRPH, P_ATT, P_DEC, P_SUS, P_REL, P_PHSPD, P_PHDEP, P_DISOUT, P_HIGH, P_LOW, P_MAIN};
constexpr double FW = FEW, FH = FEH;
constexpr double STRIPU = 150;
constexpr double PLOTU = 300;
static const double TOTALH = FH + (STRIPU + PLOTU) * FW / tsw::UW;
constexpr double LV_X = 900, OUT_X = 1100, KN_Y = 62;   // LEVEL, OUTPUT im Modellstreifen
// Schalter QUALITY (2×/4× Überabtastung) im Modellstreifen: Rechteck in UI-Einheiten
constexpr double QX = 1010, QY = 124, QW = 180, QH = 20;
constexpr int NF = 160;
inline double freqAt(int i) { return 20 * std::pow(1000.0, (double)i / (NF - 1)); }
// Anzeige der Firmware (Zustand vom Audiofaden): Tempo (für den Takt des Hosts), Modulation 0 … 1, Taktphase, ob gerechnet wird
struct Live { double tempo = 120, mod = 0, phase = 0, hz = 2; bool running = false; };
// TAP-Leuchte an: im ersten Teil des Schlags, mindestens 70 ms lang (sonst sähe der 33-ms-Takt der Oberfläche schnelle Schläge nicht)
inline bool tapOn(const Live &l) { return l.running && l.phase < std::max(0.15, 0.07 * l.hz); }

#ifdef TS_OWNVIEW
struct Gui : tsmac::Client {
  void *win = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0; std::function<void()> onTick;
#else
struct Gui {
  Display *dpy = nullptr; Window win = 0, parent = 0; cairo_surface_t *xs = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0;
#endif
  std::function<double(int)> getP; std::function<void(int,double)> setP; std::function<std::string()> diag; std::function<void(int,bool)> gesture;
  std::function<void(std::vector<double>&, std::vector<double>&)> computeCurves; std::function<void(double*)> peaks; std::function<void(Live&)> live;
  // Abtastrate des Hosts (für die wirksame Überabtastung, ab 1.6)
  std::function<double()> rate;
  std::vector<double> curve, refCurve; std::string curveKey; double pk[3] = {0, 0, 0}; Live lv;
  ~Gui() { if (img) cairo_surface_destroy(img); if (base) cairo_surface_destroy(base); }
  template <class... A> static void sapp(char *b, size_t cap, int &n, const char *f, A... a) { if (n < 0 || (size_t)n >= cap - 1) return; int k = std::snprintf(b + n, cap - n, f, a...); if (k > 0) n = (int)std::min((size_t)(n + k), cap - 1); }
  int drag = -1; double dragY0 = 0, dragV0 = 0; int hover = -1; double lastClick = 0; int lastClickId = -2; int held = -1;
  std::vector<double> taps;   // Zeitpunkte der letzten TAP-Drücke (s)
  // Trefferkennungen: 0 … KK_N−1 Knöpfe, 100 + Taste, 50 LEVEL, 51 OUTPUT (Modellstreifen)
  double scale() const { return (double)W / FW; }
  double uscale() const { return (double)W / tsw::UW; }
  void toLower(double x, double y, double &lx, double &ly) const { double u = uscale(); lx = x / u; ly = (y - FH * scale()) / u; }
  void loadImg() {
    if (!img) { int iw, ih, nch; unsigned char *px = stbi_load_from_memory(FEPANEL_JPG, (int)FEPANEL_JPG_LEN, &iw, &ih, &nch, 3);
      img = cairo_image_surface_create(CAIRO_FORMAT_RGB24, iw, ih); unsigned char *dst = cairo_image_surface_get_data(img); int stride = cairo_image_surface_get_stride(img);
      for (int y = 0; y < ih; y++) for (int x = 0; x < iw; x++) { unsigned char *s = px + (y * iw + x) * 3; unsigned char *t = dst + y * stride + x * 4; t[0] = s[2]; t[1] = s[1]; t[2] = s[0]; t[3] = 255; }
      cairo_surface_mark_dirty(img); stbi_image_free(px); }
  }
#ifdef TS_OWNVIEW
  bool attach(void *parentView, int w, int h) { W = w; H = h; loadImg(); win = tsmac::create(parentView, w, h, this); return win != nullptr; }
  void show() { tsmac::show(win); }
  void hide() { tsmac::hide(win); }
  void resize(int w, int h) { W = w; H = h; tsmac::setSize(win, w, h); }
  void destroy() { if (win) { tsmac::destroy(win); win = nullptr; } if (base) { cairo_surface_destroy(base); base = nullptr; } }
  void draw() { tsmac::redraw(win); }
  void drawCG(void *cg, double, double) override { cairo_t *c = cairo_cg_create((CGContextRef)cg); drawTo(c); cairo_destroy(c); }
  bool mouse(int kind, double x, double y, int button, double t) override { return onMouse(kind, x, y, button, t); }
  bool tick() override { if (onTick) onTick(); std::string sig = signature(); if (sig != lastSig) { lastSig = sig; return true; } return false; }
#else
  bool init(Display *d, Window par, int w, int h) {
    dpy = d; parent = par; W = w; H = h;
    int scr = DefaultScreen(dpy); XSetWindowAttributes a{}; a.event_mask = ExposureMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | LeaveWindowMask | StructureNotifyMask; a.background_pixmap = None;
    win = XCreateWindow(dpy, par ? par : RootWindow(dpy, scr), 0, 0, w, h, 0, CopyFromParent, InputOutput, CopyFromParent, CWEventMask | CWBackPixmap, &a);
    xs = cairo_xlib_surface_create(dpy, win, DefaultVisual(dpy, scr), w, h);
    loadImg();
    return true;
  }
  void show() { if (win && xs) { XMapWindow(dpy, win); XFlush(dpy); } }
  void hide() { if (win) { XUnmapWindow(dpy, win); XFlush(dpy); } }
  void resize(int w, int h) { W = w; H = h; if (win && xs) { XResizeWindow(dpy, win, w, h); cairo_xlib_surface_set_size(xs, w, h); } }
  void destroy() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } if (base) { cairo_surface_destroy(base); base = nullptr; } if (win) { XDestroyWindow(dpy, win); win = 0; } }
#endif
  static void setrgb(cairo_t *c, int hex, double a = 1) { cairo_set_source_rgba(c, ((hex >> 16) & 255) / 255.0, ((hex >> 8) & 255) / 255.0, (hex & 255) / 255.0, a); }
  int ip(int id) const { double v = getP(id); if (!std::isfinite(v)) v = PD[id].def; return (int)std::lround(std::max(PD[id].lo, std::min(PD[id].hi, v))); }
  double u01(int k) const { const PDef &d = PD[KPARAM[k]]; return (getP(KPARAM[k]) - d.lo) / (d.hi - d.lo); }
  // wirksame Polzahl (wie mfc::routeOf): Mono 8 Pole sperrt den Stereokanal, Stereo 4 Pole den Monokanal
  int effM() const { int m = ip(P_MPOLE), s = ip(P_SPOLE); return m == 3 ? 3 : s == 2 ? 0 : m; }
  int effS() const { int m = ip(P_MPOLE), s = ip(P_SPOLE); return m == 3 ? 0 : s; }
  // Leuchte: 0 aus, 0 … 1 Helligkeit, negativ = gewählt, aber gesperrt (gedimmt)
  double led(int i) const {
    auto b = [](bool x) { return x ? 1.0 : 0.0; };
    switch (i) {
      case KL_MP2: case KL_MP4: case KL_MP8: { int k = i - KL_MP2 + 1; return ip(P_MPOLE) == k ? (effM() == k ? 1 : -1) : 0; }
      case KL_SP2: case KL_SP4: { int k = i - KL_SP2 + 1; return ip(P_SPOLE) == k ? (effS() == k ? 1 : -1) : 0; }
      case KL_MLP: case KL_MHP: case KL_MBP: case KL_MNT: return b(ip(P_MTYPE) == i - KL_MLP);
      case KL_SLP: case KL_SHP: case KL_SBP: case KL_SNT: return b(ip(P_STYPE) == i - KL_SLP);
      case KL_LINK: return b(ip(P_LINK)); case KL_INV: return ip(P_INV) ? (ip(P_LINK) ? 1 : -1) : 0;
      case KL_LFO: return b(ip(P_MODE) == 1); case KL_ENV: return b(ip(P_MODE) == 2);
      case KL_TCUT: return b(ip(P_TCUT)); case KL_TRES: return b(ip(P_TRES)); case KL_TRIG: return b(ip(P_TRIG) || held == KB_TRIG);
      case KL_TAP: return tapOn(lv) ? 1 : 0;
      case KL_B0: case KL_B1: case KL_B2: case KL_B3: case KL_B4: case KL_B5: return b(ip(P_BEAT) == i - KL_B0);
      case KL_TRIP: return b(ip(P_TRIP)); case KL_PHON: return b(ip(P_PHON)); case KL_DISON: return b(ip(P_DISON));
      case KL_WTRI: case KL_WSQR: case KL_WSAW: case KL_WRND: return b(ip(P_WAVE) == i - KL_WTRI);
      case KL_DMONO: return b(ip(P_DEST) == 0); case KL_DSTER: return b(ip(P_DEST) == 1);
      case KL_CRATE: case KL_CBPM: case KL_CHOST: return b(ip(P_CLK) == i - KL_CRATE);
      case KL_RST: case KL_RMONO: case KL_RBOTH: return b(ip(P_ROUTE) == i - KL_RST);
      case KL_MOD: return lv.running && (ip(P_MODE) || lv.mod > 0.001) ? std::max(0.08, lv.mod) : 0;
      case KL_PK: return pk[1] >= 0.99 ? 1 : 0;
      default: return 0; } }
#ifndef TS_OWNVIEW
  void draw() { if (!xs) return; cairo_t *c = cairo_create(xs); cairo_push_group(c); drawTo(c);
    cairo_pop_group_to_source(c); cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_paint(c); cairo_destroy(c); cairo_surface_flush(xs); XFlush(dpy); }
#endif
  cairo_surface_t *base = nullptr; double baseS = 0;
  static double fOf(double v) { return 20 * std::pow(1000.0, std::max(0.0, std::min(127.0, v)) / 127); }   // geschätzte Kennlinie CUTOFF (mfc::Fw)
  // RATE bei freiem Takt in Hz (wie mfc::Unit::clockHz)
  static double rateHz(double v) { const mfc::Fw fw; return fw.rate_lo * std::pow(fw.rate_hi / fw.rate_lo, mfc::clamp01(v / 127)); }
  void drawTo(cairo_t *c) {
    double s = scale(); double v[P_COUNT]; for (int i = 0; i < P_COUNT; i++) v[i] = getP(i);
    setrgb(c, 0x0a0a0a); cairo_paint(c);
#ifndef TS_OWNVIEW
    if (!base || baseS != s) { if (base) cairo_surface_destroy(base); base = cairo_image_surface_create(CAIRO_FORMAT_RGB24, (int)std::ceil(FW * s), (int)std::ceil(FH * s)); baseS = s;
      cairo_t *b = cairo_create(base); cairo_scale(b, s, s); cairo_set_source_surface(b, img, 0, 0); cairo_rectangle(b, 0, 0, FW, FH); cairo_fill(b); cairo_destroy(b); }
    cairo_set_source_surface(c, base, 0, 0); cairo_rectangle(c, 0, 0, FW * s, FH * s); cairo_fill(c);
    cairo_save(c); cairo_scale(c, s, s);
#else
    cairo_cg_cached(c, base, FW * s, FH * s, [&](cairo_t *b) { cairo_scale(b, s, s); cairo_set_source_surface(b, img, 0, 0); cairo_rectangle(b, 0, 0, FW, FH); cairo_fill(b); });
    cairo_save(c); cairo_scale(c, s, s);
#endif
    // Tasten: gedrückt (gehalten) dunkler; Schwebe-Rahmen
    for (int b = 0; b < KB_N; b++) { const double *B = FEBTN[b]; double x0 = B[0] - B[2] / 2, y0 = B[1] - B[3] / 2;
      if (held == b) { setrgb(c, 0x000000, 0.35); tsw::rrect(c, x0, y0, B[2], B[3], 3); cairo_fill(c); }
      if (hover == 100 + b) { setrgb(c, 0xffb347); cairo_set_line_width(c, 2); tsw::rrect(c, x0 - 3, y0 - 3, B[2] + 6, B[3] + 6, 5); cairo_stroke(c); } }
    // Leuchten: rot, gesperrte Wahl schwach
    for (int i = 0; i < KL_N; i++) { double a = led(i); if (a == 0) continue; double x = FELED[i][0], y = FELED[i][1]; double k = a < 0 ? 0.3 : a;
      cairo_new_path(c); cairo_arc(c, x, y, 3.8, 0, 2 * PI); cairo_set_source_rgba(c, 1, 0.25 + 0.2 * k, 0.12, 0.35 + 0.65 * k); cairo_fill(c);
      if (a > 0) { cairo_pattern_t *g = cairo_pattern_create_radial(x, y, 1, x, y, 12); cairo_pattern_add_color_stop_rgba(g, 0, 1, 0.3, 0.15, 0.55 * k); cairo_pattern_add_color_stop_rgba(g, 1, 1, 0.3, 0.15, 0);
        cairo_new_path(c); cairo_arc(c, x, y, 12, 0, 2 * PI); cairo_set_source(c, g); cairo_fill(c); cairo_pattern_destroy(g); } }
    // Tempoanzeige (wie das Gerät: BPM; bei freiem Takt die Rate in Hz). RATE und TEMPO aus den Reglern, nur das Tempo des Hosts vom Audio-Teil
    { const double *D = FEDISP; char t[16]; const int ck = ip(P_CLK);
      if (ck == 0) { const double r = rateHz(v[P_RATE]); std::snprintf(t, sizeof t, r < 10 ? "%.2f" : "%.1f", r); } else std::snprintf(t, sizeof t, "%.0f", ck == 1 ? v[P_TEMPO] : lv.tempo);
      tsw::font(c, 26, true); cairo_text_extents_t e; cairo_text_extents(c, "888", &e); setrgb(c, 0xff3b1f, 0.10); cairo_move_to(c, D[0] + D[2] - 8 - e.x_advance, D[1] + D[3] - 9); cairo_show_text(c, "888");
      cairo_text_extents(c, t, &e); setrgb(c, 0xff4a26); cairo_move_to(c, D[0] + D[2] - 8 - e.x_advance, D[1] + D[3] - 9); cairo_show_text(c, t);
      tsw::font(c, 8, false); setrgb(c, 0xc0553a); cairo_move_to(c, D[0] + 5, D[1] + 11); cairo_show_text(c, ip(P_CLK) == 0 ? "Hz" : ip(P_CLK) == 2 ? "HOST" : "BPM"); }
    // Knöpfe: heller Zeiger
    for (int i = 0; i < KK_N; i++) { const double *g = FEKNOB[i]; double a = (-150 + 300 * u01(i)) * PI / 180;
      cairo_save(c); cairo_translate(c, g[0], g[1]); cairo_rotate(c, a); cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
      setrgb(c, 0xf4f1e8); cairo_set_line_width(c, g[2] > 20 ? 3.5 : 3); cairo_move_to(c, 0, -g[2] * 0.25); cairo_line_to(c, 0, -g[2] * 0.86); cairo_stroke(c); cairo_restore(c);
      if (i == drag || i == hover) { setrgb(c, 0xffb347); cairo_set_line_width(c, 2.5); cairo_new_path(c); cairo_arc(c, g[0], g[1], g[2] + 5, 0, 2 * PI); cairo_stroke(c); } }
    cairo_restore(c);
    // ---- Modellstreifen ----
    const double u = uscale(); char vo[40], vl[60]; std::snprintf(vo, 40, "%+.1f dB", v[P_OUT]); std::snprintf(vl, 60, "%+.0f dBu", v[P_LEVEL]);
    cairo_save(c); cairo_translate(c, 0, FH * s); cairo_scale(c, u, u);
    setrgb(c, 0x191b1f); cairo_rectangle(c, 0, 0, tsw::UW, STRIPU); cairo_fill(c); setrgb(c, 0x2a2d33); cairo_rectangle(c, 0, 0, tsw::UW, 1); cairo_fill(c);
    setrgb(c, 0x6c7079); tsw::text(c, "PLUGIN VERSION " TS_VERSION, 16, 20, 12, false);
    if (diag) { std::string d = diag(); setrgb(c, 0x8d919a); tsw::text(c, d.c_str(), tsw::UW - 16, 20, 12, false, 2); }
    // Zeilen in Signalrichtung: Eingang, Filter und Summen (pk 0), Phaser-OTAs (pk 2, ab 1.5), Ausgang (pk 1)
    { setrgb(c, 0xdcdee2); tsw::text(c, "DRIVE", 30, 52, 13, true); const char *nm[3] = {"input, filter + mix", "phaser OTAs", "output IC1/IC2"}; const int ix[3] = {0, 2, 1};
      for (int k = 0; k < 3; k++) { double y = 62 + k * 26, x0 = 160, w = 240, a = std::min(1.2, pk[ix[k]]); setrgb(c, 0x9a9ea6); tsw::text(c, nm[k], 30, y + 13, 12, false);
        // Balken bis 120 %, Strich bei 100 % = Grenze (ab 1.6 wie die Webseite; vorher voll schon bei 100 %)
        setrgb(c, 0x23262b); cairo_rectangle(c, x0, y, w, 16); cairo_fill(c); setrgb(c, a >= 0.99 ? 0xff5040 : a > 0.6 ? 0xf2c14e : 0x5cc46a); cairo_rectangle(c, x0, y, w * a / 1.2, 16); cairo_fill(c);
        setrgb(c, 0x8d919a); cairo_rectangle(c, x0 + w / 1.2 - 1, y - 2, 2, 20); cairo_fill(c);
        char t[32]; std::snprintf(t, 32, a < 0.001 ? "–" : "%.0f %%", a * 100); setrgb(c, 0xcfd1d6); tsw::text(c, t, x0 + w + 12, y + 13, 12, false); } }
    { int m = effM(), st = effS(); const char *pn[4] = {"off", "2-pole", "4-pole", "8-pole"}, *tn[4] = {"LP", "HP", "BP", "notch"};
      // schwingt ein Kanal von selbst (ohne Modulation)? Die Kurve zeigt dann nur eine endliche Spitze, das Gerät schwingt mit voller Aussteuerung
      const mfc::Setting cs = settingOf([&](int i) { return v[i]; }); bool om = false, os = false; mfc::channelPole(mfc::Parts(), mfc::Fw(), cs, 0, &om); mfc::channelPole(mfc::Parts(), mfc::Fw(), cs, 1, &os);
      char t[240]; std::snprintf(t, sizeof t, "mono %s %s %.0f Hz%s · stereo %s %s %.0f Hz%s", pn[m], m ? tn[ip(P_MTYPE)] : "", fOf(v[P_MCUT]), om ? " (self-osc.)" : "", pn[st], st ? tn[ip(P_STYPE)] : "",
        fOf(ip(P_LINK) ? (ip(P_INV) ? 127 - v[P_MCUT] : v[P_MCUT]) : v[P_SCUT]), os ? " (self-osc.)" : "");
      setrgb(c, 0xdcdee2); tsw::text(c, t, 470, 72, 12, false);
      setrgb(c, 0x9a9ea6); tsw::text(c, "input: ", 470, 96, 12, false); tsw::text(c, N_ROUTE[std::max(0, std::min(2, ip(P_ROUTE)))], 515, 96, 12, false);
      tsw::text(c, "cutoff in Hz and firmware curves estimated (no measurements yet)", 470, 120, 11, false); }
    tsw::smallKnobV(c, LV_X, KN_Y, v[P_LEVEL] / 30, "LEVEL (0 dBFS)", vl, drag == 50 || hover == 50, false);
    tsw::smallKnobV(c, OUT_X, KN_Y, (v[P_OUT] + 24) / 48, "OUTPUT", vo, drag == 51 || hover == 51, false);
    { const bool q4 = ip(P_QUAL) == 1; setrgb(c, hover == 60 ? 0x2f333a : 0x23262b); tsw::rrect(c, QX, QY, QW, QH, 4); cairo_fill(c);
      setrgb(c, 0x9a9ea6); tsw::text(c, "QUALITY", QX + 8, QY + 14, 11, true); setrgb(c, q4 ? 0x9a9ea6 : 0xffb347); tsw::text(c, "2x", QX + 100, QY + 14, 12, true);
      setrgb(c, q4 ? 0xffb347 : 0x9a9ea6); tsw::text(c, "4x", QX + 140, QY + 14, 12, true); }
    // QUALITY 4× läuft ab 88,2 kHz als 2× (interne Rate höchstens 200 kHz, wie mfc::Unit::osFor); ab 1.6 angezeigt
    if (rate) { const double fs = rate(); const int req = ip(P_QUAL) ? 4 : 2; int eff = req; while (eff > 1 && fs * eff > 200000) eff /= 2;
      if (eff != req) { char t[120]; std::snprintf(t, sizeof t, "quality %dx runs as %dx at %.1f kHz (internal rate up to 200 kHz)", req, eff, fs / 1000); setrgb(c, 0xffb347); tsw::text(c, t, 470, 142, 11, false); } }
    // Schlüssel der Kurven mit den genauen Werten (ab 1.6; vorher vier Stellen: kleine Änderungen zeichneten die Kurve nicht neu)
    { char kb[1400]; int kn = 0; for (int id = 0; id < P_COUNT; id++) if (id != P_OUT && id != P_LEVEL && id != P_TRIG && id != P_TEMPO && id != P_BYPASS) sapp(kb, sizeof kb, kn, "%.17g|", v[id]);
      std::string key(kb, kn); if (computeCurves && key != curveKey) { computeCurves(curve, refCurve); curveKey = key; } }
    { cairo_save(c); cairo_translate(c, 0, STRIPU); setrgb(c, 0x14161a); cairo_rectangle(c, 0, 0, tsw::UW, PLOTU); cairo_fill(c);
      double px0 = 58, px1 = tsw::UW - 18, py0 = 36, py1 = PLOTU - 40;
      setrgb(c, 0xc8ccd4); tsw::text(c, ip(P_ROUTE) == 1 ? "FREQUENCY RESPONSE  mono channel with EQ (small signal, no modulation)" : "FREQUENCY RESPONSE  stereo channel with EQ (small signal, no modulation)", px0, 22, 13, true);
      tsw::plot(c, curve, refCurve, NF, freqAt, px0, px1, py0, py1, ip(P_ROUTE) == 2 ? "mono channel" : "filters off", false); cairo_restore(c); }
    cairo_restore(c);
  }
  // ---- Treffer ----
  int hitKnob(double px, double py) const { double s = scale(), x = px / s, y = py / s; for (int i = 0; i < KK_N; i++) { double dx = x - FEKNOB[i][0], dy = y - FEKNOB[i][1]; if (dx*dx + dy*dy <= FEKNOB[i][2] * FEKNOB[i][2] * 1.6) return i; }
    double lx, ly; toLower(px, py, lx, ly); { double dx = lx - LV_X, dy = ly - KN_Y; if (dx*dx + dy*dy <= 32 * 32) return 50; } { double dx = lx - OUT_X, dy = ly - KN_Y; if (dx*dx + dy*dy <= 32 * 32) return 51; } return -1; }
  int hitQual(double px, double py) const { double lx, ly; toLower(px, py, lx, ly); return lx >= QX && lx <= QX + QW && ly >= QY && ly <= QY + QH ? 60 : -1; }
  int hitBtn(double px, double py) const { double s = scale(), x = px / s, y = py / s; for (int b = 0; b < KB_N; b++) { const double *B = FEBTN[b]; if (std::fabs(x - B[0]) <= B[2] / 2 + 3 && std::fabs(y - B[1]) <= B[3] / 2 + 3) return 100 + b; } return -1; }
  void flip(int id) { setP(id, ip(id) ? 0 : 1); }
  // Tasten wie am Gerät (Anleitung): Polzahl nochmals drücken schaltet den Kanal ab; Mono 8 Pole und Stereo 4 Pole belegen dieselben Zellen – die zuletzt gewählte gilt
  void press(int b, double now) {
    switch (b) {
      case KB_MP2: case KB_MP4: case KB_MP8: { int k = b - KB_MP2 + 1; if (ip(P_MPOLE) == k && effM() == k) setP(P_MPOLE, 0); else { setP(P_MPOLE, k); if (k < 3 && ip(P_SPOLE) == 2) setP(P_SPOLE, 1); } break; }
      case KB_SP2: case KB_SP4: { int k = b - KB_SP2 + 1; if (ip(P_SPOLE) == k && effS() == k) setP(P_SPOLE, 0); else { setP(P_SPOLE, k); if (ip(P_MPOLE) == 3) setP(P_MPOLE, 2); } break; }
      case KB_MLP: case KB_MHP: case KB_MBP: case KB_MNT: setP(P_MTYPE, b - KB_MLP); break;
      case KB_SLP: case KB_SHP: case KB_SBP: case KB_SNT: setP(P_STYPE, b - KB_SLP); break;
      case KB_LINK: flip(P_LINK); break; case KB_INV: flip(P_INV); break;
      case KB_LFO: setP(P_MODE, ip(P_MODE) == 1 ? 0 : 1); break; case KB_ENV: setP(P_MODE, ip(P_MODE) == 2 ? 0 : 2); break;
      case KB_WAVE: setP(P_WAVE, (ip(P_WAVE) + 1) % 4); break; case KB_DEST: flip(P_DEST); break;
      case KB_TCUT: flip(P_TCUT); break; case KB_TRES: flip(P_TRES); break;
      // gehalten wie die Taste am Gerät; laut Anleitung schaltet TRIGGER LFO/ENVELOPE ab („the control is cancelled“) und startet die Hüllkurve
      case KB_TRIG: held = b; if (gesture) gesture(P_TRIG, true); if (ip(P_MODE) != 0) setP(P_MODE, 0); setP(P_TRIG, 1); break;
      // TAP: Tempo aus dem Abstand der letzten zwei Drücke, in ganzen BPM (Anleitung S. 15; bis 1.5 Mittel über bis zu fünf Drücke, Zehntel)
      case KB_TAP: { if (!taps.empty() && now - taps.back() > 2.0) taps.clear(); taps.push_back(now); if (taps.size() > 2) taps.erase(taps.begin());
        if (taps.size() == 2) { double bpm = 60 / (taps[1] - taps[0]); if (bpm >= 30 && bpm <= 300) { setP(P_TEMPO, std::round(bpm)); if (ip(P_CLK) != 1) setP(P_CLK, 1); } } break; }
      case KB_CLK: setP(P_CLK, (ip(P_CLK) + 1) % 3); break;
      case KB_B0: case KB_B1: case KB_B2: case KB_B3: case KB_B4: case KB_B5: setP(P_BEAT, b - KB_B0); break;
      case KB_TRIP: flip(P_TRIP); break; case KB_PHON: flip(P_PHON); break; case KB_DISON: flip(P_DISON); break;
      case KB_ROUTE: setP(P_ROUTE, (ip(P_ROUTE) + 1) % 3); break;
      default: break; } }
  int knobParam(int i) const { return i < KK_N ? KPARAM[i] : i == 50 ? P_LEVEL : P_OUT; }
  // Knopfstellung 0 … 10 (für Ziehen und Mausrad)
  double knobVal(int i) const { int id = knobParam(i); const PDef &d = PD[id]; return (getP(id) - d.lo) / (d.hi - d.lo) * 10; }
  void setKnob(int i, double uu) { uu = std::max(0.0, std::min(10.0, uu)); int id = knobParam(i); const PDef &d = PD[id]; double x = d.lo + (d.hi - d.lo) * uu / 10;
    // Firmware-Regler stufenlos (ab 1.4)
    if (d.kind == 1) {} else if (d.kind == 2) x = std::round(x * 20) / 20; else if (id == P_OUT) x = std::round(x * 2) / 2; else x = std::round(x);
    // Drehen an RATE schaltet auf freien Takt (Anleitung S. 15, ab 1.6)
    if (id == P_RATE && ip(P_CLK) != 0) setP(P_CLK, 0);
    setP(id, x); }
  double knobDefault(int i) const { int id = knobParam(i); const PDef &d = PD[id]; return (d.def - d.lo) / (d.hi - d.lo) * 10; }
#ifndef TS_OWNVIEW
  bool handle(XEvent &ev) {
    switch (ev.type) {
      case Expose: return true;
      case ButtonPress: return onMouse(0, ev.xbutton.x, ev.xbutton.y, (int)ev.xbutton.button, ev.xbutton.time / 1000.0);
      case MotionNotify: return onMouse(1, ev.xmotion.x, ev.xmotion.y, 0, 0);
      case ButtonRelease: return onMouse(2, ev.xbutton.x, ev.xbutton.y, (int)ev.xbutton.button, ev.xbutton.time / 1000.0);
      case LeaveNotify: return onMouse(3, 0, 0, 0, 0);
      default: return false; } }
#endif
  // Mausrad: 0 … 127-Regler um 1/127·10·… → zwei Schritte am Gerät; Potis um 0,2
  double wheelStep(int k) const { int id = knobParam(k); return PD[id].kind == 1 ? 10.0 * 2 / 127 : 0.2; }
  bool onMouse(int kind, double x, double y, int button, double now) {
    switch (kind) {
      case 0: {
        if (button == 4 || button == 5) { int k = hitKnob(x, y); if (k >= 0) setKnob(k, knobVal(k) + (button == 4 ? 1 : -1) * wheelStep(k)); return k >= 0; }
        if (button != 1) return false;
        int k = hitKnob(x, y);
        if (k >= 0) { if (k == lastClickId && now - lastClick < 0.35) setKnob(k, knobDefault(k)); else { drag = k; dragY0 = y; dragV0 = knobVal(k); if (gesture) gesture(knobParam(k), true); } lastClick = now; lastClickId = k; return true; }
        if (hitQual(x, y) == 60) { setP(P_QUAL, ip(P_QUAL) ? 0 : 1); return true; }
        int b = hitBtn(x, y); if (b >= 100) { if (b - 100 != KB_TRIG) held = b - 100; press(b - 100, now > 0 ? now : std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count()); return true; }
        return false; }
      case 1: {
        if (drag >= 0) { setKnob(drag, dragV0 + (dragY0 - y) * (drag >= 50 ? 10.0 / 200 / uscale() : 10.0 / 250 / scale())); return true; }
        int h = hitKnob(x, y); if (h < 0) h = hitBtn(x, y); if (h < 0) h = hitQual(x, y);
        bool changed = h != hover; hover = h; return changed; }
      case 2: { bool r = false;
        if (held == KB_TRIG) { setP(P_TRIG, 0); if (gesture) gesture(P_TRIG, false); r = true; }
        if (held >= 0) { held = -1; r = true; }
        if (button == 1 && drag >= 0) { if (gesture) gesture(knobParam(drag), false); drag = -1; return true; } return r; }
      case 3: { bool changed = hover >= 0; hover = -1; if (held == KB_TRIG) { setP(P_TRIG, 0); if (gesture) gesture(P_TRIG, false); } held = -1; return changed; }
      default: return false;
    }
  }
  // Neu zeichnen: ändern sich nur Anzeigen (Aussteuerung, Leuchten TAP/MOD/PEAK, Tempo des Hosts, Rechenlast), unter X11 nur deren Flächen (ab 1.6;
  // vorher immer das ganze Fenster, bei 2800 px etwa 20 ms je Bild). Mac und Windows zeichnen die ganze Ansicht (das System setzt sie zusammen)
  std::string lastSig, lastLive;
  std::string sigStatic() { char b[2000]; int n = 0; for (int i = 0; i < P_COUNT; i++) sapp(b, sizeof b, n, "%.17g|", getP(i));
    sapp(b, sizeof b, n, "%d|%d|%d|%d|%d", drag, hover, held, W, H); return std::string(b, n); }
  std::string sigLive() { if (peaks) peaks(pk); if (live) live(lv); char b[200]; int n = 0;
    sapp(b, sizeof b, n, "%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d", pk[0] * 50, pk[1] * 50, pk[2] * 50, lv.tempo * 10, lv.mod * 40, tapOn(lv), lv.running); std::string s(b, n); if (diag) s += diag(); return s; }
  std::string signature() { return sigStatic() + sigLive(); }
#ifndef TS_OWNVIEW
  void gone() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } win = 0; }
  void pump() { if (!dpy) return; bool redraw = false; while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); if (win && ev.type == DestroyNotify && ev.xdestroywindow.window == win) { gone(); continue; } if (win && ev.xany.window == win && handle(ev)) redraw = true; }
    if (!win) return; std::string ss = sigStatic(), sl = sigLive(); if (redraw || ss != lastSig) { lastSig = ss; lastLive = sl; draw(); } else if (sl != lastLive) { lastLive = sl; drawLive(); } }
  // nur die Flächen der Anzeigen (Fensterpixel), je mit eigener Gruppe (so groß wie die Fläche)
  void drawRects(const double *r, int nr) { if (!xs) return; cairo_t *c = cairo_create(xs);
    for (int k = 0; k < nr; k++) { const double *q = r + 4 * k; cairo_save(c); cairo_rectangle(c, std::floor(q[0]), std::floor(q[1]), std::ceil(q[2]) + 2, std::ceil(q[3]) + 2); cairo_clip(c);
      cairo_push_group(c); drawTo(c); cairo_pop_group_to_source(c); cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_paint(c); cairo_restore(c); }
    cairo_destroy(c); cairo_surface_flush(xs); XFlush(dpy); }
  void drawLive() { const double s = scale(), u = uscale(); double r[4 * 8]; int n = 0; auto add = [&](double x, double y, double w, double h) { r[4 * n] = x; r[4 * n + 1] = y; r[4 * n + 2] = w; r[4 * n + 3] = h; n++; };
    // DRIVE-Zeilen, Rechenlast oben rechts im Modellstreifen, Leuchten TAP/MOD/PEAK und die Tempoanzeige auf der Frontplatte
    add(20 * u, FH * s + 40 * u, 440 * u, 108 * u); add((tsw::UW - 430) * u, FH * s, 430 * u, 32 * u);
    for (int i : {KL_TAP, KL_MOD, KL_PK}) add((FELED[i][0] - 14) * s, (FELED[i][1] - 14) * s, 28 * s, 28 * s);
    add((FEDISP[0] - 2) * s, (FEDISP[1] - 2) * s, (FEDISP[2] + 4) * s, (FEDISP[3] + 4) * s); drawRects(r, n); }
#endif
};
} // namespace fegui
