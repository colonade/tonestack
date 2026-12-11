// erzeugt von engine/tools/etlusch_panel.py: Lage der Bedienelemente auf etluschpanel.jpg (Bildpunkte)
static const int ETW = 1600, ETH = 240;
static const double ETKNOB[7][3] = {{520, 132, 30}, {680, 132, 30}, {840, 132, 30}, {1000, 132, 30}, {1300, 128, 20}, {1410, 128, 20}, {1520, 128, 20}};   // PHASING, OSC. PERIOD, FEEDBACK, MODULATION, RESO, LOWLIM, RANGE (Mitte x, y, Radius)
static const double ETLAMP[3] = {350, 124, 62};   // Lampenfenster (Mitte x, y, Radius)
static const double ETSW[2] = {1120, 128};   // Kippschalter LFO/MANUAL
static const double ETRESO[3] = {10, 470, 128.571};   // RESO-Trimmer: unten, oben (kΩ, logarithmisch), Schwelle der Selbstoszillation bei FEEDBACK 10
