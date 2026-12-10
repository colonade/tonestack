// erzeugt von engine/tools/svt3_panel.py: Lage der Bedienelemente auf svt3panel.jpg (Bildpunkte)
static const int SV3W = 1760, SV3H = 280;
static const double SV3KNOB[7][3] = {{252, 162, 30}, {462, 162, 30}, {574, 162, 30}, {686, 162, 30}, {798, 162, 30}, {910, 162, 30}, {1022, 162, 30}};   // GAIN, BASS, MIDRANGE, FREQUENCY, TREBLE, MASTER, TUBE GAIN
static const double SV3FPOS[5] = {-60, -30, 0, 30, 60};   // FREQUENCY: Winkel der Stellungen (Grad)
static const double SV3JACK[3] = {62, 160, 22};
static const double SV3BTN[5][4] = {{140, 128, 34, 22}, {140, 196, 34, 22}, {350, 128, 34, 22}, {350, 196, 34, 22}, {1130, 162, 34, 22}};   // BRIGHT, -15 dB, ULTRA HI, ULTRA LO, GRAPHIC EQ (Mitte x, y, Breite, Höhe)
static const double SV3SLX[10] = {1196, 1250, 1304, 1358, 1412, 1466, 1520, 1574, 1628, 1692};   // Schieber 33 Hz … 9 kHz, LEVEL
static const double SV3SLT = 92, SV3SLB = 232;   // Weg des Schiebers: oben (+), unten (−)
static const double SV3LED[3] = {252, 222, 5};   // PEAK-LED: Mitte x, y, Radius der Linse
