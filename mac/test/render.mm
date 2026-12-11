// Prüfbild der Mac-Oberfläche: zeichnet die Frontplatte über cairo_cg.hpp in ein Bitmap (wie die NSView) und speichert ein PNG.
// Bauen: clang++ -std=c++17 -fobjc-arc -DTS_GUI_HDR='"gui.hpp"' -DTS_NS=aorgui -DTS_FW=FW ... (siehe mac/test/run.sh)
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include "yamaha_core.hpp"   // Rechenkerne (die Oberflächen nutzen Röhrenliste und Konstanten)
#include TS_GUI_HDR
using namespace TS_NS;
// Anzeigen setzen: Laney/AmpFett haben fünf, Yamaha eine, der Wien EQ keine
template <class G> static auto setM(G &g, double v, int) -> decltype(g.meter[0], void()) { for (auto &m : g.meter) m = v; }
template <class G> static auto setM(G &g, double v, long) -> decltype(g.meter = v, void()) { g.meter = v; }
template <class G> static void setM(G &, double, ...) {}   // ohne Anzeige (Wien EQ)
// AmpFett 76: Gain Reduction beider Stufen, VU-Nadel und Verlauf
template <class G> static auto setGR(G &g, double v, int) -> decltype(g.gr2, void()) { g.meterOn = true; g.gr = 4 + 8 * v; g.gr2 = 2 + 5 * v; g.needle = -g.gr; g.hist.push_back(g.gr); g.hist2.push_back(g.gr2); }
template <class G> static void setGR(G &, double, ...) {}
// Etlusch: Lampe und Fotowiderstände wie bei laufendem LFO (Glühen im Fenster, Kerben im Frequenzgang)
template <class G> static auto setLamp(G &g, int) -> decltype(g.lv.ldr[0], g.lv.light, void()) { g.lv.light = 0.12; g.lv.running = true; for (int k = 0; k < 8; k++) g.lv.ldr[k] = 2500 * (1 + 0.05 * k); }
template <class G> static void setLamp(G &, ...) {}
int main(int argc, char **argv) {
  const char *out = argc > 1 ? argv[1] : "render.png"; double vals[64]; for (double &v : vals) v = 5;
  for (int i = 2; i < argc; i++) { int id; double v; if (std::sscanf(argv[i], "%d=%lf", &id, &v) == 2 && id >= 0 && id < 64) vals[id] = v; }
  Gui g; g.getP = [&](int i) { return vals[i]; }; g.setP = [&](int i, double v) { vals[i] = v; std::printf("setP %d = %g\n", i, v); };
  g.diag = []() { return std::string("CPU 3 % of one core · mac render test"); };
#ifndef TS_NO_CURVES   // Oberflächen ohne Frequenzgang (AmpFett 76)
  g.computeCurves = [](std::vector<double> &cur, std::vector<double> &ref) { cur.assign(NF, 0); ref.assign(NF, 0); for (int i = 0; i < NF; i++) { double f = freqAt(i); cur[i] = 6 * std::sin(std::log(f) * 1.3); ref[i] = 3 * std::cos(std::log(f)); } };
#endif
  int W = 1200, H = (int)std::lround(W * TOTALH / TS_FW); g.W = W; g.H = H; g.loadImg();
  setLamp(g, 0);
  // Maus: Doppelklick auf einen Knopf setzt ihn auf Mitte, Mausrad dreht (Prüfung der Ereignisse)
  g.onMouse(1, W * 0.5, 40, 0, 0);
  int sc = 2; CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
  CGContextRef cg = CGBitmapContextCreate(nullptr, W * sc, H * sc, 8, 0, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
  CGContextTranslateCTM(cg, 0, H * sc); CGContextScaleCTM(cg, sc, -sc);   // wie eine gespiegelte NSView auf einem Retina-Bildschirm
  auto t0 = std::chrono::steady_clock::now(); g.drawCG(cg, W, H); double first = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  // Zeichenzeit je Bild (Hauptfaden): erstes Bild (Vorzeichnen) und danach je Bild bei wechselnden Anzeigen (wie bei laufender Wiedergabe, 30/s)
  { const int N = 60; auto t1 = std::chrono::steady_clock::now(); for (int k = 0; k < N; k++) { setM(g, 0.5 + 0.5 * std::sin(k * 0.3), 0); setGR(g, 0.5 + 0.5 * std::sin(k * 0.3), 0); g.drawCG(cg, W, H); }
    double per = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count() / N;
    std::printf("RESULT kind=draw file=%s width=%d scale=%d first_ms=%.1f frame_ms=%.2f cpu_at_30fps=%.1f%%\n", out, W, sc, first * 1000, per * 1000, per * 30 * 100); }
  // danach das Prüfbild noch einmal sauber (gleiche Anzeigen wie bisher)
  setM(g, 0, 0); setGR(g, 0.5, 0); CGContextClearRect(cg, CGRectMake(0, 0, W, H)); g.drawCG(cg, W, H);
  CGImageRef im = CGBitmapContextCreateImage(cg);
  CFURLRef url = CFURLCreateFromFileSystemRepresentation(nullptr, (const UInt8 *)out, std::strlen(out), false);
  CGImageDestinationRef d = CGImageDestinationCreateWithURL(url, CFSTR("public.png"), 1, nullptr); CGImageDestinationAddImage(d, im, nullptr);
  bool ok = CGImageDestinationFinalize(d); std::printf("%s %dx%d %s\n", out, W * sc, H * sc, ok ? "ok" : "FEHLER");
  CFRelease(d); CFRelease(url); CGImageRelease(im); CGContextRelease(cg); CGColorSpaceRelease(cs); return ok ? 0 : 1;
}
