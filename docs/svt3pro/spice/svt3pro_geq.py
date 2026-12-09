# SVT-3PRO Grafik-EQ (07S534 Rev. B, Blatt 3) in ngspice mit idealen Operationsverstärkern; Hub je Band und LEVEL gegen 07-534-03.
import subprocess, re
B=[("33",1e-6,47e-9,220e3,2.2e3),("80",.22e-6,22e-9,180e3,4.7e3),("150",.1e-6,15e-9,180e3,4.7e3),("300",47e-9,6.8e-9,180e3,4.7e3),
   ("600",47e-9,2.2e-9,180e3,4.7e3),("900",33e-9,1e-9,220e3,4.7e3),("2k",6.8e-9,470e-12,330e3,4.7e3),("5k",2.2e-9,330e-12,270e3,4.7e3),("9k",1.5e-9,330e-12,220e3,3.3e3)]
def oa(name,p,m,o): return f"E{name} {o} 0 {p} {m} 1e6\n"
def net(sl, lev):
    # sl[i], lev: 0..1 (1 = ganz oben, Richtung UP)
    x="VIN d 0 DC 0 AC 1\nR64 d n0 22k\nC26 n0 n1 0.1u\nC27 n1 a2p 0.1u\nR66 a2p 0 150k\nR65 n1 a2o 33k\n"+oa("2A","a2p","a2o","a2o")
    x+="R67 a2o tp10 15k\nC28 tp10 0 470p\nR97 o3c m3c 15k\nC65 o3c m3c 100p\n"+oa("3C","tp10","m3c","o3c")
    for i,(n,cs,cg,rg,rs) in enumerate(B):
        f=min(max(sl[i],1e-4),1-1e-4)   # Anteil vom oberen Ende (TP10) zum Schleifer: UP = Richtung m3c
        x+=f"RPa{i} tp10 w{i} {100e3*f}\nRPb{i} w{i} m3c {100e3*(1-f)}\nCS{i} w{i} a{i} {cs}\nCG{i} a{i} gp{i} {cg}\nRG{i} gp{i} 0 {rg}\nRS{i} a{i} go{i} {rs}\n"+oa(f"G{i}",f"gp{i}",f"go{i}",f"go{i}")
    f=min(max(lev,1e-4),1-1e-4)
    x+="R98 o3c p3b 3.3k\nR99 p3b 0 10k\nR101 o3b m3b 10k\nC67 o3b m3b 330p\nR100 m3b m100 3.3k\nC66 m100 j13 10u\n"+oa("3B","p3b","m3b","o3b")
    # P16: Schleifer an Masse; UP-Ende = J7-13. Schieber oben: Widerstand J13-Schleifer klein
    x+=f"RL13 j13 0 {100e3*(1-f)}\nRL14 j14 0 {100e3*f}\n"
    x+="R102 o3b c68 2.2k\nC68 c68 n2 10u\nR103 n2 j14 1k\nC69 n2 tp11 10u\nR105 tp11 e 68k\nRE e 0 1m\n"
    return x
def db(sl,lev,f,out="tp11"):
    cir="* geq\n"+net(sl,lev)+f".control\nac lin 1 {f} {f}\nlet dd=vdb({out})\necho DB $&dd\n.endc\n.end\n"
    r=subprocess.run(["ngspice","-b"],input=cir,capture_output=True,text=True)
    return float(re.findall(r"^DB ([-+0-9.eE]+)",r.stdout,re.M)[0])
mid=[0.5]*9
ref=lambda f: db(mid,0.5,f)
fs=[33,80,150,300,600,900,2000,5000,9000]; soll=[15,8,8,8,8,8,8,9,10]
for i,f in enumerate(fs):
    up=list(mid); up[i]=1; dn=list(mid); dn[i]=0; r=ref(f)
    print(f, "auf", round(db(up,0.5,f)-r,1), "ab", round(db(dn,0.5,f)-r,1), "Soll +-",soll[i])
print("LEVEL 1k auf", round(db(mid,1,1000)-ref(1000),1),"ab",round(db(mid,0,1000)-ref(1000),1),"Soll +-10")
print("Mitte, Gesamtverstaerkung D->TP11 bei 1k:", round(ref(1000),1),"dB, Soll 0 +- 2 dB (gegen EQ aus)")
