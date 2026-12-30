#!/bin/bash
# Prüfbilder der Mac-Oberflächen (Laney, Lametta B100-II, AmpFett B-15NF, GK 800RB, Lametta G100, Lametta B100-III, AmpFett SVT-CL, Wien EQ, AmpFett 76, Loldano, Kaiserin Reverb, Blech 140, Wisent Echoreck, Viereck 34, Cultec EQ-1A, AmpFett SVT-3PRO, FakeEi MFC42, Etlusch, Mothers Drummer) nach mac/test/out/*.png
set -euo pipefail
cd "$(dirname "$0")/../.."; E=engine; O=mac/test/out; mkdir -p "$O"
FL=(-std=c++17 -O3 -arch arm64 -arch x86_64 -fobjc-arc -I$E/clap -I$E/src -I$E/gen -I$E/third_party -framework Foundation -framework CoreGraphics -framework CoreText -framework ImageIO -framework Cocoa)
clang++ "${FL[@]}" -DTS_GUI_HDR='"gui.hpp"' -DTS_NS=aorgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_laney
clang++ "${FL[@]}" -DTS_GUI_HDR='"ygui.hpp"' -DTS_NS=ygui -DTS_FW=YFW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_yamaha
clang++ "${FL[@]}" -DTS_GUI_HDR='"b15gui.hpp"' -DTS_NS=bgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_b15nf
clang++ "${FL[@]}" -DTS_GUI_HDR='"gkgui.hpp"' -DTS_NS=gkgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_gk
clang++ "${FL[@]}" -DTS_GUI_HDR='"g100gui.hpp"' -DTS_NS=g100gui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_g100
clang++ "${FL[@]}" -DTS_GUI_HDR='"b3gui.hpp"' -DTS_NS=b3gui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_b3
clang++ "${FL[@]}" -DTS_GUI_HDR='"svtgui.hpp"' -DTS_NS=sgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_svt
clang++ "${FL[@]}" -DTS_GUI_HDR='"weqgui.hpp"' -DTS_NS=weqgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_weq
clang++ "${FL[@]}" -DTS_GUI_HDR='"u76gui.hpp"' -DTS_NS=u76gui -DTS_FW=FW -DTS_NO_CURVES mac/test/render.mm $E/clap/macview.mm -o /tmp/render_u76
clang++ "${FL[@]}" -DTS_GUI_HDR='"slogui.hpp"' -DTS_NS=lgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_slo
clang++ "${FL[@]}" -DTS_GUI_HDR='"kaigui.hpp"' -DTS_NS=kaigui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_kai
clang++ "${FL[@]}" -DTS_GUI_HDR='"blechgui.hpp"' -DTS_NS=blechgui -DTS_FW=FW -DTS_NO_CURVES mac/test/render.mm $E/clap/macview.mm -o /tmp/render_blech
clang++ "${FL[@]}" -DTS_GUI_HDR='"wisentgui.hpp"' -DTS_NS=wisentgui -DTS_FW=FW -DTS_NO_CURVES mac/test/render.mm $E/clap/macview.mm -o /tmp/render_wisent
clang++ "${FL[@]}" -DTS_GUI_HDR='"viereckgui.hpp"' -DTS_NS=vrgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_viereck
clang++ "${FL[@]}" -DTS_GUI_HDR='"cultecgui.hpp"' -DTS_NS=ctgui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_cultec
clang++ "${FL[@]}" -DTS_GUI_HDR='"svt3gui.hpp"' -DTS_NS=s3gui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_svt3
clang++ "${FL[@]}" -DTS_GUI_HDR='"fakeeigui.hpp"' -DTS_NS=fegui -DTS_FW=FW mac/test/render.mm $E/clap/macview.mm -o /tmp/render_fakeei
clang++ "${FL[@]}" -DTS_GUI_HDR='"etluschgui.hpp"' -DTS_NS=etgui -DTS_FW=FW -DTS_NO_CURVES mac/test/render.mm $E/clap/macview.mm -o /tmp/render_etlusch
clang++ "${FL[@]}" -DTS_GUI_HDR='"mothersgui.hpp"' -DTS_NS=mdgui -DTS_FW=FW -DTS_NO_CURVES mac/test/render.mm $E/clap/macview.mm -o /tmp/render_mothers
/tmp/render_laney "$O/laney.png" 0=0 1=0 2=2 3=2 4=2 9=1 10=1 11=1 12=1 13=1 14=0 15=0 16=1 17=100 18=1 20=3 21=3 22=3 23=0 24=1 25=0 28=4 29=5
/tmp/render_yamaha "$O/b100ii.png" 0=0 5=0 6=2 7=-1 8=0 9=1 10=0 11=1 12=100 13=1 14=0
/tmp/render_b15nf "$O/b15nf.png" 0=1 1=7 2=3.5 3=6 4=5 5=5 6=5 7=0 8=1 9=1 10=100 11=1 12=0
/tmp/render_gk "$O/gk.png" 0=0 1=5 2=0 3=1 4=0 5=6 6=5 7=4 8=7 9=5 10=1 11=0 12=5 13=5 14=5 15=1 16=1 17=100 18=1 19=0 20=0
/tmp/render_g100 "$O/g100.png" 0=6 1=7 2=4 3=5 4=1 5=0 6=1 7=6 8=4 9=5 10=5 11=5 12=0 13=1 14=2 15=5 16=5 17=0 18=1 19=100 20=1 21=0 22=0 23=4 24=5
/tmp/render_b3 "$O/b3.png" 0=7 1=2 2=-1 3=3 4=4 5=6 6=3 7=1 8=1 9=-2 10=5 11=7 12=0 13=0 14=1 15=100 16=0 17=0 18=0
/tmp/render_svt "$O/svt.png" 0=7 1=6 2=3 3=1 4=6.5 5=4 6=1 7=0 8=0 9=1 10=0 11=1 12=100 13=0 14=0 15=0
/tmp/render_weq "$O/weq.png" 0=3 1=2 2=-2 3=4 4=3 5=1.5 6=8 7=6 8=-3 9=5 10=8 11=2 12=1 13=1 14=1 15=0
/tmp/render_u76 "$O/u76.png" 0=6 1=5 2=4 3=4 4=1 5=8 6=0 7=3 8=1 9=150 10=1 11=6 12=4 13=4 14=5 15=300 16=0 17=0 18=0
/tmp/render_slo "$O/slo.png" 0=4 1=7 2=6 3=4 4=6 5=3 6=4 7=6 8=1 9=1 10=0 11=100 12=1 13=0 14=0
/tmp/render_kai "$O/kaiserin.png" 0=1 1=6 2=7 3=5 4=4 5=6 6=3 7=5 8=0
/tmp/render_blech "$O/blech.png" 0=2.6 1=2 2=35 3=20 4=0
/tmp/render_wisent "$O/wisent.png" 0=3 1=6 2=8 3=5 4=6 5=1 6=0 7=1 8=0 9=0 10=0 11=1 12=0 13=0 14=200 15=0 16=0 17=8.7 18=1 19=3 20=74.4 21=148.8 22=300 23=500 24=1
/tmp/render_viereck "$O/viereck.png" 0=2 1=5 2=0.2 3=1 4=1 5=0 6=847.13 7=-10 8=0
/tmp/render_cultec "$O/cultec.png" 0=6 1=3 2=1 3=7 4=4 5=4 6=2 7=2 8=1 9=18 10=2 11=0
/tmp/render_svt3 "$O/svt3pro.png" 0=7 1=6 2=3 3=1 4=6.5 5=4 6=6 7=1 8=0 9=1 10=0 11=1 12=7 13=6 14=5 15=4 16=3 17=5 18=6 19=7 20=6 21=5 22=0 23=100 24=0 25=0 26=0 27=0
/tmp/render_fakeei "$O/fakeei.png" 0=100 1=90 2=110 3=40 4=2 5=0 6=80 7=70 8=127 9=1 10=2 11=1 12=0 13=1 14=2 15=1 16=1 17=0 18=100 19=70 20=64 21=20 22=50 23=64 24=50 25=0 26=1 27=128 28=3 29=0 30=1 31=50 32=80 33=1 34=80 35=8 36=10 37=6 38=4 39=6 40=2 41=16 42=0
/tmp/render_etlusch "$O/etlusch.png" 0=8 1=3 2=6 3=5 4=0 5=82 6=6.2 7=470 8=3 9=0 10=4 11=-2 12=1
/tmp/render_mothers "$O/mothers.png" 2=1 4=0 9=0 15=0 20=1 23=1 24=-2 25=1 26=0 27=3 28=-1 29=2 30=0 31=4 32=5 33=3 34=4 35=2 36=5 37=1 38=4 39=3 40=0 41=0 42=0 43=0 44=0 45=0 46=0 47=0 48=6 49=9 50=0 51=0 52=0 53=0 54=0 55=0 56=0 57=0
# Zeichenzeit unter Rosetta (x86_64-Teil derselben Programme), Bilder nur zum Vergleich
if arch -x86_64 /usr/bin/true 2>/dev/null; then
  arch -x86_64 /tmp/render_laney /tmp/rosetta_laney.png 0=0 1=0 2=2 3=2 4=2 9=1 10=1 11=1 12=1 13=1 14=0 15=0 16=1 17=100 18=1 20=3 21=3 22=3 23=0 24=1 25=0 28=4 29=5 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_yamaha /tmp/rosetta_yamaha.png 0=0 5=0 6=2 7=-1 8=0 9=1 10=0 11=1 12=100 13=1 14=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_b15nf /tmp/rosetta_b15nf.png 0=1 1=7 2=3.5 3=6 4=5 5=5 6=5 7=0 8=1 9=1 10=100 11=1 12=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_gk /tmp/rosetta_gk.png 0=0 1=5 2=0 3=1 4=0 5=6 6=5 7=4 8=7 9=5 10=1 11=0 12=5 13=5 14=5 15=1 16=1 17=100 18=1 19=0 20=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_g100 /tmp/rosetta_g100.png 0=6 1=7 2=4 3=5 4=1 5=0 6=1 7=6 8=4 9=5 10=5 11=5 12=0 13=1 14=2 15=5 16=5 17=0 18=1 19=100 20=1 21=0 22=0 23=4 24=5 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_b3 /tmp/rosetta_b3.png 0=7 1=2 2=-1 3=3 4=4 5=6 6=3 7=1 8=1 9=-2 10=5 11=7 12=0 13=0 14=1 15=100 16=0 17=0 18=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_svt /tmp/rosetta_svt.png 0=7 1=6 2=3 3=1 4=6.5 5=4 6=1 7=0 8=0 9=1 10=0 11=1 12=100 13=0 14=0 15=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_weq /tmp/rosetta_weq.png 0=3 1=2 2=-2 3=4 4=3 5=1.5 6=8 7=6 8=-3 9=5 10=8 11=2 12=1 13=1 14=1 15=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_u76 /tmp/rosetta_u76.png 0=6 1=5 2=4 3=4 4=1 5=8 6=0 7=3 8=1 9=150 10=1 11=6 12=4 13=4 14=5 15=300 16=0 17=0 18=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_slo /tmp/rosetta_slo.png 0=4 1=7 2=6 3=4 4=6 5=3 6=4 7=6 8=1 9=1 10=0 11=100 12=1 13=0 14=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_kai /tmp/rosetta_kai.png 0=1 1=6 2=7 3=5 4=4 5=6 6=3 7=5 8=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_blech /tmp/rosetta_blech.png 0=2.6 1=2 2=35 3=20 4=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_wisent /tmp/rosetta_wisent.png 0=3 1=6 2=8 3=5 4=6 5=1 6=0 7=1 8=0 9=0 10=0 11=1 12=0 13=0 14=200 15=0 16=0 17=8.7 18=1 19=3 20=74.4 21=148.8 22=300 23=500 24=1 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_viereck /tmp/rosetta_viereck.png 0=2 1=5 2=0.2 3=1 4=1 5=0 6=847.13 7=-10 8=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_cultec /tmp/rosetta_cultec.png 0=6 1=3 2=1 3=7 4=4 5=4 6=2 7=2 8=1 9=18 10=2 11=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_svt3 /tmp/rosetta_svt3.png 0=7 1=6 2=3 3=1 4=6.5 5=4 6=6 7=1 8=0 9=1 10=0 11=1 12=7 13=6 14=5 15=4 16=3 17=5 18=6 19=7 20=6 21=5 22=0 23=100 24=0 25=0 26=0 27=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_fakeei /tmp/rosetta_fakeei.png 0=100 1=90 2=110 3=40 4=2 5=0 6=80 7=70 8=127 9=1 10=2 11=1 12=0 13=1 14=2 15=1 16=1 17=0 18=100 19=70 20=64 21=20 22=50 23=64 24=50 25=0 26=1 27=128 28=3 29=0 30=1 31=50 32=80 33=1 34=80 35=8 36=10 37=6 38=4 39=6 40=2 41=16 42=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_etlusch /tmp/rosetta_etlusch.png 0=8 1=3 2=6 3=5 4=0 5=82 6=6.2 7=470 8=3 9=0 10=4 11=-2 12=1 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
  arch -x86_64 /tmp/render_mothers /tmp/rosetta_mothers.png 2=1 4=0 9=0 15=0 20=1 23=1 24=-2 25=1 26=0 27=3 28=-1 29=2 30=0 31=4 32=5 33=3 34=4 35=2 36=5 37=1 38=4 39=3 40=0 41=0 42=0 43=0 44=0 45=0 46=0 47=0 48=6 49=9 50=0 51=0 52=0 53=0 54=0 55=0 56=0 57=0 | grep RESULT | sed 's/kind=draw/kind=draw arch=x86_64/'
else echo "RESULT kind=draw arch=x86_64 rosetta=missing"; fi
