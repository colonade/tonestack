// Oberfläche des Etlusch, gezeichnet mit Cairo (drawTo): unter Linux im X11-Fenster (im Host eingebettet), auf dem Mac über cairo_cg.hpp/macview.mm,
// unter Windows über cairo_win.hpp/winview.cpp.
// Oben die gezeichnete Frontplatte (engine/tools/etlusch_panel.py, eigene Gestaltung) mit Zeigern, dem Kippschalter LFO/MANUAL und dem Lampenfenster, das mit der
// gerechneten Lampe glüht; darunter der Modellstreifen (Aussteuerung, LEVEL, OUTPUT, QUALITY, Allpass-Kondensatoren, Ausgänge) und der Frequenzgang beim
// augenblicklichen Zustand der Fotowiderstände (Kleinsignal, Ausgang L).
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
#include "etlusch_params.hpp"
#include "etluschgeo_gen.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "etluschpanel_jpg.h"
#include "widgets.hpp"

namespace etgui {
using namespace etlusch;
constexpr double PI = 3.14159265358979323846;
constexpr int NK = 7;   // PHASING, OSC. PERIOD, FEEDBACK, MODULATION, RESO, LOWLIM, RANGE
static const int KPARAM[NK] = {P_AMP, P_PER, P_FB, P_MOD, P_RESO, P_LOWLIM, P_RANGE};
constexpr double FW = ETW, FH = ETH;
constexpr double STRIPU = 150;
constexpr double PLOTU = 300;
static const double TOTALH = FH + (STRIPU + PLOTU) * FW / tsw::UW;
constexpr double LV_X = 820, OUT_X = 920, KN_Y = 62;   // LEVEL, OUTPUT im Modellstreifen
// Schalter im Modellstreifen (UI-Einheiten): QUALITY, Allpass-Kondensatoren, Ausgänge
constexpr double SX = 990, SW_ = 196, SH = 20, QY = 44, CY = 72, OY = 100;
constexpr int NF = 160;
inline double freqAt(int i) { return 20 * std::pow(1000.0, (double)i / (NF - 1)); }
// Zustand vom Audiofaden: Licht der Lampen (bezogen auf Nennhelligkeit), Fotowiderstände (Ω), ob gerechnet wird
struct Live { double light = 0, ldr[8] = {}; bool running = false; };
// Helligkeit im Fenster 0 … 1 aus dem Licht (Auge etwa logarithmisch; 0,3 der Nennhelligkeit = voll)
inline double glowOf(double light) { return light <= 1e-5 ? 0 : std::max(0.0, std::min(1.0, 1 + std::log10(light / 0.3) / 3)); }

#ifdef TS_OWNVIEW
struct Gui : tsmac::Client {
  void *win = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0; std::function<void()> onTick;
#else
struct Gui {
  Display *dpy = nullptr; Window win = 0, parent = 0; cairo_surface_t *xs = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0;
#endif
  std::function<double(int)> getP; std::function<void(int,double)> setP; std::function<std::string()> diag; std::function<void(int,bool)> gesture;
  std::function<void(double*)> peaks; std::function<void(Live&)> live;
  std::vector<double> curve, refCurve; std::string curveKey; double pk[2] = {0, 0}; Live lv;
  ~Gui() { if (img) cairo_surface_destroy(img); if (base) cairo_surface_destroy(base); }
  template <class... A> static void sapp(char *b, size_t cap, int &n, const char *f, A... a) { if (n < 0 || (size_t)n >= cap - 1) return; int k = std::snprintf(b + n, cap - n, f, a...); if (k > 0) n = (int)std::min((size_t)(n + k), cap - 1); }
  int drag = -1; double dragY0 = 0, dragV0 = 0; int hover = -1; double lastClick = 0; int lastClickId = -2;
  // Trefferkennungen: 0 … NK−1 Knöpfe, 30 Kippschalter LFO/MANUAL, 50 LEVEL, 51 OUTPUT, 60 QUALITY, 61 Kondensatoren, 62 Ausgänge (Modellstreifen)
  double scale() const { return (double)W / FW; }
  double uscale() const { return (double)W / tsw::UW; }
  void toLower(double x, double y, double &lx, double &ly) const { double u = uscale(); lx = x / u; ly = (y - FH * scale()) / u; }
  void loadImg() {
    if (!img) { int iw, ih, nch; unsigned char *px = stbi_load_from_memory(ETPANEL_JPG, (int)ETPANEL_JPG_LEN, &iw, &ih, &nch, 3);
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
  double gp(int id) const { double v = getP(id); if (!std::isfinite(v)) v = PD[id].def; return std::max(PD[id].lo, std::min(PD[id].hi, v)); }
  bool manual() const { return ip(P_MAN) == 1; }
  // Knopfstellung 0 … 1: RESO logarithmisch (10 … 470 kΩ), sonst linear
  double u01(int k) const { const int id = KPARAM[k]; const double v = gp(id); if (id == P_RESO) return std::log(v / ETRESO[0]) / std::log(ETRESO[1] / ETRESO[0]); const PDef &d = PD[id]; return (v - d.lo) / (d.hi - d.lo); }
#ifndef TS_OWNVIEW
  void draw() { if (!xs) return; cairo_t *c = cairo_create(xs); cairo_push_group(c); drawTo(c);
    cairo_pop_group_to_source(c); cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_paint(c); cairo_destroy(c); cairo_surface_flush(xs); XFlush(dpy); }
#endif
  cairo_surface_t *base = nullptr; double baseS = 0;
  // Frequenzgang von der Eingangs- zur Ausgangsbuchse L (0 dB = gleiche Spannung) beim Zustand der Fotowiderstände aus dem Audio-Teil; Vergleich: MODULATION 0 (trocken, nur Eingangsstufe U6 mit FEEDBACK)
  void curves(const double *v) { const etl::Setting s = settingOf([&](int i) { return v[i]; }); etl::Setting d = s; d.mod = 0; const etl::Parts p; const etl::Est e;
    double l[8]; for (int k = 0; k < 8; k++) l[k] = lv.ldr[k] > 0 ? lv.ldr[k] : e.ldr_max;
    curve.resize(NF); refCurve.resize(NF);
    for (int i = 0; i < NF; i++) { const double f = freqAt(i); curve[i] = 20 * std::log10(std::max(1e-12, etl::respL(p, e, s, l, f))); refCurve[i] = 20 * std::log10(std::max(1e-12, etl::respL(p, e, d, l, f))); } }
  void drawTo(cairo_t *c) {
    double s = scale(); double v[P_COUNT]; for (int i = 0; i < P_COUNT; i++) v[i] = gp(i);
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
    // Lampenfenster: Glühen nach dem gerechneten Licht; schwach rot bis gelblich weiß
    { const double g = glowOf(lv.light), x = ETLAMP[0], y = ETLAMP[1] + 4, r = ETLAMP[2];
      if (g > 0) { const double rr = 1.0, gg = 0.25 + 0.6 * g, bb = 0.05 + 0.45 * g * g;
        cairo_pattern_t *p = cairo_pattern_create_radial(x, y, 2, x, y, r); cairo_pattern_add_color_stop_rgba(p, 0, rr, gg, bb, 0.95 * g); cairo_pattern_add_color_stop_rgba(p, 0.35, rr, gg * 0.8, bb * 0.6, 0.55 * g);
        cairo_pattern_add_color_stop_rgba(p, 1, rr, gg * 0.5, 0, 0.0); cairo_new_path(c); cairo_arc(c, x, y, r - 1, 0, 2 * PI); cairo_set_source(c, p); cairo_fill(c); cairo_pattern_destroy(p);
        setrgb(c, 0xfff2c0, std::min(1.0, 1.4 * g)); cairo_set_line_width(c, 1.6); cairo_new_path(c); for (int k = 0; k <= 10; k++) { const double xx = x - 6 + 1.2 * k, yy = y + (k % 2 ? 3 : -3); if (k == 0) cairo_move_to(c, xx, yy); else cairo_line_to(c, xx, yy); } cairo_stroke(c); } }
    // Kippschalter LFO (oben) / MANUAL (unten)
    { const double mx = ETSW[0], my = ETSW[1]; const double a = manual() ? 1 : -1; setrgb(c, 0x2c2e2a); cairo_new_path(c); cairo_arc(c, mx, my, 11, 0, 2 * PI); cairo_fill(c);
      setrgb(c, 0xd8d6cf); cairo_set_line_width(c, 8); cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND); cairo_move_to(c, mx, my); cairo_line_to(c, mx, my + a * 34); cairo_stroke(c);
      setrgb(c, 0xf4f3ef); cairo_new_path(c); cairo_arc(c, mx, my + a * 34, 7, 0, 2 * PI); cairo_fill(c);
      if (hover == 30) { setrgb(c, 0xd09a10); cairo_set_line_width(c, 2.5); cairo_new_path(c); cairo_arc(c, mx, my, 44, 0, 2 * PI); cairo_stroke(c); } }
    // Knöpfe: dunkler Zeiger auf dem Aluminiumdeckel; Trimmer: Schlitz
    for (int i = 0; i < NK; i++) { const double *g = ETKNOB[i]; const double a = (-150 + 300 * u01(i)) * PI / 180; const bool big = g[2] > 24;
      cairo_save(c); cairo_translate(c, g[0], g[1]); cairo_rotate(c, a); cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
      if (big) { setrgb(c, 0x1a1a1a); cairo_set_line_width(c, 3.5); cairo_move_to(c, 0, -g[2] * 0.12); cairo_line_to(c, 0, -g[2] * 0.58); cairo_stroke(c); setrgb(c, 0xf2eee0); cairo_set_line_width(c, 3); cairo_move_to(c, 0, -g[2] * 0.7); cairo_line_to(c, 0, -g[2] * 0.95); cairo_stroke(c); }
      else { setrgb(c, 0x3a3a36); cairo_set_line_width(c, 4); cairo_move_to(c, 0, -g[2] * 0.72); cairo_line_to(c, 0, g[2] * 0.72); cairo_stroke(c); setrgb(c, 0x8a1c10); cairo_set_line_width(c, 3); cairo_move_to(c, 0, -g[2] * 0.72); cairo_line_to(c, 0, -g[2] * 0.4); cairo_stroke(c); }
      cairo_restore(c);
      if (i == drag || i == hover) { setrgb(c, 0xd09a10); cairo_set_line_width(c, 2.5); cairo_new_path(c); cairo_arc(c, g[0], g[1], g[2] + 6, 0, 2 * PI); cairo_stroke(c); } }
    cairo_restore(c);
    // ---- Modellstreifen ----
    const double u = uscale(); char vo[40], vl[60]; std::snprintf(vo, 40, "%+.1f dB", v[P_OUT]); std::snprintf(vl, 60, "%+.0f dBu", v[P_LEVEL]);
    cairo_save(c); cairo_translate(c, 0, FH * s); cairo_scale(c, u, u);
    setrgb(c, 0x191b1f); cairo_rectangle(c, 0, 0, tsw::UW, STRIPU); cairo_fill(c); setrgb(c, 0x2a2d33); cairo_rectangle(c, 0, 0, tsw::UW, 1); cairo_fill(c);
    setrgb(c, 0x6c7079); tsw::text(c, "PLUGIN VERSION " TS_VERSION, 16, 20, 12, false);
    if (diag) { std::string d = diag(); setrgb(c, 0x8d919a); tsw::text(c, d.c_str(), tsw::UW - 16, 20, 12, false, 2); }
    { setrgb(c, 0xdcdee2); tsw::text(c, "DRIVE", 30, 52, 13, true); const char *nm[2] = {"input stage U6", "mix U7 (outputs)"};
      for (int k = 0; k < 2; k++) { double y = 66 + k * 30, x0 = 150, w = 230, a = std::min(1.2, pk[k]); setrgb(c, 0x9a9ea6); tsw::text(c, nm[k], 30, y + 13, 12, false);
        setrgb(c, 0x23262b); cairo_rectangle(c, x0, y, w, 16); cairo_fill(c); setrgb(c, a >= 0.99 ? 0xff5040 : a > 0.6 ? 0xf2c14e : 0x5cc46a); cairo_rectangle(c, x0, y, w * std::min(1.0, a), 16); cairo_fill(c);
        char t[32]; std::snprintf(t, 32, a < 0.001 ? "–" : "%.0f %%", a * 100); setrgb(c, 0xcfd1d6); tsw::text(c, t, x0 + w + 12, y + 13, 12, false); } }
    { char t[200]; const double hz = lfoHz(v[P_PER] / 10);
      if (manual()) std::snprintf(t, sizeof t, "MANUAL: lamp set by PHASING/AMPLITUDE"); else std::snprintf(t, sizeof t, hz >= 1 ? "LFO %.2f Hz" : "LFO %.3f Hz (%.1f s per sweep)", hz, 1 / hz);
      setrgb(c, 0xdcdee2); tsw::text(c, t, 450, 72, 12, false);
      double lo = 1e9, hi = 0; for (int k = 0; k < 8; k++) if (lv.ldr[k] > 0) { const double f = 1 / (2 * PI * lv.ldr[k] * CXV[ip(P_CX)]); lo = std::min(lo, f); hi = std::max(hi, f); }
      if (hi > 0) { std::snprintf(t, sizeof t, "allpass stages now %.0f … %.0f Hz · lamps %.0f %% light", lo, hi, lv.light * 100); setrgb(c, 0x9a9ea6); tsw::text(c, t, 450, 96, 12, false); }
      setrgb(c, 0x9a9ea6); tsw::text(c, "photocells and lamps estimated (no measurements yet)", 450, 120, 11, false); }
    tsw::smallKnobV(c, LV_X, KN_Y, (v[P_LEVEL] + 20) / 40, "LEVEL (0 dBFS)", vl, drag == 50 || hover == 50, false);
    tsw::smallKnobV(c, OUT_X, KN_Y, (v[P_OUT] + 24) / 48, "OUTPUT", vo, drag == 51 || hover == 51, false);
    auto box = [&](double y, int id, const char *name, const char *val) { setrgb(c, hover == id ? 0x2f333a : 0x23262b); tsw::rrect(c, SX, y, SW_, SH, 4); cairo_fill(c);
      setrgb(c, 0x9a9ea6); tsw::text(c, name, SX + 8, y + 14, 11, true); setrgb(c, 0xffb347); tsw::text(c, val, SX + SW_ - 8, y + 14, 12, true, 2); };
    box(QY, 60, "QUALITY", ip(P_QUAL) ? "4x" : "2x"); box(CY, 61, "ALLPASS C", N_CX[ip(P_CX)]); box(OY, 62, "OUTPUTS", ip(P_OUTS) == 2 ? "true stereo" : ip(P_OUTS) ? "L mix, R dry" : "mix on both");
    { char kb[600]; int kn = 0; for (int id = 0; id < P_COUNT; id++) if (id != P_OUT && id != P_LEVEL && id != P_QUAL && id != P_OUTS) sapp(kb, sizeof kb, kn, "%.4g|", v[id]);
      for (int k = 0; k < 8; k++) sapp(kb, sizeof kb, kn, "%.0f|", lv.ldr[k] > 0 ? std::log(lv.ldr[k]) * 400 : 0);
      std::string key(kb, kn); if (key != curveKey) { curves(v); curveKey = key; } }
    { cairo_save(c); cairo_translate(c, 0, STRIPU); setrgb(c, 0x14161a); cairo_rectangle(c, 0, 0, tsw::UW, PLOTU); cairo_fill(c);
      double px0 = 58, px1 = tsw::UW - 18, py0 = 36, py1 = PLOTU - 40;
      setrgb(c, 0xc8ccd4); tsw::text(c, "FREQUENCY RESPONSE  output L at the lamp state now (small signal)", px0, 22, 13, true);
      tsw::plot(c, curve, refCurve, NF, freqAt, px0, px1, py0, py1, "dry (MODULATION 0)", false); cairo_restore(c); }
    cairo_restore(c);
  }
  // ---- Treffer ----
  int hitKnob(double px, double py) const { double s = scale(), x = px / s, y = py / s; for (int i = 0; i < NK; i++) { double dx = x - ETKNOB[i][0], dy = y - ETKNOB[i][1]; if (dx*dx + dy*dy <= ETKNOB[i][2] * ETKNOB[i][2] * 1.69) return i; }
    double lx, ly; toLower(px, py, lx, ly); { double dx = lx - LV_X, dy = ly - KN_Y; if (dx*dx + dy*dy <= 32 * 32) return 50; } { double dx = lx - OUT_X, dy = ly - KN_Y; if (dx*dx + dy*dy <= 32 * 32) return 51; } return -1; }
  int hitSw(double px, double py) const { double s = scale(), x = px / s, y = py / s; if (std::hypot(x - ETSW[0], y - ETSW[1]) < 44) return 30;
    double lx, ly; toLower(px, py, lx, ly); if (lx >= SX && lx <= SX + SW_) { if (ly >= QY && ly <= QY + SH) return 60; if (ly >= CY && ly <= CY + SH) return 61; if (ly >= OY && ly <= OY + SH) return 62; } return -1; }
  int knobParam(int i) const { return i < NK ? KPARAM[i] : i == 50 ? P_LEVEL : P_OUT; }
  // Knopfstellung 0 … 10 (für Ziehen und Mausrad)
  double knobVal(int i) const { if (i < NK) return u01(i) * 10; const int id = knobParam(i); const PDef &d = PD[id]; return (gp(id) - d.lo) / (d.hi - d.lo) * 10; }
  void setKnob(int i, double uu) { uu = std::max(0.0, std::min(10.0, uu)); const int id = knobParam(i); const PDef &d = PD[id]; double x;
    if (id == P_RESO) x = std::round(ETRESO[0] * std::pow(ETRESO[1] / ETRESO[0], uu / 10)); else x = d.lo + (d.hi - d.lo) * uu / 10;
    if (d.kind == 2) x = std::round(x * 20) / 20; else if (id == P_OUT) x = std::round(x * 2) / 2; else if (id == P_RANGE) x = std::round(x / 5) * 5; else x = std::round(x);
    setP(id, x); }
  double knobDefault(int i) const { const int id = knobParam(i); const PDef &d = PD[id]; if (id == P_RESO) return 10 * std::log(d.def / ETRESO[0]) / std::log(ETRESO[1] / ETRESO[0]); return (d.def - d.lo) / (d.hi - d.lo) * 10; }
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
  bool onMouse(int kind, double x, double y, int button, double now) {
    switch (kind) {
      case 0: {
        if (button == 4 || button == 5) { int k = hitKnob(x, y); if (k >= 0) setKnob(k, knobVal(k) + (button == 4 ? 1 : -1) * 0.2); return k >= 0; }
        if (button != 1) return false;
        int k = hitKnob(x, y);
        if (k >= 0) { if (k == lastClickId && now - lastClick < 0.35) setKnob(k, knobDefault(k)); else { drag = k; dragY0 = y; dragV0 = knobVal(k); if (gesture) gesture(knobParam(k), true); } lastClick = now; lastClickId = k; return true; }
        switch (hitSw(x, y)) { case 30: setP(P_MAN, manual() ? 0 : 1); return true; case 60: setP(P_QUAL, ip(P_QUAL) ? 0 : 1); return true;
          case 61: setP(P_CX, (ip(P_CX) + 1) % 5); return true; case 62: setP(P_OUTS, (ip(P_OUTS) + 1) % 3); return true; default: break; }
        return false; }
      case 1: {
        if (drag >= 0) { setKnob(drag, dragV0 + (dragY0 - y) * (drag >= 50 ? 10.0 / 200 / uscale() : 10.0 / 250 / scale())); return true; }
        int h = hitKnob(x, y); if (h < 0) h = hitSw(x, y);
        bool changed = h != hover; hover = h; return changed; }
      case 2: if (button == 1 && drag >= 0) { if (gesture) gesture(knobParam(drag), false); drag = -1; return true; } return false;
      case 3: { bool changed = hover >= 0; hover = -1; return changed; }
      default: return false;
    }
  }
  std::string lastSig;
  std::string signature() { if (peaks) peaks(pk); if (live) live(lv); char b[700]; int n = 0; for (int i = 0; i < P_COUNT; i++) sapp(b, sizeof b, n, "%.4g|", getP(i));
    sapp(b, sizeof b, n, "%d|%d|%d|%.0f|%.0f|%.0f", drag, hover, W, pk[0] * 50, pk[1] * 50, glowOf(lv.light) * 200);
    for (int k = 0; k < 8; k++) sapp(b, sizeof b, n, "|%.0f", lv.ldr[k] > 0 ? std::log(lv.ldr[k]) * 400 : 0);
    std::string s(b, n); if (diag) s += diag(); return s; }
#ifndef TS_OWNVIEW
  void gone() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } win = 0; }
  void pump() { if (!dpy) return; bool redraw = false; while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); if (win && ev.type == DestroyNotify && ev.xdestroywindow.window == win) { gone(); continue; } if (win && ev.xany.window == win && handle(ev)) redraw = true; }
    if (!win) return; std::string sig = signature(); if (redraw || sig != lastSig) { lastSig = sig; draw(); } }
#endif
};
} // namespace etgui
