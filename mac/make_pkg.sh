#!/bin/bash
# Mac-Installerpaket (.pkg) aus den signierten Bundles (nach mac/package.sh): alle Plugins einzeln wählbar, je Audio Unit + VST3,
# Ziel /Library/Audio/Plug-Ins/{Components,VST3} (für alle Benutzer). Vom Installer abgelegte Dateien tragen keine
# Quarantäne-Markierung; nur das Paket selbst muss beim ersten Öffnen freigegeben werden (nicht bei Apple beglaubigt).
#   mac/make_pkg.sh <build-Ordner> <Ausgabe-Ordner>
set -euo pipefail
B="$1"; OUT="$2"; HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/.."
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
eval "$(bash "$ROOT/scripts/versions.sh")"; LV="$LANEY"; YV="$YAMAHA"; BV="$B15"; GV="$GK"; G1V="$G100"; B3V="$B100III"; SVV="$SVTCL"; WQV="$WIENEQ"; U76V="$AMPFETT76"; LOV="$LOLDANO"; KAV="$KAISERIN"; BLV="$BLECH"; WIV="$WISENT"; VRV="$VIERECK"; CTV="$CULTEC"; S3V="$SVT3PRO"; KSV="$FAKEEI"; ETV="$ETLUSCH"; MDV="$MOTHERS"   # Versionen wie im Release
W="$(mktemp -d)"; mkdir -p "$W/pkgs" "$W/res"
# Nachlauf je Plugin (ab 2026-11-03): fasst nur die Dateien des gewählten Plugins an. Vorher lief für jedes Teilpaket dasselbe Skript und
# verschob von Hand installierte Fassungen aller drei Plugins in den Papierkorb, auch wenn nur eines gewählt war.
post() {   # post <id> <Name> [weitere Namen]
  local id="$1"; shift; mkdir -p "$W/scripts-$id"; local names="$*"
  { cat <<'S'
#!/bin/bash
# Läuft als root nach dem Audio-Unit-Teilpaket dieses Plugins. Fasst nur feste Pfade dieses Plugins an.
S
    echo "NAMES=\"$names\""
    cat <<'S'
# Frühere Namen (Ampeg_B15NF heißt seit 1.1 AmpFett_B15NF; Yamaha_B100II, Yamaha_G100, Yamaha_B100III heißen seit 2026-11-12 Lametta_…; Kaskade_42 heißt seit 1.1 FakeEi_MFC42):
# alte systemweite Fassung entfernen, sonst stünden beide in Logic
for n in $NAMES; do case "$n" in Ampeg_*|Yamaha_*) rm -rf "/Library/Audio/Plug-Ins/Components/$n.component" "/Library/Audio/Plug-Ins/VST3/$n.vst3";; esac; done
# Früher von Hand (ZIP) im Benutzerordner installierte Fassungen: dieselbe Audio-Unit-Kennung zweimal, und Logic nimmt womöglich die alte.
# In den Papierkorb des angemeldeten Benutzers verschieben (wiederherstellbar), nicht löschen; geht das nicht (Papierkorb gesperrt),
# in ~/Library/Audio/Plug-Ins/tonestack-alte-Fassungen (dort sucht kein Host).
# Ab 2026-11-24 mit den Rechten des Benutzers (sudo -u), nicht als root: als root folgten mkdir/chown/mv Verknüpfungen im Heimordner, die der
# Benutzer selbst anlegen kann (Rechteausweitung, unabhängige Prüfung).
U="$(stat -f%Su /dev/console 2>/dev/null || true)"
if [ -n "$U" ] && [ "$U" != root ] && id -u -- "$U" >/dev/null 2>&1; then
  T="$(date +%Y%m%d-%H%M%S)"
  # shellcheck disable=SC2086
  sudo -u "$U" -H /bin/bash -s -- "$T" $NAMES <<'USR' || true
T="$1"; shift; H="$HOME"; [ -n "$H" ] && [ -d "$H" ] || exit 0
for n in "$@"; do for f in "Components/$n.component" "VST3/$n.vst3"; do
  p="$H/Library/Audio/Plug-Ins/$f"; [ -e "$p" ] || continue
  [ -d "$H/.Trash" ] || mkdir -m 700 -p "$H/.Trash" 2>/dev/null || true
  if ! mv "$p" "$H/.Trash/$(basename "$p")-alt-$T" 2>/dev/null; then
    A="$H/Library/Audio/Plug-Ins/tonestack-alte-Fassungen"; mkdir -p "$A" 2>/dev/null && mv "$p" "$A/$(basename "$p")-alt-$T" 2>/dev/null || true
  fi
done; done
exit 0
USR
fi
# Audio-Unit-Verzeichnis neu einlesen lassen (startet bei Bedarf von selbst neu), damit Logic die neue Fassung sofort findet
killall AudioComponentRegistrar 2>/dev/null || true
exit 0
S
  } > "$W/scripts-$id/postinstall"; chmod +x "$W/scripts-$id/postinstall"; }
post laney Laney_AOR50; post yamaha Lametta_B100II Yamaha_B100II; post b15nf AmpFett_B15NF Ampeg_B15NF; post gk800rb GK_800RB; post g100 Lametta_G100 Yamaha_G100; post b100iii Lametta_B100III Yamaha_B100III; post svtcl AmpFett_SVTCL; post wieneq Wien_EQ; post ampfett76 AmpFett_76; post loldano Loldano_SLO100; post kaiserin Kaiserin_Reverb; post blech140 Blech_140; post wisent Wisent_Echoreck; post viereck Viereck_34; post cultec Cultec_EQ1A; post svt3pro AmpFett_SVT3PRO; post fakeei FakeEi_MFC42 Kaskade_42; post etlusch Etlusch; post mothers Mothers_Drummer
one() {   # one <Name> <id> <Version> <component|vst3>
  local NAME="$1" ID="$2" V="$3" KIND="$4" DEST; [ "$KIND" = component ] && DEST=Components || DEST=VST3
  local SRC; SRC="$(find "$B" -maxdepth 3 -name "$NAME.$KIND" -type d | head -1)"; [ -n "$SRC" ] || { echo "FEHLER: $NAME.$KIND fehlt"; exit 1; }
  local R="$W/root-$ID-$KIND"; mkdir -p "$R/Library/Audio/Plug-Ins/$DEST"; cp -R "$SRC" "$R/Library/Audio/Plug-Ins/$DEST/"
  pkgbuild --analyze --root "$R" "$W/$ID-$KIND.plist" >/dev/null
  local n; n=$(plutil -extract . raw -o - "$W/$ID-$KIND.plist" 2>/dev/null || echo 1)
  for ((i = 0; i < n; i++)); do plutil -replace "$i.BundleIsRelocatable" -bool NO "$W/$ID-$KIND.plist"; done   # immer an den festen Ort
  local SC=(); [ "$KIND" = component ] && SC=(--scripts "$W/scripts-$ID")
  pkgbuild --root "$R" --component-plist "$W/$ID-$KIND.plist" --identifier "de.tonestack.$ID.$KIND" --version "$V" --install-location / ${SC[@]+"${SC[@]}"} "$W/pkgs/$ID-$KIND.pkg"
}
one Laney_AOR50 laney "$LV" component; one Laney_AOR50 laney "$LV" vst3
one Lametta_B100II yamaha "$YV" component; one Lametta_B100II yamaha "$YV" vst3
one AmpFett_B15NF b15nf "$BV" component; one AmpFett_B15NF b15nf "$BV" vst3
one GK_800RB gk800rb "$GV" component; one GK_800RB gk800rb "$GV" vst3
one Lametta_G100 g100 "$G1V" component; one Lametta_G100 g100 "$G1V" vst3
one Lametta_B100III b100iii "$B3V" component; one Lametta_B100III b100iii "$B3V" vst3
one AmpFett_SVTCL svtcl "$SVV" component; one AmpFett_SVTCL svtcl "$SVV" vst3
one Wien_EQ wieneq "$WQV" component; one Wien_EQ wieneq "$WQV" vst3
one AmpFett_76 ampfett76 "$U76V" component; one AmpFett_76 ampfett76 "$U76V" vst3
one Loldano_SLO100 loldano "$LOV" component; one Loldano_SLO100 loldano "$LOV" vst3
one Kaiserin_Reverb kaiserin "$KAV" component; one Kaiserin_Reverb kaiserin "$KAV" vst3
one Blech_140 blech140 "$BLV" component; one Blech_140 blech140 "$BLV" vst3
one Wisent_Echoreck wisent "$WIV" component; one Wisent_Echoreck wisent "$WIV" vst3
one Viereck_34 viereck "$VRV" component; one Viereck_34 viereck "$VRV" vst3
one Cultec_EQ1A cultec "$CTV" component; one Cultec_EQ1A cultec "$CTV" vst3
one AmpFett_SVT3PRO svt3pro "$S3V" component; one AmpFett_SVT3PRO svt3pro "$S3V" vst3
one FakeEi_MFC42 fakeei "$KSV" component; one FakeEi_MFC42 fakeei "$KSV" vst3
one Etlusch etlusch "$ETV" component; one Etlusch etlusch "$ETV" vst3
one Mothers_Drummer mothers "$MDV" component; one Mothers_Drummer mothers "$MDV" vst3
sed -e "s/@LV@/$LV/g" -e "s/@YV@/$YV/g" -e "s/@BV@/$BV/g" -e "s/@GV@/$GV/g" -e "s/@G1V@/$G1V/g" -e "s/@B3V@/$B3V/g" -e "s/@SVV@/$SVV/g" -e "s/@WQV@/$WQV/g" -e "s/@U76V@/$U76V/g" -e "s/@LOV@/$LOV/g" -e "s/@KAV@/$KAV/g" -e "s/@BLV@/$BLV/g" -e "s/@WIV@/$WIV/g" -e "s/@VRV@/$VRV/g" -e "s/@CTV@/$CTV/g" -e "s/@S3V@/$S3V/g" -e "s/@KSV@/$KSV/g" -e "s/@ETV@/$ETV/g" -e "s/@MDV@/$MDV/g" "$HERE/welcome.html" > "$W/res/welcome.html"
cp "$HERE/../LICENSE" "$W/res/LICENSE.txt"   # GPL-3.0 der Plugins (ab 2026-11-21 als Lizenzseite im Installer)
cat > "$W/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>tonestack Verstärker-Plugins</title>
  <welcome file="welcome.html" mime-type="text/html"/>
  <license file="LICENSE.txt" mime-type="text/plain"/>
  <options customize="always" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
  <os-version min="11.0"/>
  <installation-check script="laeuftNichts()"/>
  <script><![CDATA[
  // Warnung, wenn eine Musik-Software läuft: sie hat die alten Plugins evtl. geladen, und deren Austausch kann sie abstürzen lassen.
  function laeuftNichts() {
    var apps = [['com.apple.logic10', 'Logic Pro'], ['com.apple.mainstage3', 'MainStage'], ['com.apple.garageband10', 'GarageBand'],
                ['com.cockos.reaper', 'REAPER'], ['com.ableton.live', 'Ableton Live'], ['com.presonus.studioone6', 'Studio One']];
    var offen = [];
    for (var i = 0; i < apps.length; i++) { var r = null; try { r = system.applications.fromIdentifier(apps[i][0]); } catch (e) { r = null; } if (r && r.length > 0) offen.push(apps[i][1]); }
    if (offen.length == 0) return true;
    my.result.type = 'Warning'; my.result.title = 'Bitte zuerst schließen: ' + offen.join(', ');
    my.result.message = 'Eine Musik-Software läuft noch und hat die Plugins vielleicht geladen. Bitte vor dem Installieren beenden, sonst kann sie beim Austausch der Plugins abstürzen.';
    return false;
  }
  ]]></script>
  <choices-outline>
    <line choice="laney"/>
    <line choice="yamaha"/>
    <line choice="b15nf"/>
    <line choice="gk800rb"/>
    <line choice="g100"/>
    <line choice="b100iii"/>
    <line choice="svtcl"/>
    <line choice="wieneq"/>
    <line choice="ampfett76"/>
    <line choice="loldano"/>
    <line choice="kaiserin"/>
    <line choice="blech140"/>
    <line choice="wisent"/>
    <line choice="viereck"/>
    <line choice="cultec"/>
    <line choice="svt3pro"/>
    <line choice="fakeei"/>
    <line choice="etlusch"/>
    <line choice="mothers"/>
  </choices-outline>
  <choice id="laney" title="Laney AOR 50 Preamp $LV" description="Röhren-Vorverstärker mit Federhall, Endstufe und Lautsprecher. Audio Unit (Logic, GarageBand, MainStage) und VST3.">
    <pkg-ref id="de.tonestack.laney.component"/><pkg-ref id="de.tonestack.laney.vst3"/>
  </choice>
  <choice id="yamaha" title="Lametta B100-II Bass Amp $YV" description="Transistor-Bassverstärker mit 5-Band-EQ, Endstufe und Lautsprecher. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.yamaha.component"/><pkg-ref id="de.tonestack.yamaha.vst3"/>
  </choice>
  <choice id="b15nf" title="AmpFett B-15NF Bass Amp $BV" description="Röhren-Bassverstärker nach dem Werksschaltplan (6SL7, 6L6GC, 5AR4) mit Netzteil, Gegenkopplung und Lautsprecher; Abgriff nach der Vorstufe ohne Endstufe wählbar. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.b15nf.component"/><pkg-ref id="de.tonestack.b15nf.vst3"/>
  </choice>
  <choice id="gk800rb" title="GK 800RB Bass Amp $GV" description="Transistor-Bassverstärker nach dem Service-Manual 1991: Vorstufe als Schaltung (4-Band-EQ, Filter, Boost mit J113), Bi-Amp-Weiche, zwei Endstufen, Lautsprecher. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.gk800rb.component"/><pkg-ref id="de.tonestack.gk800rb.vst3"/>
  </choice>
  <choice id="g100" title="Lametta G100-212II Guitar Amp $G1V" description="Transistor-Gitarrenverstärker nach dem Service Manual 1979: zwei Kanäle (A sauber, B mit Diodenbegrenzer und FET-Stufe), Zugschalter FAT/BRIGHT, parametrischer EQ, Federhall, 100-W-Endstufe; ohne Lautsprecher. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.g100.component"/><pkg-ref id="de.tonestack.g100.vst3"/>
  </choice>
  <choice id="b100iii" title="Lametta B100-III Bass Amp $B3V" description="Transistor-Bassverstärker nach dem Service Manual 1984: aktive Klangregelung, zwei parametrische Entzerrer mit PRESET LEVEL (ein/aus wie mit dem Fußschalter), 100-W-Endstufe; ohne Lautsprecher. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.b100iii.component"/><pkg-ref id="de.tonestack.b100iii.vst3"/>
  </choice>
  <choice id="svtcl" title="AmpFett SVT-CL Bass Amp $SVV" description="Röhren-Bassverstärker (300 W) nach dem Service Manual des Ampeg SVT-CL: Vorstufe mit 12AX7, Klangregelung mit fünfstufiger Mittenfrequenz, ULTRA HI/LO, Phasenumkehr, Treiber mit 12AU7, Endstufe mit sechs 6550 und Ausgangsübertrager (4 oder 2 Ω); Lautsprecher (8×10-Box, geschätzt) zuschaltbar, Abgriff nach der Vorstufe ohne Endstufe wählbar. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.svtcl.component"/><pkg-ref id="de.tonestack.svtcl.vst3"/>
  </choice>
  <choice id="wieneq" title="Wien EQ $WQV" description="Fünfband-Stereo-Equalizer mit Wien-Brücken nach den veröffentlichten Angaben zum adt-audio TM205: LOW und HIGH als Kuhschwanzfilter mit je zwei Tasten, drei vollparametrische Mittenbänder, EQ ON, Regelbereich ±6/±12/±20 dB. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.wieneq.component"/><pkg-ref id="de.tonestack.wieneq.vst3"/>
  </choice>
  <choice id="ampfett76" title="AmpFett 76 Limiting Amplifier $U76V" description="FET-Kompressor/Limiter nach dem Schaltplan des UREI 1176LN (Op-Amp-Eingang, Klasse-AB-Ausgang): INPUT, OUTPUT, ATTACK, RELEASE, vier RATIO-Tasten auch gemeinsam, VU-Anzeige. Dazu nach dem Vorbild des Origin Effects Cali76: stufenlose Ratio, DRY, Hochpass in der Seitenkette, zweite Stufe. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.ampfett76.component"/><pkg-ref id="de.tonestack.ampfett76.vst3"/>
  </choice>
  <choice id="loldano" title="Loldano SLO-100 Guitar Amp $LOV" description="Röhren-Gitarrenverstärker (100 W) nach dem Schaltplan des Soldano SLO-100: fünf 12AX7 mit NORMAL- und OVERDRIVE-Kanal, Klangregelung, Phasenumkehr, vier 6L6GC mit Ausgangsübertrager, Gegenkopplung und PRESENCE, an einer 4×12-Box als Last gerechnet; Schall einer Celestion Vintage 30 nach Datenblatt zuschaltbar, Abgriff nach der Vorstufe ohne Endstufe wählbar. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.loldano.component"/><pkg-ref id="de.tonestack.loldano.vst3"/>
  </choice>
  <choice id="kaiserin" title="Kaiserin Reverb $KAV" description="Hall mit der Bedienung des Empress Effects Reverb (eigener Entwurf nach der Anleitung): HALL, PLATE, SPRING, ROOM, MOD, SPARKLE mit DECAY, MIX, OUTPUT, LOW, HI, THING 1/2 und HOLD; mono rein, stereo raus. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.kaiserin.component"/><pkg-ref id="de.tonestack.kaiserin.vst3"/>
  </choice>
  <choice id="blech140" title="Blech 140 Plate Reverb $BLV" description="Hallplatte nach dem EMT 140 als physikalisches Modell (Stahlplatte 2 m × 1 m, alle Moden bis 18 kHz): DECAY 1–5 s bei 500 Hz mit Instrument und Lampe MOTOR, BASS CUT 0–3, dazu MIX, PRE-DELAY und OUTPUT; mono rein, stereo raus. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.blech140.component"/><pkg-ref id="de.tonestack.blech140.vst3"/>
  </choice>
  <choice id="wisent" title="Wisent Echoreck $WIV" description="Röhren-Echo mit Magnettrommel nach dem Schaltplan des Binson Echorec PE 603 T: vier Wiedergabeköpfe, ECHO/REPEAT/SWELL, Kopftasten für Wiedergabe und Rückkopplung, INPUT mit magischem Auge, LENGTH OF SWELL, VOLUME, BASS, TREBLE; dazu DRY, VARISPEED und WOBBLE (abgenutzte Trommel); mono rein, mono raus. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.wisent.component"/><pkg-ref id="de.tonestack.wisent.vst3"/>
  </choice>
  <choice id="viereck" title="Viereck 34 Tilt $VRV" description="Klangregelung nach dem Schaltplan des Quad 34: TILT (sieben Stellungen ±1 bis ±3 dB, dazu stufenlos und Drehpunkt 80 Hz … 4 kHz), BASS Step 300/170/100 Hz und Lift +3/+6/+9 dB, BALANCE, Filter F1/F2 mit SLOPE; stereo. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.viereck.component"/><pkg-ref id="de.tonestack.viereck.vst3"/>
  </choice>
  <choice id="cultec" title="Cultec EQ-1A Program EQ $CTV" description="Passiver Programm-Equalizer mit Röhrenverstärker nach dem Schaltplan des Pultec EQP-1A: Tiefen BOOST/ATTEN bei 20/30/60/100 Hz, Höhen BOOST 3–16 kHz mit BANDWIDTH, Höhen ATTEN 5/10/20 kHz, IN/OUT; Übertrager und 12AX7/12AU7 im Gegentakt gerechnet; stereo. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.cultec.component"/><pkg-ref id="de.tonestack.cultec.vst3"/>
  </choice>
  <choice id="svt3pro" title="AmpFett SVT-3PRO Bass Amp $S3V" description="Hybrid-Bassverstärker (450 W an 4 Ω) nach den Schaltplänen des Ampeg SVT-3PRO: Röhrenvorstufe mit BRIGHT, ULTRA HI/LO, fünfstufiger Mittenfrequenz, Neunband-Grafik-EQ, TUBE GAIN (Anodenspannung der Treiberröhren), MOSFET-Endstufe gerechnet. Audio Unit (Logic, GarageBand, MainStage) und VST3.">
    <pkg-ref id="de.tonestack.svt3pro.component"/><pkg-ref id="de.tonestack.svt3pro.vst3"/>
  </choice>
  <choice id="fakeei" title="FakeEi MFC42 Filter $KSV" description="Analoges Filtermodul nach dem Schaltplan des Akai MFC42: vier Zustandsvariablen-Filter mit SSM2164 als Mono- (2/4/8 Pole) und Stereokanal (2/4 Pole), Tiefpass, Hochpass, Bandpass, Kerbfilter, Resonanz bis zur Selbstoszillation, Groove-Modulator (LFO, Hüllkurve, Host-Tempo), Phaser, Distortion, EQ; Kennlinien der Firmware geschätzt. Audio Unit (Logic, GarageBand, MainStage) und VST3.">
    <pkg-ref id="de.tonestack.fakeei.component"/><pkg-ref id="de.tonestack.fakeei.vst3"/>
  </choice>
  <choice id="etlusch" title="Etlusch Phaser $ETV" description="Phaser mit zwei Glühlampen und acht Fotowiderständen nach Jürgen Haibles Krautrock Phaser (Nachbau des Schulte Compact Phasing A): LFO, Lampen als Wärmemodell, acht Allpässe, Rückkopplung, Mischung trocken/nass; Lampen und Fotowiderstände geschätzt. Audio Unit und VST3.">
    <pkg-ref id="de.tonestack.etlusch.component"/><pkg-ref id="de.tonestack.etlusch.vst3"/>
  </choice>
  <choice id="mothers" title="Mothers Drummer $MDV" description="Halbmodularer analoger Percussion-Synthesizer nach dem Vorbild des Moog DFAM: zwei VCOs mit Hard Sync und FM, Rauschen, 4-Pol-Ladder-Filter, drei Hüllkurven, Sequencer mit 8 Schritten, Patchfeld mit 24 Buchsen. Ein Schaltplan der Vorlage liegt nicht vor: Bereiche nach dem Handbuch, Klangprägendes geschätzt. Audio Unit (als Effekt einzusetzen) und VST3.">
    <pkg-ref id="de.tonestack.mothers.component"/><pkg-ref id="de.tonestack.mothers.vst3"/>
  </choice>
  <pkg-ref id="de.tonestack.laney.component" version="$LV">laney-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.laney.vst3" version="$LV">laney-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.yamaha.component" version="$YV">yamaha-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.yamaha.vst3" version="$YV">yamaha-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.b15nf.component" version="$BV">b15nf-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.b15nf.vst3" version="$BV">b15nf-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.gk800rb.component" version="$GV">gk800rb-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.gk800rb.vst3" version="$GV">gk800rb-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.g100.component" version="$G1V">g100-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.g100.vst3" version="$G1V">g100-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.b100iii.component" version="$B3V">b100iii-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.b100iii.vst3" version="$B3V">b100iii-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.svtcl.component" version="$SVV">svtcl-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.svtcl.vst3" version="$SVV">svtcl-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.wieneq.component" version="$WQV">wieneq-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.wieneq.vst3" version="$WQV">wieneq-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.ampfett76.component" version="$U76V">ampfett76-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.ampfett76.vst3" version="$U76V">ampfett76-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.loldano.component" version="$LOV">loldano-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.loldano.vst3" version="$LOV">loldano-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.kaiserin.component" version="$KAV">kaiserin-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.kaiserin.vst3" version="$KAV">kaiserin-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.blech140.component" version="$BLV">blech140-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.blech140.vst3" version="$BLV">blech140-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.wisent.component" version="$WIV">wisent-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.wisent.vst3" version="$WIV">wisent-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.viereck.component" version="$VRV">viereck-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.viereck.vst3" version="$VRV">viereck-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.cultec.component" version="$CTV">cultec-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.cultec.vst3" version="$CTV">cultec-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.svt3pro.component" version="$S3V">svt3pro-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.svt3pro.vst3" version="$S3V">svt3pro-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.fakeei.component" version="$KSV">fakeei-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.fakeei.vst3" version="$KSV">fakeei-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.etlusch.component" version="$ETV">etlusch-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.etlusch.vst3" version="$ETV">etlusch-vst3.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.mothers.component" version="$MDV">mothers-component.pkg</pkg-ref>
  <pkg-ref id="de.tonestack.mothers.vst3" version="$MDV">mothers-vst3.pkg</pkg-ref>
</installer-gui-script>
X
P="$OUT/$PKG"
productbuild --distribution "$W/dist.xml" --resources "$W/res" --package-path "$W/pkgs" "$P"
echo "fertig: $P"
