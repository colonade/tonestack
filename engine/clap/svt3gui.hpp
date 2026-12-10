// Oberfläche des AmpFett-SVT-3PRO-Plugins, gezeichnet mit Cairo (drawTo): unter Linux im X11-Fenster (im Host eingebettet), auf dem Mac/Windows über die eigene Ansicht.
// Oben die gezeichnete Frontplatte (engine/tools/svt3_panel.py, kein Foto, kein Logo) mit Zeigern, gedrückten Tasten, Schieberknöpfen und PEAK-LED,
// darunter der Modellstreifen (Last 4/8 Ω, Lautsprecher, Kennlinie des Mitten-Potis, Aussteuerung, Instrument/Ausgang) und der Frequenzgang.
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
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include "svt3geo_gen.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "svt3panel_jpg.h"
#include "widgets.hpp"
#include "autoin.hpp"

namespace s3gui {
constexpr double PI = 3.14159265358979323846;
// Parameterindizes wie im Plugin
enum { P_GAIN, P_BASS, P_MID, P_FREQ, P_TREB, P_MASTER, P_TGAIN, P_BRIGHT, P_PAD, P_UHI, P_ULO, P_EQ, P_G0, P_LEVEL = P_G0 + 9, P_LOAD, P_VIN, P_OUT, P_INREF, P_SPK, P_MIDTP, P_COUNT };
constexpr int NK = 7, NB = 5, NS = 10;
static const int KPARAM[NK] = {P_GAIN, P_BASS, P_MID, P_FREQ, P_TREB, P_MASTER, P_TGAIN};
static const char *KNAME[NK] = {"GAIN", "BASS", "MIDRANGE", "FREQUENCY", "TREBLE", "MASTER", "TUBE GAIN"};
static const char *FNAME[5] = {"220 Hz", "450 Hz", "800 Hz", "1.6 kHz", "3 kHz"};
static const int BPARAM[NB] = {P_BRIGHT, P_PAD, P_UHI, P_ULO, P_EQ};
static const char *BNAME[NB] = {"BRIGHT", "-15 dB", "ULTRA HI", "ULTRA LO", "GRAPHIC EQ"};
static const char *SNAME[NS] = {"33 Hz", "80 Hz", "150 Hz", "300 Hz", "600 Hz", "900 Hz", "2 kHz", "5 kHz", "9 kHz", "LEVEL"};
constexpr double FW = SV3W, FH = SV3H;
constexpr double STRIPU = 150, PLOTU = 300;
static const double TOTALH = FH + (STRIPU + PLOTU) * FW / tsw::UW;
constexpr double SW_Y = 88;
constexpr int NSW = 3;
static const double SW_X[NSW] = {50, 150, 250};   // LOAD, SPEAKER, MID POT
static const int SW_P[NSW] = {P_LOAD, P_SPK, P_MIDTP};
static const double KN_X[2] = {1010, 1120};   // INPUT, OUTPUT (Index 40, 41)
constexpr double KN_Y = 72;
constexpr int NF = 120;
inline double freqAt(int i) { return 20 * std::pow(1000.0, (double)i / (NF - 1)); }
static const char *REFLABEL = "all knobs at 5, 800 Hz, buttons out, EQ off";
inline double logTaper(double x) { if (x <= 0) return 0; if (x >= 1) return 1; const double m = 0.15; double b = (1 - m) / m; b = b * b; return (std::pow(b, x) - 1) / (b - 1); }

#ifdef TS_OWNVIEW
struct Gui : tsmac::Client {
  void *win = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0; std::function<void()> onTick;
#else
struct Gui {
  Display *dpy = nullptr; Window win = 0, parent = 0; cairo_surface_t *xs = nullptr; cairo_surface_t *img = nullptr; int W = 0, H = 0;
#endif
  std::function<double(int)> getP; std::function<void(int,double)> setP; std::function<std::string()> diag; std::function<void(int,bool)> gesture;
  double inPk = -999; std::function<void()> resetPeak;
  double meter[6] = {0, 0, 0, 0, 0, 0}; bool meterOn = false;   // Aussteuerung V1A, V1B, V2B, FX SEND (1 = ±14 V), Endstufen-V1A, Leistung (W an der Last)
  double led = 0;   // PEAK-LED: mittlere Helligkeit 0 … 1 (Kern), angezeigt mit der Wurzel (kurze Blitze sollen sichtbar bleiben)
  int osActive = 0;
  std::function<void(std::vector<double>&, std::vector<double>&)> computeCurves;
  std::vector<double> curve, refCurve; std::string curveKey; double curveTime = 0; bool curveStale = false;
  ~Gui() { if (img) cairo_surface_destroy(img); if (base) cairo_surface_destroy(base); }
  template <class... A> static void sapp(char *b, size_t cap, int &n, const char *f, A... a) { if (n < 0 || (size_t)n >= cap - 1) return; int k = std::snprintf(b + n, cap - n, f, a...); if (k > 0) n = (int)std::min((size_t)(n + k), cap - 1); }
  int drag = -1; double dragY0 = 0, dragV0 = 0; int hover = -1; bool showTip = false; double lastClick = 0; int lastClickId = -2;
  double scale() const { return (double)W / FW; }
  double uscale() const { return (double)W / tsw::UW; }
  void toLower(double x, double y, double &lx, double &ly) const { double u = uscale(); lx = x / u; ly = (y - FH * scale()) / u; }
  void loadImg() {
    if (!img) { int iw, ih, nch; unsigned char *px = stbi_load_from_memory(SVT3PANEL_JPG, (int)SVT3PANEL_JPG_LEN, &iw, &ih, &nch, 3);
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
  static double ang(double v) { return (-150 + 30 * v) * PI / 180; }
  static double knobAng(int i, double v) { if (KPARAM[i] == P_FREQ) { int k = std::max(0, std::min(4, (int)std::lround(v))); return SV3FPOS[k] * PI / 180; } return ang(v); }
  void knobText(int i, double v, char *buf, size_t n) const { int p = KPARAM[i];
    if (p == P_FREQ) { std::snprintf(buf, n, "MIDRANGE FREQUENCY  %d = %s", std::max(0, std::min(4, (int)std::lround(v))) + 1, FNAME[std::max(0, std::min(4, (int)std::lround(v)))]); return; }
    if (p == P_MID) { const bool t30 = getP(P_MIDTP) > 0.5; std::snprintf(buf, n, "MIDRANGE  %.1f  (pot %s)", v, t30 ? "30 % at center" : "linear"); return; }
    if (p == P_TGAIN) { std::snprintf(buf, n, "TUBE GAIN  %.1f  (power-amp tube supply, pot %.0f %%)", v, logTaper(v / 10) * 100); return; }
    std::snprintf(buf, n, "%s  %.1f  (pot %.0f %%, log 15 %%)", KNAME[i], v, logTaper(v / 10) * 100); }
#ifndef TS_OWNVIEW
  void draw() { if (!xs) return; cairo_t *c = cairo_create(xs); cairo_push_group(c); drawTo(c);
    cairo_pop_group_to_source(c); cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_paint(c); cairo_destroy(c); cairo_surface_flush(xs); XFlush(dpy); }
#endif
  cairo_surface_t *base = nullptr; double baseS = 0;
  static double slY(double v) { return SV3SLB - (SV3SLB - SV3SLT) * std::max(0.0, std::min(10.0, v)) / 10; }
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
    // Stecker in der Buchse
    { const double *J = SV3JACK; setrgb(c, 0xe0382a); cairo_set_line_width(c, 3); cairo_new_path(c); cairo_arc(c, J[0], J[1], J[2] + 4, 0, 2 * PI); cairo_stroke(c);
      setrgb(c, 0x202020); cairo_new_path(c); cairo_arc(c, J[0], J[1], J[2] * 0.42, 0, 2 * PI); cairo_fill(c); setrgb(c, 0x8a8a8a); cairo_set_line_width(c, 1.5); cairo_new_path(c); cairo_arc(c, J[0], J[1], J[2] * 0.42, 0, 2 * PI); cairo_stroke(c); }
    // Zeiger
    for (int i = 0; i < NK; i++) { const double *g = SV3KNOB[i];
      cairo_save(c); cairo_translate(c, g[0], g[1]); cairo_rotate(c, knobAng(i, v[KPARAM[i]])); cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
      setrgb(c, 0xf2f2f2); cairo_set_line_width(c, 3.5); cairo_move_to(c, 0, -g[2] * 0.2); cairo_line_to(c, 0, -g[2] * 0.95); cairo_stroke(c); cairo_restore(c);
      if (i == drag || i == hover) { setrgb(c, 0xffd34d); cairo_set_line_width(c, 3); cairo_new_path(c); cairo_arc(c, g[0], g[1], g[2] * 1.1, 0, 2 * PI); cairo_stroke(c); } }
    // Tasten: gedrückt heller und mit Leuchtpunkt
    for (int k = 0; k < NB; k++) { const double *b = SV3BTN[k]; const bool on = v[BPARAM[k]] > 0.5; double x = b[0] - b[2] / 2, y = b[1] - b[3] / 2;
      if (on) { setrgb(c, 0xc9ccd2); cairo_rectangle(c, x + 2, y + 2, b[2] - 4, b[3] - 4); cairo_fill(c); setrgb(c, k == 4 ? 0x3ec25a : 0xffb02e); cairo_new_path(c); cairo_arc(c, b[0], b[1], 3.2, 0, 2 * PI); cairo_fill(c); }
      if (hover == 20 + k) { setrgb(c, 0xffd34d); cairo_set_line_width(c, 2.5); cairo_rectangle(c, x - 6, y - 6, b[2] + 12, b[3] + 12); cairo_stroke(c); } }
    // PEAK-LED (Vorstufe): rote Linse, Helligkeit aus dem Kern, mit Schein
    { const double a = meterOn ? std::min(1.0, std::sqrt(std::max(0.0, led))) : 0.0;
      if (a > 0.02) { const double *L = SV3LED; cairo_pattern_t *g = cairo_pattern_create_radial(L[0], L[1], 0, L[0], L[1], L[2] * 3.2);
        cairo_pattern_add_color_stop_rgba(g, 0, 1, 0.25, 0.18, 0.55 * a); cairo_pattern_add_color_stop_rgba(g, 1, 1, 0.1, 0.05, 0); cairo_set_source(c, g); cairo_new_path(c); cairo_arc(c, L[0], L[1], L[2] * 3.2, 0, 2 * PI); cairo_fill(c); cairo_pattern_destroy(g);
        setrgb(c, 0xff3b2a, a); cairo_new_path(c); cairo_arc(c, L[0], L[1], L[2], 0, 2 * PI); cairo_fill(c); setrgb(c, 0xffd0c8, a * 0.8); cairo_new_path(c); cairo_arc(c, L[0] - L[2] * 0.3, L[1] - L[2] * 0.3, L[2] * 0.35, 0, 2 * PI); cairo_fill(c); } }
    // Schieberknöpfe
    for (int k = 0; k < NS; k++) { double x = SV3SLX[k], y = slY(v[P_G0 + k]);
      setrgb(c, 0x000000, 0.35); cairo_rectangle(c, x - 12, y - 6, 26, 14); cairo_fill(c);
      setrgb(c, 0x1c1d20); cairo_rectangle(c, x - 13, y - 7, 26, 14); cairo_fill(c); setrgb(c, 0xf2f2f2); cairo_rectangle(c, x - 13, y - 1, 26, 2); cairo_fill(c);
      if (drag == 50 + k || hover == 50 + k) { setrgb(c, 0xffd34d); cairo_set_line_width(c, 2.5); cairo_rectangle(c, x - 16, y - 10, 32, 20); cairo_stroke(c); } }
    cairo_restore(c);
    // ---- Modellstreifen ----
    const double u = uscale();
    char vt[2][40]; tsin::valueText(vt[0], 40, v[P_VIN], v[P_INREF] > 0.5); std::snprintf(vt[1], 40, "%+.1f dB", v[P_OUT]);
    cairo_save(c); cairo_translate(c, 0, FH * s); cairo_scale(c, u, u);
    setrgb(c, 0x191b1f); cairo_rectangle(c, 0, 0, tsw::UW, STRIPU); cairo_fill(c); setrgb(c, 0x2a2d33); cairo_rectangle(c, 0, 0, tsw::UW, 1); cairo_fill(c);
    setrgb(c, 0x6c7079); tsw::text(c, "PLUGIN VERSION " TS_VERSION, 16, 20, 12, false);
    if (diag) { std::string d = diag(); setrgb(c, 0x8d919a); tsw::text(c, d.c_str(), tsw::UW - 16, 20, 12, false, 2); }
    { const char *tl[2] = {"4 OHM", "8 OHM"}; tsw::toggle(c, SW_X[0], SW_Y, 2, v[P_LOAD] > 0.5 ? 1 : 0, "LOAD", tl, "resistive");
      const char *oo[2] = {"ON", "OFF"}; tsw::toggle(c, SW_X[1], SW_Y, 2, v[P_SPK] > 0.5 ? 0 : 1, "SPEAKER", oo, "8x10 sealed, est.");
      const char *tm[2] = {"LINEAR", "30 %"}; tsw::toggle(c, SW_X[2], SW_Y, 2, v[P_MIDTP] > 0.5 ? 1 : 0, "MID POT", tm, "taper unclear"); }
    // Aussteuerung: Gitterhub je Stufe (1 = Gitter erreicht 0 V, Strich), FX SEND (1 = ±14 V), Leistung an der Last (Strich = 450 W)
    { const char *tn[6] = {"V1A input", "V1B gain", "V2B mid", "FX send", "amp V1A", "power"};
      double lx = 640, bx = 715, bw = 85, bh = 13, y0 = 36, dy = 18; setrgb(c, 0xdcdee2); tsw::text(c, "DRIVE", lx, 30, 13, true);
      for (int i = 0; i < 6; i++) { double by = y0 + i * dy; setrgb(c, 0x9a9ea6); tsw::text(c, tn[i], lx, by + 11, 11.5, false);
        setrgb(c, 0x0f1114); cairo_rectangle(c, bx, by, bw, bh); cairo_fill(c); setrgb(c, 0x2e3138); cairo_set_line_width(c, 1); cairo_rectangle(c, bx + 0.5, by + 0.5, bw - 1, bh - 1); cairo_stroke(c);
        double x = meter[i], f, mark; bool over; char t[24];
        if (i < 5) { f = std::min(1.0, x / 1.5); mark = 1 / 1.5; over = x >= 1; std::snprintf(t, sizeof t, "%.0f %%", x * 100); }
        else { f = std::min(1.0, x / 450 / 1.25); mark = 1 / 1.25; over = x > 450; if (x < 0.05) std::snprintf(t, sizeof t, "-"); else std::snprintf(t, sizeof t, x < 10 ? "%.1f W" : "%.0f W", x); }
        if (meterOn) { setrgb(c, over ? 0xff3b2a : f > mark * 0.7 ? 0xe8b23c : 0x3ec25a); cairo_rectangle(c, bx + 1, by + 1, (bw - 2) * f, bh - 2); cairo_fill(c); }
        setrgb(c, 0xffffff, 0.45); cairo_rectangle(c, bx + 1 + (bw - 2) * mark - 0.5, by, 1, bh); cairo_fill(c);
        setrgb(c, over && meterOn ? 0xffb3a8 : 0xcfd1d6); tsw::text(c, meterOn ? t : "-", bx + bw + 10, by + 11, 11.5, false); } }
    for (int i = 0; i < 2; i++) { double uu = i == 0 ? tsin::vinU(v[P_VIN]) : (v[P_OUT] + 36) / 60;
      tsw::smallKnobV(c, KN_X[i], KN_Y, uu, i == 0 ? "INPUT" : "OUTPUT", vt[i], drag == 40 + i || hover == 40 + i, false); }
    { char xt[64]; tsin::extraText(xt, sizeof xt, inPk, v[P_INREF] > 0.5); setrgb(c, 0x9a9ea6); tsw::text(c, xt, KN_X[0], KN_Y + 76, 11, false, 1); }
    // Frequenzgang (Kleinsignal im Arbeitspunkt, bezogen auf 1 kHz), höchstens alle 100 ms neu
    { char kb[400]; int kn = 0; for (int id = 0; id < P_COUNT; id++) { if (id == P_VIN || id == P_OUT || id == P_INREF) continue; sapp(kb, sizeof kb, kn, "%.4g|", v[id]); }
      std::string key(kb, kn); double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
      if (computeCurves && key != curveKey && (now - curveTime > 0.1 || curve.empty())) { computeCurves(curve, refCurve); curveKey = key; curveTime = now; }
      curveStale = computeCurves && key != curveKey; }
    { cairo_save(c); cairo_translate(c, 0, STRIPU); setrgb(c, 0x14161a); cairo_rectangle(c, 0, 0, tsw::UW, PLOTU); cairo_fill(c);
      double px0 = 58, px1 = tsw::UW - 18, py0 = 36, py1 = PLOTU - 40;
      setrgb(c, 0xc8ccd4); tsw::text(c, v[P_SPK] > 0.5 ? "FREQUENCY RESPONSE  (small signal, re 1 kHz, sound pressure)" : "FREQUENCY RESPONSE  (small signal, speaker output, re 1 kHz)", px0, 22, 13, true);
      tsw::plot(c, curve, refCurve, NF, freqAt, px0, px1, py0, py1, REFLABEL, true); cairo_restore(c); }
    cairo_restore(c);
    // Wertanzeige
    if (showTip && (drag >= 0 || hover >= 0)) { int i = drag >= 0 ? drag : hover; char buf[128]; double ax, ay;
      if (i < NK) { const double *g = SV3KNOB[i]; ax = g[0] * s; ay = (g[1] - g[2] * 1.15) * s; knobText(i, v[KPARAM[i]], buf, sizeof buf); }
      else if (i >= 50) { int k = i - 50; ax = SV3SLX[k] * s; ay = (slY(v[P_G0 + k]) - 18) * s; double p = v[P_G0 + k]; std::snprintf(buf, sizeof buf, "%s  %+.1f  (%s)", SNAME[k], p - 5, std::fabs(p - 5) < 0.05 ? "center detent" : p > 5 ? "boost" : "cut"); }
      else if (i >= 40) { ax = KN_X[i - 40] * u; ay = FH * s + (KN_Y - 30) * u; std::snprintf(buf, sizeof buf, "%s", vt[i - 40]); }
      else { int k = i - 20; ax = SV3BTN[k][0] * s; ay = (SV3BTN[k][1] - 34) * s; std::snprintf(buf, sizeof buf, "%s: %s", BNAME[k], v[BPARAM[k]] > 0.5 ? "IN (on)" : "OUT (off)"); }
      tsw::tip(c, buf, ax, ay, u, W); }
  }
  // ---- Treffer ----
  int hitKnob(double px, double py) const { double s = scale(), x = px / s, y = py / s; for (int i = 0; i < NK; i++) { double dx = x - SV3KNOB[i][0], dy = y - SV3KNOB[i][1]; if (dx*dx + dy*dy <= SV3KNOB[i][2] * SV3KNOB[i][2] * 1.69) return i; }
    for (int k = 0; k < NS; k++) if (std::fabs(x - SV3SLX[k]) <= 18 && y >= SV3SLT - 12 && y <= SV3SLB + 12) return 50 + k;
    double lx, ly; toLower(px, py, lx, ly); for (int i = 0; i < 2; i++) { double dx = lx - KN_X[i], dy = ly - KN_Y; if (dx*dx + dy*dy <= 32 * 32) return 40 + i; } return -1; }
  int hitButton(double x, double y) const { double s = scale(); x /= s; y /= s; for (int k = 0; k < NB; k++) if (std::fabs(x - SV3BTN[k][0]) <= SV3BTN[k][2] / 2 + 8 && std::fabs(y - SV3BTN[k][1]) <= SV3BTN[k][3] / 2 + 8) return k; return -1; }
  int hitSwitch(double x, double y, int &half) const { double lx, ly; toLower(x, y, lx, ly); for (int k = 0; k < NSW; k++) { half = tsw::toggleHit(lx, ly, SW_X[k], SW_Y, 30); if (half >= 0) return SW_P[k]; } return -1; }
  void moveSwitch(int p, int dir) { setP(p, dir == 0 ? (getP(p) > 0.5 ? 0 : 1) : (dir < 0) == (p == P_SPK) ? 1 : 0); }   // SPEAKER: oben = ON; LOAD: oben = 4 Ω; MID POT: oben = linear
  int knobParam(int i) const { return i < NK ? KPARAM[i] : i >= 50 ? P_G0 + i - 50 : i == 40 ? P_VIN : P_OUT; }
  double knobVal(int i) const { if (i < NK) return KPARAM[i] == P_FREQ ? getP(P_FREQ) * 2.5 : getP(KPARAM[i]); if (i >= 50) return getP(P_G0 + i - 50); return i == 40 ? tsin::vinU(getP(P_VIN)) * 10 : (getP(P_OUT) + 36) / 60 * 10; }
  void setKnob(int i, double u, bool snap = false) { u = std::max(0.0, std::min(10.0, u)); if (i < NK) { if (KPARAM[i] == P_FREQ) setP(P_FREQ, std::lround(u / 2.5)); else setP(KPARAM[i], std::round(u * 10) / 10); }
    else if (i >= 50) { double q = std::round(u * 10) / 10; if (snap && std::fabs(q - 5) < 0.25) q = 5; setP(P_G0 + i - 50, q); }   // Schieber rasten beim Ziehen in der Mitte (Mausrad nicht, sonst käme es aus der Mitte nicht heraus)
    else if (i == 40) setP(P_VIN, tsin::vinFromU(u / 10)); else setP(P_OUT, std::round((u / 10 * 60 - 36) * 2) / 2); }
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
  bool hitInRef(double px, double py) const { double lx, ly; toLower(px, py, lx, ly); return std::fabs(lx - KN_X[0]) < 85 && ly > KN_Y + 64 && ly < KN_Y + 82; }
  // kind 0 drücken (button 1 links, 4/5 Mausrad), 1 bewegen, 2 loslassen, 3 verlassen; now in Sekunden
  bool onMouse(int kind, double x, double y, int button, double now) {
    switch (kind) {
      case 0: {
        if (button == 4 || button == 5) { int k = hitKnob(x, y); if (k >= 0) setKnob(k, knobVal(k) + (button == 4 ? 0.2 : -0.2)); else { int half, p = hitSwitch(x, y, half); if (p >= 0) moveSwitch(p, button == 4 ? -1 : 1); } return true; }
        if (button != 1) return false;
        if (hitInRef(x, y)) { if (getP(P_INREF) > 0.5) setP(P_INREF, 0); else if (resetPeak) resetPeak(); return true; }
        int k = hitKnob(x, y);
        if (k >= 0) { if (k == lastClickId && now - lastClick < 0.35) { setKnob(k, k == 40 ? tsin::vinU(100) * 10 : k == 41 ? 6 : k == 6 ? 10 : 5); }
          else { drag = k; dragY0 = y; dragV0 = knobVal(k); if (gesture) gesture(knobParam(k), true); } showTip = true; lastClick = now; lastClickId = k; return true; }
        int b = hitButton(x, y); if (b >= 0) { int p = BPARAM[b]; setP(p, getP(p) > 0.5 ? 0 : 1); return true; }
        { int half, sw = hitSwitch(x, y, half); if (sw >= 0) { moveSwitch(sw, 0); return true; } }
        return false; }
      case 1: {
        if (drag >= 0) { double k = drag >= 50 ? 10.0 / ((SV3SLB - SV3SLT) * scale()) : drag >= 40 ? 10.0 / 200 / uscale() : 10.0 / 250 / scale(); setKnob(drag, dragV0 + (dragY0 - y) * k, true); return true; }
        int h = hitKnob(x, y); if (h < 0) { int b = hitButton(x, y); if (b >= 0) h = 20 + b; }
        bool changed = h != hover; hover = h; showTip = h >= 0; return changed; }
      case 2: if (button == 1 && drag >= 0) { if (gesture) gesture(knobParam(drag), false); drag = -1; return true; } return false;
      case 3: { bool changed = hover >= 0; hover = -1; if (drag < 0) showTip = false; return changed; }
      default: return false;
    }
  }
  std::string lastSig;
  std::string signature() const { char b[600]; int n = 0; for (int i = 0; i < P_COUNT; i++) sapp(b, sizeof b, n, "%.4g|", getP(i)); sapp(b, sizeof b, n, "%.1f|", inPk);
    for (int i = 0; i < 6; i++) sapp(b, sizeof b, n, "%d|", (int)std::lround(std::log10(1 + std::min(std::max(meter[i], 0.0), 999.0)) * 60));
    sapp(b, sizeof b, n, "%d|", (int)std::lround(std::sqrt(std::min(std::max(led, 0.0), 1.0)) * 40));
    sapp(b, sizeof b, n, "%d|%d|%d|%d|%d|%d", meterOn ? 1 : 0, drag, hover, showTip ? 1 : 0, W, curveStale ? (int)(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count() * 10) : 0); std::string s(b, n); if (diag) s += diag(); return s; }
#ifndef TS_OWNVIEW
  void gone() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } win = 0; }
  void pump() { if (!dpy) return; bool redraw = false; while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); if (win && ev.type == DestroyNotify && ev.xdestroywindow.window == win) { gone(); continue; } if (win && ev.xany.window == win && handle(ev)) redraw = true; }
    if (!win) return; std::string sig = signature(); if (redraw || sig != lastSig) { lastSig = sig; draw(); } }
#endif
};
} // namespace s3gui
