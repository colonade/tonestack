// Oberfläche des Mothers Drummer, ganz mit Cairo gezeichnet (kein Bild): unter Linux im X11-Fenster, auf dem Mac über cairo_cg.hpp/macview.mm, unter
// Windows über cairo_win.hpp/winview.cpp. Eigene Gestaltung (nicht die Frontplatte der Vorlage): oben Oszillatoren und Mischer, darunter Filter und
// VCA, darunter Sequencer; rechts das Patchfeld (Kabel von Ausgang zu Eingang ziehen, Klick auf einen belegten Eingang nimmt das Kabel auf);
// unten der Streifen mit Statuszeile, CLOCK, EXT AUDIO, QUALITY und OUTPUT.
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
#include "mothers_params.hpp"
#include "widgets.hpp"

namespace mdgui {
using namespace mothers;
constexpr double PI = 3.14159265358979323846;
constexpr double FW = 1600, PH = 560, TOTALH = 670;   // Breite, Höhe der Platte, Gesamthöhe mit Streifen
struct Knob { int p; double x, y, r; const char *l1, *l2; };
constexpr int NTOP = 17, NK = NTOP + 16 + 1;           // Regler der Platte, 8 PITCH + 8 VELOCITY, OUTPUT
constexpr double SEQX = 470, SEQDX = 78, PITCHY = 440, VELY = 506, LEDY = 398;
static const Knob KTOP[NTOP] = {
  {P_VCODEC, 80, 118, 28, "VCO DECAY", 0}, {P_EG1, 180, 118, 28, "VCO 1", "EG AMOUNT"}, {P_VCO1, 290, 118, 34, "VCO 1", "FREQUENCY"},
  {P_FM, 430, 118, 28, "1-2 FM", "AMOUNT"}, {P_EG2, 560, 118, 28, "VCO 2", "EG AMOUNT"}, {P_VCO2, 670, 118, 34, "VCO 2", "FREQUENCY"},
  {P_LVL1, 850, 118, 28, "VCO 1", "LEVEL"}, {P_LVLN, 945, 118, 28, "NOISE / EXT", "LEVEL"}, {P_LVL2, 1040, 118, 28, "VCO 2", "LEVEL"},
  {P_CUT, 200, 290, 34, "CUTOFF", 0}, {P_RES, 310, 290, 28, "RESONANCE", 0}, {P_VCFDEC, 470, 290, 28, "VCF DECAY", 0}, {P_VCFEG, 570, 290, 28, "VCF", "EG AMOUNT"},
  {P_VCFMOD, 670, 290, 28, "NOISE /", "VCF MOD"}, {P_VCADEC, 850, 290, 28, "VCA DECAY", 0}, {P_VOL, 1040, 290, 28, "VOLUME", 0},
  {P_TEMPO, 80, 462, 30, "TEMPO", 0} };
struct Sw { int p; double x, y; int n; int val[3]; const char *title; const char *lab[3]; };
constexpr int NSW = 6;
static const Sw SW[NSW] = {
  {P_WAVE1, 352, 118, 2, {0, 1, 0}, "WAVE", {"TRI", "SQR", 0}}, {P_SYNC, 490, 118, 2, {1, 0, 0}, "SYNC", {"ON", "OFF", 0}}, {P_WAVE2, 732, 118, 2, {0, 1, 0}, "WAVE", {"TRI", "SQR", 0}},
  {P_SEQPITCH, 46, 298, 3, {0, 1, 2}, "", {"VCO 1&2", "OFF", "VCO 2"}}, {P_HP, 380, 290, 2, {1, 0, 0}, "MODE", {"HP", "LP", 0}}, {P_VCAEG, 752, 290, 2, {1, 0, 0}, "VCA EG", {"FAST", "SLOW", 0}} };
constexpr int NBTN = 3;   // RUN/STOP (Parameter), TRIGGER, ADVANCE (Ereignisse)
static const double BTNX[NBTN] = {175, 255, 335}; constexpr double BTNY = 462, BTNR = 23;
static const char *BTNL[NBTN] = {"RUN / STOP", "TRIGGER", "ADVANCE"};
// Patchfeld: 3 Spalten × 8 Zeilen; eigene Anordnung (die der Vorlage ist nicht belegt): links und Mitte die 15 Eingänge, unten Mitte und rechts die 9 Ausgänge
struct Jack { bool out; int idx; const char *name; };
constexpr int NJ = 24; constexpr double JX0 = 1190, JDX = 150, JY0 = 66, JDY = 58, JR = 13;
static const Jack JK[NJ] = {
  {false, dfam::I_TRIGGER, "TRIGGER"}, {false, dfam::I_VCA_CV, "VCA CV"}, {false, dfam::I_VELOCITY, "VELOCITY"}, {false, dfam::I_VCA_DECAY, "VCA DECAY"},
  {false, dfam::I_EXT_AUDIO, "EXT AUDIO"}, {false, dfam::I_VCF_DECAY, "VCF DECAY"}, {false, dfam::I_NOISE_LEVEL, "NOISE LEVEL"}, {false, dfam::I_VCO_DECAY, "VCO DECAY"},
  {false, dfam::I_VCF_MOD, "VCF MOD"}, {false, dfam::I_VCO1_CV, "VCO 1 CV"}, {false, dfam::I_FM_AMT, "1-2 FM AMT"}, {false, dfam::I_VCO2_CV, "VCO 2 CV"},
  {false, dfam::I_TEMPO, "TEMPO"}, {false, dfam::I_RUN_STOP, "RUN / STOP"}, {false, dfam::I_ADV_CLOCK, "ADV / CLOCK"}, {true, dfam::O_VCA, "VCA"},
  {true, dfam::O_VCA_EG, "VCA EG"}, {true, dfam::O_VCF_EG, "VCF EG"}, {true, dfam::O_VCO_EG, "VCO EG"}, {true, dfam::O_VCO1, "VCO 1"},
  {true, dfam::O_VCO2, "VCO 2"}, {true, dfam::O_TRIGGER, "TRIGGER"}, {true, dfam::O_VELOCITY, "VELOCITY"}, {true, dfam::O_PITCH, "PITCH"} };
inline double jx(int j) { return JX0 + JDX * (j / 8); }
inline double jy(int j) { return JY0 + JDY * (j % 8); }
static const int CABLE[9] = {0xe0564a, 0xf2a53a, 0xf2d64e, 0x69c46f, 0x4dc0c8, 0x4d8dff, 0xa678e8, 0xe06fb4, 0xd8d8d8};
// Streifen: Kästen CLOCK, EXT AUDIO, QUALITY; Knopf OUTPUT
constexpr double BX = 1110, BW = 280, BH = 22, BY0 = PH + 22, BDY = 28, OUTX = 1470, OUTY = PH + 48;
// Zustand vom Audiofaden
struct Live { int step = 0; bool run = false; unsigned trig = 0; double eg[3] = {0, 0, 0}; bool playing = false; };

#ifdef TS_OWNVIEW
struct Gui : tsmac::Client {
  void *win = nullptr; int W = 0, H = 0; std::function<void()> onTick;
#else
struct Gui {
  Display *dpy = nullptr; Window win = 0, parent = 0; cairo_surface_t *xs = nullptr; int W = 0, H = 0;
#endif
  std::function<double(int)> getP; std::function<void(int,double)> setP; std::function<std::string()> diag; std::function<void(int,bool)> gesture;
  std::function<void(Live&)> live; std::function<void(int)> action;   // action: dfam::B_TRIGGER, dfam::B_ADVANCE
  Live lv; int drag = -1; double dragY0 = 0, dragV0 = 0; int hover = -1; double lastClick = 0; int lastClickId = -2;
  int cableFrom = -1, pickIn = -1; double mx = 0, my = 0; int flash = 0; unsigned lastTrig = 0;   // cableFrom: Buchse (0 … NJ−1), von der ein Kabel gezogen wird
  template <class... A> static void sapp(char *b, size_t cap, int &n, const char *f, A... a) { if (n < 0 || (size_t)n >= cap - 1) return; int k = std::snprintf(b + n, cap - n, f, a...); if (k > 0) n = (int)std::min((size_t)(n + k), cap - 1); }
  double scale() const { return (double)W / FW; }
  void loadImg() {}   // kein Bild: die Platte ist gezeichnet (Aufruf aus mac/test/render.mm)
#ifdef TS_OWNVIEW
  bool attach(void *parentView, int w, int h) { W = w; H = h; win = tsmac::create(parentView, w, h, this); return win != nullptr; }
  void show() { tsmac::show(win); }
  void hide() { tsmac::hide(win); }
  void resize(int w, int h) { W = w; H = h; tsmac::setSize(win, w, h); }
  void destroy() { if (win) { tsmac::destroy(win); win = nullptr; } }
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
    return true; }
  void show() { if (win && xs) { XMapWindow(dpy, win); XFlush(dpy); } }
  void hide() { if (win) { XUnmapWindow(dpy, win); XFlush(dpy); } }
  void resize(int w, int h) { W = w; H = h; if (win && xs) { XResizeWindow(dpy, win, w, h); cairo_xlib_surface_set_size(xs, w, h); } }
  void destroy() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } if (win) { XDestroyWindow(dpy, win); win = 0; } }
  void draw() { if (!xs) return; cairo_t *c = cairo_create(xs); cairo_push_group(c); drawTo(c);
    cairo_pop_group_to_source(c); cairo_set_operator(c, CAIRO_OPERATOR_SOURCE); cairo_paint(c); cairo_destroy(c); cairo_surface_flush(xs); XFlush(dpy); }
#endif
  static void col(cairo_t *c, int hex, double a = 1) { cairo_set_source_rgba(c, ((hex >> 16) & 255) / 255.0, ((hex >> 8) & 255) / 255.0, (hex & 255) / 255.0, a); }
  int ip(int id) const { double v = getP(id); if (!std::isfinite(v)) v = PD[id].def; return (int)std::lround(std::max(PD[id].lo, std::min(PD[id].hi, v))); }
  double gp(int id) const { double v = getP(id); if (!std::isfinite(v)) v = PD[id].def; return std::max(PD[id].lo, std::min(PD[id].hi, v)); }
  // Regler i: 0 … NTOP−1 Platte, dann 8 PITCH, 8 VELOCITY, zuletzt OUTPUT
  Knob knob(int i) const { if (i < NTOP) return KTOP[i]; if (i < NTOP + 8) return {P_PITCH1 + i - NTOP, SEQX + SEQDX * (i - NTOP), PITCHY, 17, 0, 0};
    if (i < NTOP + 16) return {P_VEL1 + i - NTOP - 8, SEQX + SEQDX * (i - NTOP - 8), VELY, 17, 0, 0}; return {P_OUT, OUTX, OUTY, 22, 0, 0}; }
  double u01(int i) const { const int id = knob(i).p; const PDef &d = PD[id]; return (gp(id) - d.lo) / (d.hi - d.lo); }
  void setKnob(int i, double u) { u = std::max(0.0, std::min(1.0, u)); const int id = knob(i).p; const PDef &d = PD[id]; double x = d.lo + (d.hi - d.lo) * u;
    const double q = id >= P_PITCH1 && id < P_VEL1 ? 1.0 / 120 : id == P_OUT ? 0.5 : 0.05; x = std::round(x / q) * q; setP(id, std::max(d.lo, std::min(d.hi, x))); }
  double wheelStep(int i) const { const int id = knob(i).p; const PDef &d = PD[id]; return (id >= P_PITCH1 && id < P_VEL1 ? 1.0 / 12 : id == P_OUT ? 0.5 : 0.2) / (d.hi - d.lo); }   // PITCH: ein Halbton
  double knobDefault(int i) const { const PDef &d = PD[knob(i).p]; return (d.def - d.lo) / (d.hi - d.lo); }

  void drawKnob(cairo_t *c, const Knob &k, double u, bool hot, bool bip) {
    // Skala
    col(c, 0x6f747c); cairo_set_line_width(c, 1.4); const int nt = bip ? 11 : 11;
    for (int t = 0; t < nt; t++) { const double a = (-150 + 300.0 * t / (nt - 1)) * PI / 180, r0 = k.r + 4, r1 = k.r + (t == 0 || t == nt - 1 || t == nt / 2 ? 10 : 7);
      cairo_move_to(c, k.x + r0 * std::sin(a), k.y - r0 * std::cos(a)); cairo_line_to(c, k.x + r1 * std::sin(a), k.y - r1 * std::cos(a)); cairo_stroke(c); }
    cairo_pattern_t *g = cairo_pattern_create_radial(k.x - k.r * 0.3, k.y - k.r * 0.35, 1, k.x, k.y, k.r); cairo_pattern_add_color_stop_rgba(g, 0, 0.30, 0.30, 0.31, 1); cairo_pattern_add_color_stop_rgba(g, 1, 0.07, 0.07, 0.08, 1);
    cairo_new_path(c); cairo_arc(c, k.x, k.y, k.r, 0, 2 * PI); cairo_set_source(c, g); cairo_fill(c); cairo_pattern_destroy(g);
    col(c, 0x4a4d53); cairo_set_line_width(c, 1.3); cairo_new_path(c); cairo_arc(c, k.x, k.y, k.r, 0, 2 * PI); cairo_stroke(c);
    cairo_save(c); cairo_translate(c, k.x, k.y); cairo_rotate(c, (-150 + 300 * u) * PI / 180); col(c, 0xf2f2ee); cairo_set_line_width(c, k.r > 20 ? 3.5 : 2.6); cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(c, 0, -k.r * 0.25); cairo_line_to(c, 0, -k.r * 0.9); cairo_stroke(c); cairo_restore(c);
    if (hot) { col(c, 0xffc247); cairo_set_line_width(c, 2.2); cairo_new_path(c); cairo_arc(c, k.x, k.y, k.r + 13, 0, 2 * PI); cairo_stroke(c); }
    if (k.l1) { col(c, 0xe4e6ea); tsw::text(c, k.l1, k.x, k.y + k.r + 28, 12, true, 1); if (k.l2) tsw::text(c, k.l2, k.x, k.y + k.r + 43, 12, true, 1); } }
  void drawSw(cairo_t *c, const Sw &w, bool hot) {
    const int v = ip(w.p); int pos = 0; for (int i = 0; i < w.n; i++) if (w.val[i] == v) pos = i;
    const double h = w.n == 3 ? 62 : 44, y0 = w.y - h / 2;
    col(c, 0xe4e6ea); tsw::text(c, w.title, w.x, y0 - 12, 11, true, 1);
    col(c, 0x0d0d0e); tsw::rrect(c, w.x - 11, y0, 22, h, 5); cairo_fill(c); col(c, hot ? 0xffc247 : 0x4a4d53); cairo_set_line_width(c, hot ? 2 : 1.2); tsw::rrect(c, w.x - 11, y0, 22, h, 5); cairo_stroke(c);
    const double py = y0 + 11 + (h - 22) * pos / (w.n - 1); col(c, 0xdcdcd6); cairo_new_path(c); cairo_arc(c, w.x, py, 8, 0, 2 * PI); cairo_fill(c);
    for (int i = 0; i < w.n; i++) { const double ly = y0 + 15 + (h - 22) * i / (w.n - 1); col(c, i == pos ? 0xffd98a : 0x8d919a); tsw::text(c, w.lab[i], w.x + 17, ly, 10.5, i == pos); } }
  void jackPos(int j, double &x, double &y) const { x = jx(j); y = jy(j); }
  int outJack(int o) const { for (int j = 0; j < NJ; j++) if (JK[j].out && JK[j].idx == o) return j; return -1; }
  void cable(cairo_t *c, double x0, double y0, double x1, double y1, int hex, double a) {
    const double d = std::hypot(x1 - x0, y1 - y0), sag = 18 + 0.12 * d; cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND); cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
    for (int pass = 0; pass < 2; pass++) { cairo_new_path(c); for (int i = 0; i <= 20; i++) { const double t = i / 20.0, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t); if (i == 0) cairo_move_to(c, x, y); else cairo_line_to(c, x, y); }
      if (pass == 0) { col(c, 0x000000, 0.45 * a); cairo_set_line_width(c, 8); } else { col(c, hex, a); cairo_set_line_width(c, 5); } cairo_stroke(c); }
    col(c, hex, a); cairo_new_path(c); cairo_arc(c, x0, y0, 8, 0, 2 * PI); cairo_fill(c); cairo_new_path(c); cairo_arc(c, x1, y1, 8, 0, 2 * PI); cairo_fill(c); }
  std::string status() const {   // Regler unter der Maus oder am Zug: Name, Wert, Bedeutung
    const int i = drag >= 0 ? drag : hover; char b[200];
    if (i >= 0 && i < NK && knob(i).p >= 0) { const int id = knob(i).p; const double v = gp(id); char m[64]; meaning(id, v, m, sizeof m);
      if (id == P_OUT) std::snprintf(b, sizeof b, "%s: %+.1f dB", PD[id].name, v);
      else if (id >= P_PITCH1 && id < P_VEL1) std::snprintf(b, sizeof b, "%s: %+.3f V (%+.1f semitones)", PD[id].name, v, v * 12);
      else std::snprintf(b, sizeof b, m[0] ? "%s: %.2f  (%s)" : "%s: %.2f", PD[id].name, v, m);
      return b; }
    if (i >= 300 && i < 300 + NJ) { const Jack &j = JK[i - 300]; if (j.out) std::snprintf(b, sizeof b, "Output %s: drag to an input", j.name);
      else { const int k = ip(P_PATCH0 + j.idx); std::snprintf(b, sizeof b, k ? "Input %s <- %s (click to pull the cable)" : "Input %s: free (drag to an output)", j.name, N_SRC[k]); } return b; }
    return "Drag a knob up/down, wheel = small steps (PITCH: semitones), double click = default"; }
  void drawTo(cairo_t *c) {
    const double s = scale(); if (live) live(lv);
    col(c, 0x0a0a0a); cairo_paint(c); cairo_save(c); cairo_scale(c, s, s);
    // Platte
    { cairo_pattern_t *g = cairo_pattern_create_linear(0, 0, 0, PH); cairo_pattern_add_color_stop_rgba(g, 0, 0.15, 0.155, 0.165, 1); cairo_pattern_add_color_stop_rgba(g, 1, 0.105, 0.11, 0.12, 1);
      cairo_rectangle(c, 0, 0, FW, PH); cairo_set_source(c, g); cairo_fill(c); cairo_pattern_destroy(g); }
    auto frame = [&](double x, double y, double w, double h, const char *t) { col(c, 0x34373d); cairo_set_line_width(c, 1.2); tsw::rrect(c, x, y, w, h, 8); cairo_stroke(c);
      if (t) { cairo_text_extents_t e; tsw::font(c, 12, true); cairo_text_extents(c, t, &e); col(c, 0x1c1d20); cairo_rectangle(c, x + 14, y - 8, e.width + 14, 16); cairo_fill(c); col(c, 0x9fb7d6); tsw::text(c, t, x + 21, y + 4, 12, true); } };
    frame(18, 30, 760, 172, "OSCILLATORS"); frame(796, 30, 296, 172, "MIXER"); frame(18, 218, 116, 150, "SEQ PITCH MOD"); frame(146, 218, 578, 150, "FILTER"); frame(736, 218, 356, 150, "VCA");
    frame(18, 384, 1074, 162, "SEQUENCER"); frame(1110, 30, 472, 516, "PATCHBAY");
    col(c, 0xe9e9e4); tsw::text(c, "MOTHERS DRUMMER", 18, 20, 15, true); col(c, 0x80858e); tsw::text(c, "analog percussion synthesizer model", 190, 20, 12, false);
    for (int i = 0; i < NTOP; i++) if (KTOP[i].p >= 0) drawKnob(c, KTOP[i], u01(i), i == drag || i == hover, PD[KTOP[i].p].kind == 3);
    for (int i = 0; i < NSW; i++) drawSw(c, SW[i], hover == 100 + i);
    // Taster
    for (int i = 0; i < NBTN; i++) { const bool on = i == 0 ? ip(P_RUN) == 1 : (flash > 0 && i == 1); const double x = BTNX[i];
      col(c, 0x0d0d0e); cairo_new_path(c); cairo_arc(c, x, BTNY, BTNR, 0, 2 * PI); cairo_fill(c);
      col(c, on ? 0xd8442f : 0x3a3c41); cairo_new_path(c); cairo_arc(c, x, BTNY, BTNR - 5, 0, 2 * PI); cairo_fill(c);
      col(c, hover == 200 + i ? 0xffc247 : 0x55585e); cairo_set_line_width(c, hover == 200 + i ? 2.2 : 1.3); cairo_new_path(c); cairo_arc(c, x, BTNY, BTNR, 0, 2 * PI); cairo_stroke(c);
      col(c, 0xe4e6ea); tsw::text(c, BTNL[i], x, BTNY + BTNR + 20, 11, true, 1); }
    // Sequencer
    col(c, 0x9a9ea6); tsw::text(c, "PITCH", SEQX - 34, PITCHY + 4, 11, true, 2); tsw::text(c, "VELOCITY", SEQX - 34, VELY + 4, 11, true, 2);
    for (int i = 0; i < 8; i++) { const double x = SEQX + SEQDX * i; const bool cur = lv.step == i;
      col(c, cur ? (flash > 0 ? 0xff5a3c : 0xc23a26) : 0x3a2320); cairo_new_path(c); cairo_arc(c, x, LEDY + 6, 6, 0, 2 * PI); cairo_fill(c);
      char t[4]; std::snprintf(t, 4, "%d", i + 1); col(c, cur ? 0xffd98a : 0x8d919a); tsw::text(c, t, x + 14, LEDY + 10, 11, cur);
      drawKnob(c, knob(NTOP + i), u01(NTOP + i), drag == NTOP + i || hover == NTOP + i, true); drawKnob(c, knob(NTOP + 8 + i), u01(NTOP + 8 + i), drag == NTOP + 8 + i || hover == NTOP + 8 + i, false); }
    // Patchfeld: Buchsen, dann Kabel
    for (int j = 0; j < NJ; j++) { const double x = jx(j), y = jy(j); const Jack &k = JK[j]; const bool hot = hover == 300 + j;
      if (k.out) { col(c, 0xd9dbdf); tsw::rrect(c, x - 52, y - 31, 104, 15, 3); cairo_fill(c); col(c, 0x16171a); tsw::text(c, k.name, x, y - 20, 10.5, true, 1); }
      else { col(c, 0xd9dbdf); tsw::text(c, k.name, x, y - 20, 10.5, true, 1); }
      col(c, 0xb9bcc2); cairo_new_path(c); cairo_arc(c, x, y, JR, 0, 2 * PI); cairo_fill(c); col(c, 0x050505); cairo_new_path(c); cairo_arc(c, x, y, JR - 6, 0, 2 * PI); cairo_fill(c);
      if (hot) { col(c, 0xffc247); cairo_set_line_width(c, 2.2); cairo_new_path(c); cairo_arc(c, x, y, JR + 5, 0, 2 * PI); cairo_stroke(c); }
      if (!k.out && k.idx == dfam::I_EXT_AUDIO && ip(P_PATCH0 + k.idx) == 10) { col(c, 0x69c46f); tsw::text(c, "AUDIO IN", x + 22, y + 4, 10, true); } }
    for (int j = 0; j < NJ; j++) if (!JK[j].out) { const int k = ip(P_PATCH0 + JK[j].idx); if (k >= 1 && k <= 9) { const int o = outJack(k - 1); if (o >= 0) cable(c, jx(o), jy(o), jx(j), jy(j), CABLE[k - 1], 0.92); } }
    if (cableFrom >= 0) cable(c, jx(cableFrom), jy(cableFrom), mx, my, 0xffffff, 0.7);
    // Streifen
    col(c, 0x191b1f); cairo_rectangle(c, 0, PH, FW, TOTALH - PH); cairo_fill(c); col(c, 0x2a2d33); cairo_rectangle(c, 0, PH, FW, 1); cairo_fill(c);
    col(c, 0x6c7079); tsw::text(c, "PLUGIN VERSION " TS_VERSION, 18, PH + 24, 12, false);
    if (diag) { std::string d = diag(); col(c, 0x8d919a); tsw::text(c, d.c_str(), 1092, PH + 24, 12, false, 2); }
    { const std::string st = status(); col(c, 0xe4e6ea); tsw::text(c, st.c_str(), 18, PH + 54, 14, true); }
    { char t[200]; const double f = tempoHz(gp(P_TEMPO)); const bool host = ip(P_CLOCK) == 1;
      if (host) std::snprintf(t, sizeof t, "Clock: host tempo, 1/16 notes, step follows the song position%s", lv.playing ? "" : " (host stopped)"); else std::snprintf(t, sizeof t, "Clock: internal, %.2f steps/s = %.1f BPM at 1/16", f, f * 15);
      col(c, 0xb7bac1); tsw::text(c, t, 18, PH + 78, 12, false);
      col(c, 0x8d919a); tsw::text(c, "No schematic of the original is available: ranges follow its manual, all tone-shaping values are estimates until measured.", 18, PH + 98, 11, false); }
    // Hüllkurven-Anzeige
    { const char *nm[3] = {"VCO EG", "VCF EG", "VCA EG"}; for (int k = 0; k < 3; k++) { const double x0 = 800, y = PH + 48 + k * 20, w = 200, a = std::max(0.0, std::min(1.0, lv.eg[k] / 8));
        col(c, 0x9a9ea6); tsw::text(c, nm[k], x0 - 8, y + 10, 11, false, 2); col(c, 0x23262b); cairo_rectangle(c, x0, y, w, 12); cairo_fill(c); col(c, 0xf2a53a); cairo_rectangle(c, x0, y, w * a, 12); cairo_fill(c); } }
    auto box = [&](int n, const char *name, const char *val) { const double y = BY0 + BDY * n; col(c, hover == 400 + n ? 0x2f333a : 0x23262b); tsw::rrect(c, BX, y, BW, BH, 4); cairo_fill(c);
      col(c, 0x9a9ea6); tsw::text(c, name, BX + 8, y + 15, 11, true); col(c, 0xffb347); tsw::text(c, val, BX + BW - 8, y + 15, 12, true, 2); };
    box(0, "CLOCK", ip(P_CLOCK) ? "host 1/16" : "internal"); { const int k = ip(P_PATCH0 + dfam::I_EXT_AUDIO); box(1, "EXT AUDIO", k == 0 ? "noise (normalled)" : k == 10 ? "audio input" : N_SRC[k]); }
    box(2, "QUALITY", ip(P_QUAL) ? "4x" : "2x");
    { char vo[32]; std::snprintf(vo, 32, "%+.1f dB", gp(P_OUT)); tsw::smallKnobV(c, OUTX, OUTY, u01(NK - 1), "OUTPUT", vo, drag == NK - 1 || hover == NK - 1, false); }
    cairo_restore(c);
  }
  // ---- Treffer: 0 … NK−1 Regler, 100+ Schalter, 200+ Taster, 300+ Buchsen, 400+ Kästen ----
  int hit(double px, double py) const { const double s = scale(), x = px / s, y = py / s;
    for (int i = 0; i < NK; i++) { const Knob k = knob(i); if (k.p < 0) continue; const double rr = k.r + 8; if ((x - k.x) * (x - k.x) + (y - k.y) * (y - k.y) <= rr * rr) return i; }
    for (int i = 0; i < NSW; i++) { const double h = SW[i].n == 3 ? 62 : 44; if (x >= SW[i].x - 16 && x <= SW[i].x + 62 && y >= SW[i].y - h / 2 - 6 && y <= SW[i].y + h / 2 + 6) return 100 + i; }
    for (int i = 0; i < NBTN; i++) if (std::hypot(x - BTNX[i], y - BTNY) <= BTNR + 3) return 200 + i;
    for (int j = 0; j < NJ; j++) if (std::hypot(x - jx(j), y - jy(j)) <= JR + 9) return 300 + j;
    for (int n = 0; n < 3; n++) if (x >= BX && x <= BX + BW && y >= BY0 + BDY * n && y <= BY0 + BDY * n + BH) return 400 + n;
    return -1; }
  void clickSw(int i, double py) { const Sw &w = SW[i]; const int v = ip(w.p); int pos = 0; for (int k = 0; k < w.n; k++) if (w.val[k] == v) pos = k;
    if (w.n == 2) pos = 1 - pos; else { const double y = py / scale(); pos = y < w.y - 10 ? std::max(0, pos - 1) : y > w.y + 10 ? std::min(2, pos + 1) : 1; }
    setP(w.p, w.val[pos]); }
  // Kabel ablegen: von Buchse a (Start) auf Buchse b
  void drop(int a, int b) { if (a < 0 || b < 0 || a == b) return; const Jack &ja = JK[a], &jb = JK[b]; if (ja.out == jb.out) return;
    const Jack &o = ja.out ? ja : jb, &in = ja.out ? jb : ja; setP(P_PATCH0 + in.idx, o.idx + 1); }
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
        const int h = hit(x, y);
        if (button == 4 || button == 5) { if (h >= 0 && h < NK) { setKnob(h, u01(h) + (button == 4 ? 1 : -1) * wheelStep(h)); return true; } return false; }
        if (button != 1 || h < 0) return false;
        if (h < NK) { if (h == lastClickId && now - lastClick < 0.35) setKnob(h, knobDefault(h)); else { drag = h; dragY0 = y; dragV0 = u01(h); if (gesture) gesture(knob(h).p, true); } lastClick = now; lastClickId = h; return true; }
        if (h < 200) { clickSw(h - 100, y); return true; }
        if (h < 300) { if (h == 200) setP(P_RUN, ip(P_RUN) ? 0 : 1); else if (action) action(h == 201 ? dfam::B_TRIGGER : dfam::B_ADVANCE); return true; }
        if (h < 400) { const int j = h - 300; mx = x / scale(); my = y / scale();
          if (!JK[j].out) { const int k = ip(P_PATCH0 + JK[j].idx); if (k >= 1 && k <= 9) { setP(P_PATCH0 + JK[j].idx, 0); cableFrom = outJack(k - 1); pickIn = j; return true; } }   // belegter Eingang: Kabel aufnehmen
          cableFrom = j; pickIn = -1; return true; }
        switch (h) { case 400: setP(P_CLOCK, ip(P_CLOCK) ? 0 : 1); return true;
          case 401: { const int k = ip(P_PATCH0 + dfam::I_EXT_AUDIO); setP(P_PATCH0 + dfam::I_EXT_AUDIO, k == 10 ? 0 : 10); return true; }   // Rauschen ↔ Audioeingang (ein Kabel wird dabei gezogen)
          case 402: setP(P_QUAL, ip(P_QUAL) ? 0 : 1); return true; default: return false; } }
      case 1: {
        if (drag >= 0) { setKnob(drag, dragV0 + (dragY0 - y) / (220 * scale())); return true; }
        if (cableFrom >= 0) { mx = x / scale(); my = y / scale(); hover = hit(x, y); return true; }
        const int h = hit(x, y); const bool changed = h != hover; hover = h; return changed; }
      case 2: if (button != 1) return false;
        if (drag >= 0) { if (gesture) gesture(knob(drag).p, false); drag = -1; return true; }
        if (cableFrom >= 0) { const int h = hit(x, y); if (h >= 300 && h < 300 + NJ && h - 300 != pickIn) drop(cableFrom, h - 300); cableFrom = -1; pickIn = -1; return true; }   // auf demselben Eingang losgelassen: Kabel bleibt gezogen
        return false;
      case 3: { const bool changed = hover >= 0; hover = -1; return changed; }
      default: return false; } }
  std::string lastSig;
  std::string signature() { if (live) live(lv); if (lv.trig != lastTrig) { lastTrig = lv.trig; flash = 3; } else if (flash > 0) flash--;
    char b[1400]; int n = 0; for (int i = 0; i < P_COUNT; i++) sapp(b, sizeof b, n, "%.4g|", getP(i));
    sapp(b, sizeof b, n, "%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%d", drag, hover, W, lv.step, lv.run ? 1 : 0, flash, cableFrom, mx, my, lv.eg[0] * 12, lv.eg[1] * 12, lv.eg[2] * 12, lv.playing ? 1 : 0);
    std::string s(b, n); if (diag) s += diag(); return s; }
#ifndef TS_OWNVIEW
  void gone() { if (xs) { cairo_surface_destroy(xs); xs = nullptr; } win = 0; }
  void pump() { if (!dpy) return; bool redraw = false; while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); if (win && ev.type == DestroyNotify && ev.xdestroywindow.window == win) { gone(); continue; } if (win && ev.xany.window == win && handle(ev)) redraw = true; }
    if (!win) return; std::string sig = signature(); if (redraw || sig != lastSig) { lastSig = sig; draw(); } }
#endif
};
} // namespace mdgui
