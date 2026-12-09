# SVT-3PRO Vorstufe (07S534 Rev. B, Blatt 1) als ngspice-Netz: Arbeitspunkt und Frequenzgänge (Gegenrechnung der Abschrift docs/svt3pro/SCHALTPLAN.md)
import subprocess, sys, math, re
def logpot(x):  # 15 % bei 50 %: Anteil ab CCW-Ende; zwei Geraden (übliche Näherung einer 15-%-Kennlinie)
    return 0.15*x/0.5 if x <= 0.5 else 0.15 + 0.85*(x-0.5)/0.5
def pot(name, top, wip, bot, R, frac):  # frac = Anteil zwischen bot und wip
    f = min(max(frac, 1e-4), 1-1e-4)
    return f"R{name}a {top} {wip} {R*(1-f)}\nR{name}b {wip} {bot} {R*f}\n"
def net(s):
    g = lambda k, d: s.get(k, d)
    x = ""
    x += "VIN in 0 DC 0 AC 1\nR3 in g1 68k\nR6 g1 0 3.3meg\n"
    if g('pad', 0): x += "R7 g1 0 15k\n"
    x += "VB C 0 DC 300\n"
    # V1A
    x += "XV1A p1a g1 k1a T12AX7\nR11 k1a 0 1.5k\nR9 C p1a 100k\nC2 p1a tp4 0.1u\nR10 tp4 pk1 1meg\nR8 pk1 0 68k\nR75 tp4 gt 220k\n"
    x += pot('P1', 'gt', 'gw', '0', 50e3, logpot(g('gain', 1.0)))
    x += "R12 gw g1b 22k\nXV1B p1b g1b k1b T12AX7\n"
    x += "R14 k1b 0 4.7k\nC4 k1b kb 0.1u\nR15 kb 0 100k\nR13 C p1b 475k\nC3 p1b n1 0.1u\nR17 n1 pk2 1meg\nR16 pk2 0 68k\nC5 n1 b5 220p\nR18 b5 b6 47k\nR19 b6 0 3.3meg\n"
    if g('bright', 0): x += "RSB1 kb 0 1m\nRSB2 b6 0 1m\n"
    x += "R21 n1 u1 220k\nC6 n1 u2 470p\nR20 u2 0 3.3meg\nR23 u1 r23 220k\nR24 u1 u3 220k\nC8 u1 c8b 4.7n\nR26 c8b 0 3.3meg\n"
    if g('ulo', 0): x += "RS1 u3 u2 1m\nRS2 c8b 0 1m\n"
    else: x += "RS1 u1 u3 1m\nRS2 r23 0 1m\n"
    x += "R25 u3 u4 220k\nC79 u4 0 100p\nR27 u4 0 220k\nC9 u4 g2a 0.1u\nR28 g2a k2t 220k\n"
    x += "XV2A p2a g2a k2a T12AX7\nR29 k2a k2t 1.5k\nR30 k2t 0 4.7k\nC12 k2a h1 15n\nR32 h1 h 1.5k\nR33 h 0 100k\n"
    if g('uhi', 0): x += "RSH h 0 1m\n"
    x += "R31 C p2a 100k\nC10 p2a t 0.1u\nR35 t pk3 1meg\nR34 pk3 0 68k\n"
    # Klangregelung
    x += "R36 t b1 220k\nC13 b1 bw 1n\nC14 b2 bw 10n\nR37 b2 0 22k\n" + pot('P2', 'b1', 'bw', 'b2', 1e6, logpot(g('bass', 0.5)))
    x += "R38 bw w 120k\nC11 t tr 470p\nC15 tr w 15p\nC16 w tl 100p\nC17 tl 0 4.7n\n" + pot('P4', 'tr', 'w', 'tl', 1e6, logpot(g('treb', 0.5)))
    x += "C18 w g2b 0.1u\nR39 g2b k2b 220k\n"
    x += "XV2B p2b g2b k2 T12AX7\nR41 k2 k2b 330\nR42 k2b 0 10k\nR40 C p2b 221k\nC19 p2b g3a 22n\nR43 g3a 0 1meg\n"
    x += "XV3A p3a g3a k3a T12AX7\nR45 k3a 0 3.3k\nR44 C p3a 475k\nXV3B C p3a tp8 T12AX7\n"
    x += "R46 tp8 k2 100k\nR50 tp8 o 100k\nR51 o 0 22k\nC22 tp8 c22 22n\nR54 c22 pk4 470k\nR55 pk4 0 68k\nC21 k2 o 1n\n"
    # MIDRANGE
    x += "C20 k2 m20 0.68u\nR47 m20 mcw 2.7k\n" + pot('P3', 'mcw', 'mw', 'm', 50e3, g('mid', 0.5))
    x += "R48 m 0 220k\nR49 m m49 1k\nC23 m49 o 0.68u\n"
    rw = g('l1r', 1.9)  # Wicklungswiderstand: Ohm je Windungsanteil sqrt(L/1 H); 1,9 · sqrt(0,8) = 1,7 Ohm gesamt, gemessen an einer Original-Ampeg-Spule (Nachbauer-Bericht)
    # L1 als drei gekoppelte Abschnitte 4-3, 3-2, 2-1; Windungszahl ~ sqrt(L): 100/300/800 mH ab Anschluss 4; Kopplung 0,999 geschätzt (Ferritringkern)
    n3, n2, n1 = math.sqrt(0.1), math.sqrt(0.3), math.sqrt(0.8)
    secs = [("4", "3", n3), ("3", "2", n2-n3), ("2", "1", n1-n2)]
    for i, (a, b, n) in enumerate(secs):
        x += f"LS{i} L{a} R{i} {n*n}\nRW{i} R{i} L{b} {rw*n}\n"
    k = g('l1k', 0.999)
    x += f"K01 LS0 LS1 {k}\nK02 LS0 LS2 {k}\nK12 LS1 LS2 {k}\n"
    x += "RL4 mw L4 1m\n"
    fr = g('freq', 2)  # 0..4 = 220/450/800/1.6k/3k
    caps = {4: ("L3", "33n"), 3: ("L2", "33n"), 2: ("L2", "150n"), 1: ("L1", "220n"), 0: ("L1", None)}
    tap, c = caps[fr]
    x += f"C3X {tap} sw {c}\nRSW sw 0 1m\n" if c else f"RSW {tap} 0 1m\n"
    for i, (t, cc) in caps.items():
        if i != fr and cc: x += f"CO{i} {t} so{i} {cc}\nRO{i} so{i} 0 470k\n"
    x += "R78 L1 0 470k\n"
    x += "C24 o tp9 0.22u\nR52 tp9 0 1meg\n"
    return x
HEAD = """.subckt T12AX7 P G K
* Koren 12AX7 (mu 100, ex 1.4, kg1 1060, kp 600, kvb 300), Gitterstrom ueber Diode hinter 2 kOhm
Bp P K I = {pwr(max(V(P,K),0)/600*ln(1+exp(600*(1/100+V(G,K)/sqrt(300+V(P,K)*V(P,K))))),1.4)/1060*(1+sgn(V(P,K)))}
Rgk G gx 2k
Dg gx K DG
.model DG D(IS=1n N=1.5)
Cgk G K 2.3p
Cga G P 2.4p
Cak P K 0.9p
.ends
"""
def run(s, freqs, out="tp9"):
    cir = "* svt3pro pre\n" + HEAD + net(s) + ".options savecurrents\n.control\nop\nprint v(p1a) v(p1b) v(p2a) v(p2b) v(p3a) v(tp8) v(k1b) v(k2) v(k2a)\n"
    cir += "ac list " + " ".join(["1"] ) + "\n"
    cir += ".endc\n.end\n"
    # AC einzeln je Frequenz
    cir = cir.replace("ac list 1\n", "".join(f"ac lin 1 {f} {f}\nlet dd=vdb({out})\necho DB $&dd\n" for f in freqs))
    r = subprocess.run(["ngspice", "-b"], input=cir, capture_output=True, text=True)
    txt = r.stdout
    dbs = [float(m) for m in re.findall(r"^DB ([-+0-9.eE]+)", txt, re.M)]
    ops = dict((k, float(v)) for k, v in re.findall(r"(v\([a-z0-9]+\))\s*=\s*([-+0-9.eE]+)", txt))
    return ops, dbs, txt
if __name__ == "__main__":
    ops, dbs, txt = run({}, [1000])
    print(ops); print(dbs)
    if not dbs: print(txt[-3000:])
