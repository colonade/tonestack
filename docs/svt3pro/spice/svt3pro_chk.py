# Prüft die abgeschriebene SVT-3PRO-Vorstufe (ngspice, Koren-12AX7) gegen die Werks-Sollwerte 07-534-03. Aufruf: python3 svt3pro_chk.py
import svt3pro_pre as pre
def d(s, f, ref=None):
    return pre.run(s, [f])[1][0] - (pre.run(ref if ref is not None else {}, [f])[1][0])
print("BASS 50 Hz  10:", round(d({'bass':1},50),1), " 0:", round(d({'bass':0},50),1), " Soll +-12")
print("TREBLE 5k   10:", round(d({'treb':1},5000),1), " 0:", round(d({'treb':0},5000),1), " Soll +14/-19")
for i,f in enumerate([220,450,800,1600,3000]):
    print("MID", f, " 10:", round(d({'mid':1,'freq':i},f,{'freq':i}),1), " 0:", round(d({'mid':0,'freq':i},f,{'freq':i}),1), " Soll +-15")
print("BRIGHT 2k:", round(d({'bright':1},2000),1), " Soll +6")
print("ULTRA HI 5k:", round(d({'uhi':1},5000),1), " Soll +6")
print("ULTRA LO 50/560/5k:", [round(d({'ulo':1},f),1) for f in (50,560,5000)], " Soll +2.5/-12/+1.5")
