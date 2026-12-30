#!/bin/bash
# Installiert oder aktualisiert die Klangregler-Simulatoren (tonestack-apache.zip) auf Apache 2.4 (Debian/Ubuntu).
#
#   sudo ./install-tonestack.sh [ZIP-Datei] [Optionen]
#
# Optionen:
#   --ziel PFAD        Installationsordner        (Standard: /var/www/html/tonestack)
#   --url PFAD         URL-Pfad für die Prüfung   (Standard: /tonestack)
#   --host NAME        Host für die Prüfung       (Standard: localhost)
#   --deinstallieren   Ordner und Apache-Einstellung entfernen (Sicherungen bleiben)
#   --nur-pruefen      nichts ändern, nur die installierten Seiten prüfen
#   --ohne-pruefsumme  ZIP ohne Prüfsummendatei annehmen (nicht empfohlen)
#   --hilfe            Diese Hilfe
#
# Was das Skript tut:
#   1. prüft Apache, das ZIP (Prüfsumme aus <ZIP>.sha256 neben dem ZIP) und dessen Inhalt
#   2. aktiviert die Module headers, expires, deflate, mime
#   3. erlaubt die mitgelieferte .htaccess nur für den Installationsordner
#      (/etc/apache2/conf-available/tonestack-<ordner>.conf)
#   4. sichert eine vorhandene Installation (Ordner.bak-DATUM) und installiert neu
#   5. prüft die Apache-Konfiguration; bei Fehlern wird der alte Stand wiederhergestellt
#   6. lädt Apache neu und prüft die Seiten per curl

set -euo pipefail

ZIP=""
ZIEL="/var/www/html/tonestack"
URLPFAD="/tonestack"
HOST="localhost"
AKTION="install"
OHNE_SUMME=0

rot()  { printf '\033[31m%s\033[0m\n' "$*"; }
gruen(){ printf '\033[32m%s\033[0m\n' "$*"; }
info() { printf '  %s\n' "$*"; }
fehler(){ rot "FEHLER: $*"; exit 1; }

while [ $# -gt 0 ]; do
  case "$1" in
    --ziel)  ZIEL="${2%/}"; shift 2 ;;
    --url)   URLPFAD="/${2#/}"; URLPFAD="${URLPFAD%/}"; shift 2 ;;
    --host)  HOST="$2"; shift 2 ;;
    --deinstallieren) AKTION="remove"; shift ;;
    --nur-pruefen) AKTION="check"; shift ;;
    --ohne-pruefsumme) OHNE_SUMME=1; shift ;;
    --hilfe|-h) sed -n '2,23p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    -*) fehler "Unbekannte Option: $1 (--hilfe zeigt alle)" ;;
    *)  ZIP="$1"; shift ;;
  esac
done

[ "$(id -u)" -eq 0 ] || fehler "Bitte mit sudo ausführen."
# Eingaben prüfen (ab 2026-11-15): Ziel normalisiert (kein „..“), nur einfache Zeichen – es landet in der Apache-Konfiguration (<Directory "…">),
# Anführungszeichen oder Zeilenumbrüche könnten dort sonst weitere Anweisungen einschleusen. Systemordner sind ausgeschlossen.
ZIEL="$(realpath -m -- "$ZIEL")"
[[ "$ZIEL" =~ ^/[A-Za-z0-9._/-]+$ ]] || fehler "Ungültiges Ziel '$ZIEL' – erlaubt sind Buchstaben, Ziffern, Punkt, Unterstrich, Bindestrich und /"
case "$ZIEL" in /|/var|/var/www|/var/www/html|/srv|/home|/root|/tmp|/opt|/etc|/etc/*|/usr|/usr/*|/bin|/bin/*|/sbin|/sbin/*|/lib|/lib/*|/lib64|/lib64/*|/boot|/boot/*|/proc|/proc/*|/sys|/sys/*|/dev|/dev/*|/run|/run/*|/var/lib|/var/lib/*|/var/log|/var/log/*|/var/backups|/var/backups/*)
  fehler "Ungültiges Ziel '$ZIEL' – bitte einen eigenen Unterordner im Webverzeichnis angeben (z. B. /var/www/html/tonestack)";; esac
[[ "$URLPFAD" =~ ^/[A-Za-z0-9._/~-]*$ ]] || fehler "Ungültiger URL-Pfad '$URLPFAD'"
[[ "$HOST" =~ ^[A-Za-z0-9.:-]+$ ]] || fehler "Ungültiger Host '$HOST'"
# eigene Apache-Einstellung je Installationsordner, damit sich mehrere Installationen nicht stören
CONF_NAME="tonestack$(printf '%s' "$ZIEL" | tr -c 'A-Za-z0-9' '-' | sed 's/--*/-/g; s/-$//')"
CONF="/etc/apache2/conf-available/${CONF_NAME}.conf"
command -v apache2ctl >/dev/null || fehler "Apache (apache2) ist nicht installiert: sudo apt install apache2"

apache_neu_laden() {
  if command -v systemctl >/dev/null && systemctl is-active --quiet apache2 2>/dev/null; then
    systemctl reload apache2
  else
    apache2ctl graceful 2>/dev/null || apache2ctl start
  fi
}

# ---------- Prüfung (folgt Weiterleitungen, prüft auch den Inhalt) ----------
seiten_pruefen() {
  command -v curl >/dev/null || { rot "curl fehlt – Seiten nicht geprüft (sudo apt install curl)"; PROBLEME=1; return; }
  local BASIS="http://$HOST$URLPFAD" ziel code typ kopf
  # -L: Weiterleitungen folgen (z. B. http → https); -k: Zertifikat bei localhost nicht prüfen – es geht nur um die eigenen Dateien
  CURL=(curl -sSLk --max-time 15)
  ziel="$("${CURL[@]}" -o /dev/null -w '%{url_effective}' "$BASIS/" 2>/dev/null || true)"
  if [ -n "$ziel" ] && [ "$ziel" != "$BASIS/" ]; then info "Weiterleitung: $BASIS/ → $ziel"; fi
  PROBLEME=0
  pruefe() {   # Pfad, erwarteter Text im Inhalt, Beschreibung
    local inhalt code
    inhalt="$("${CURL[@]}" -w '\n%{http_code}' "$BASIS$1" 2>/dev/null || true)"; code="${inhalt##*$'\n'}"
    # Inhalt ohne Pipe prüfen: "printf | grep -q" bricht bei großen Seiten mit pipefail fälschlich ab
    if [ "$code" = "200" ] && [[ "$inhalt" == *"$2"* ]]; then info "ok   $3"
    elif [ "$code" = "200" ]; then rot "  FALSCH $3: Seite kommt an, aber mit fremdem Inhalt (Umleitung auf Anmeldung oder andere Seite?) – $BASIS$1"; PROBLEME=$((PROBLEME+1))
    else rot "  FEHLT $3: Status $code – $BASIS$1"; PROBLEME=$((PROBLEME+1)); fi
  }
  pruefe "/" "laney-aor50/" "Übersicht"
  pruefe "/lametta-b100ii/" "B100-II" "Lametta B100-II"
  pruefe "/laney-aor50/" "AOR 50" "Laney AOR 50"
  pruefe "/lametta-b100ii/b100ii-worklet.js" "registerProcessor" "B100-II-Rechenkern"
  pruefe "/laney-aor50/laney-worklet.js" "registerProcessor" "Laney-Rechenkern"
  pruefe "/laney-aor50/laney-render.js" "importScripts" "Laney-Rechen-Thread"
  pruefe "/ampfett-b15nf/" "B-15NF" "AmpFett B-15NF"
  pruefe "/ampfett-b15nf/b15nf-worklet.js" "registerProcessor" "B-15NF-Audio-Thread"
  pruefe "/ampfett-b15nf/b15nf-render.js" "importScripts" "B-15NF-Rechen-Thread"
  pruefe "/ampeg-b15nf/" "ampfett-b15nf/" "Weiterleitung alter Name"
  pruefe "/yamaha-b100ii/" "lametta-b100ii/" "Weiterleitung alter Name B100-II"
  pruefe "/yamaha-g100/" "lametta-g100/" "Weiterleitung alter Name G100"
  pruefe "/yamaha-b100iii/" "lametta-b100iii/" "Weiterleitung alter Name B100-III"
  pruefe "/kaskade-42/" "fakeei-mfc42/" "Weiterleitung alter Name Kaskade 42"
  pruefe "/gk-800rb/" "800RB" "GK 800RB"
  pruefe "/gk-800rb/gk-worklet.js" "registerProcessor" "GK-800RB-Audio-Thread"
  pruefe "/gk-800rb/gk-render.js" "importScripts" "GK-800RB-Rechen-Thread"
  pruefe "/lametta-g100/" "G100-212" "Lametta G100-212II"
  pruefe "/lametta-g100/g100-worklet.js" "registerProcessor" "G100-Audio-Thread"
  pruefe "/lametta-g100/g100-render.js" "importScripts" "G100-Rechen-Thread"
  pruefe "/lametta-b100iii/" "B100-III" "Lametta B100-III"
  pruefe "/lametta-b100iii/b3-worklet.js" "registerProcessor" "B100-III-Audio-Thread"
  pruefe "/lametta-b100iii/b3-render.js" "importScripts" "B100-III-Rechen-Thread"
  pruefe "/ampfett-svtcl/" "SVT-CL" "AmpFett SVT-CL"
  pruefe "/ampfett-svtcl/svtcl-worklet.js" "registerProcessor" "SVT-CL-Audio-Thread"
  pruefe "/ampfett-svtcl/svtcl-render.js" "importScripts" "SVT-CL-Rechen-Thread"
  pruefe "/wien-eq/" "Wien EQ" "Wien EQ"
  pruefe "/wien-eq/weq-worklet.js" "registerProcessor" "Wien-EQ-Audio-Thread"
  pruefe "/wien-eq/weq-render.js" "importScripts" "Wien-EQ-Rechen-Thread"
  pruefe "/ampfett-76/" "AmpFett 76" "AmpFett 76"
  pruefe "/ampfett-76/u76-worklet.js" "registerProcessor" "AmpFett-76-Audio-Thread"
  pruefe "/ampfett-76/u76-render.js" "importScripts" "AmpFett-76-Rechen-Thread"
  pruefe "/loldano-slo100/" "Loldano" "Loldano SLO-100"
  pruefe "/loldano-slo100/loldano-worklet.js" "registerProcessor" "Loldano-Audio-Thread"
  pruefe "/loldano-slo100/loldano-render.js" "importScripts" "Loldano-Rechen-Thread"
  pruefe "/kaiserin-reverb/" "Kaiserin" "Kaiserin Reverb"
  pruefe "/kaiserin-reverb/kai-worklet.js" "registerProcessor" "Kaiserin-Audio-Thread"
  pruefe "/kaiserin-reverb/kai-render.js" "importScripts" "Kaiserin-Rechen-Thread"
  pruefe "/blech-140/" "Blech 140" "Blech 140"
  pruefe "/blech-140/blech-worklet.js" "registerProcessor" "Blech-Audio-Thread"
  pruefe "/blech-140/blech-render.js" "importScripts" "Blech-Rechen-Thread"
  pruefe "/blech-140/blech-ir.js" "blech_job_run" "Blech-IR-Worker"
  pruefe "/wisent-echoreck/" "Wisent Echoreck" "Wisent Echoreck"
  pruefe "/wisent-echoreck/wisent-worklet.js" "registerProcessor" "Wisent-Audio-Thread"
  pruefe "/wisent-echoreck/wisent-render.js" "importScripts" "Wisent-Rechen-Thread"
  pruefe "/viereck-34/" "Viereck 34" "Viereck 34"
  pruefe "/viereck-34/viereck-worklet.js" "registerProcessor" "Viereck-Audio-Thread"
  pruefe "/viereck-34/viereck-render.js" "importScripts" "Viereck-Rechen-Thread"
  pruefe "/cultec-eq1a/" "Cultec EQ-1A" "Cultec EQ-1A"
  pruefe "/cultec-eq1a/cultec-worklet.js" "registerProcessor" "Cultec-Audio-Thread"
  pruefe "/cultec-eq1a/cultec-render.js" "importScripts" "Cultec-Rechen-Thread"
  pruefe "/ampfett-svt3pro/" "AmpFett SVT-3PRO" "AmpFett SVT-3PRO"
  pruefe "/ampfett-svt3pro/svt3pro-worklet.js" "registerProcessor" "SVT-3PRO-Audio-Thread"
  pruefe "/ampfett-svt3pro/svt3pro-render.js" "importScripts" "SVT-3PRO-Rechen-Thread"
  pruefe "/ampfett-svt3pro/svt3pro-plot.js" "s3_plot_init" "SVT-3PRO-Frequenzgang-Thread"
  pruefe "/fakeei-mfc42/" "FakeEi MFC42" "FakeEi MFC42"
  pruefe "/fakeei-mfc42/fakeei-worklet.js" "registerProcessor" "FakeEi-Audio-Thread"
  pruefe "/fakeei-mfc42/fakeei-render.js" "importScripts" "FakeEi-Rechen-Thread"
  pruefe "/etlusch/" "Etlusch" "Etlusch"
  pruefe "/etlusch/etlusch-worklet.js" "registerProcessor" "Etlusch-Audio-Thread"
  pruefe "/etlusch/etlusch-render.js" "importScripts" "Etlusch-Rechen-Thread"
  pruefe "/mothers-drummer/" "Mothers Drummer" "Mothers Drummer"
  pruefe "/mothers-drummer/mothers-worklet.js" "registerProcessor" "Mothers-Drummer-Audio-Thread"
  code="$("${CURL[@]}" -o /dev/null -w '%{http_code}' "$BASIS/.htaccess" 2>/dev/null || true)"
  if [ "$code" = "403" ] || [ "$code" = "404" ]; then info "ok   .htaccess nicht abrufbar ($code)"; else rot "  .htaccess ist öffentlich abrufbar (Status $code)"; PROBLEME=$((PROBLEME+1)); fi
  typ="$("${CURL[@]}" -o /dev/null -w '%{content_type}' "$BASIS/lametta-b100ii/b100ii-worklet.js" 2>/dev/null || true)"
  case "$typ" in text/javascript*) info "ok   Rechenkern als JavaScript ausgeliefert" ;;
    *) rot "  Rechenkern hat Dateityp '${typ:-?}' statt text/javascript – Audio-Thread würde nicht starten"; PROBLEME=$((PROBLEME+1)) ;; esac
  kopf="$("${CURL[@]}" -D - -o /dev/null "$BASIS/" 2>/dev/null || true)"
  if grep -qi '^content-security-policy:' <<< "$kopf"; then info "ok   .htaccess wird gelesen (Sicherheits-Kopfzeilen vorhanden)"
  else rot "  .htaccess wird nicht gelesen – AllowOverride greift nicht (andere <Directory>-Regel oder anderer DocumentRoot im https-VirtualHost?)"; PROBLEME=$((PROBLEME+1)); fi
}

# ---------- Nur prüfen ----------
if [ "$AKTION" = "check" ]; then
  echo "Prüfung von http://$HOST$URLPFAD/"
  seiten_pruefen
  if [ "$PROBLEME" -eq 0 ]; then gruen "Alles in Ordnung."; exit 0; else rot "$PROBLEME Prüfung(en) fehlgeschlagen."; exit 2; fi
fi

# Ziel absichern: nie leer, nie das Wurzelverzeichnis, und ersetzt/entfernt wird nur eine Tonestack-Installation
SICHERUNGSORDNER="/var/backups/tonestack"   # außerhalb des Webverzeichnisses, damit alte Stände nicht öffentlich bleiben
ist_tonestack() { [ -f "$1/sw.js" ] && [ -d "$1/laney-aor50" ] && { [ -d "$1/lametta-b100ii" ] || [ -d "$1/yamaha-b100ii" ]; }; }   # bis 2026-11-11 hieß der Ordner yamaha-b100ii

# ---------- Deinstallieren ----------
if [ "$AKTION" = "remove" ]; then
  echo "Deinstallation von $ZIEL"
  [ -e "$CONF" ] && { a2disconf -q "$CONF_NAME" >/dev/null 2>&1 || true; rm -f "$CONF"; info "Apache-Einstellung entfernt"; }
  if [ -d "$ZIEL" ]; then ist_tonestack "$ZIEL" || fehler "$ZIEL sieht nicht wie eine Tonestack-Installation aus – nicht entfernt."; rm -rf "$ZIEL"; info "Ordner entfernt"; fi
  apache2ctl configtest >/dev/null 2>&1 && apache_neu_laden
  gruen "Fertig. Sicherungen unter $SICHERUNGSORDNER wurden nicht gelöscht."
  exit 0
fi

# ---------- 1. Prüfen ----------
echo "1/6 Prüfen"
if [ -z "$ZIP" ]; then
  for k in ./tonestack-apache.zip "$(dirname "$0")/tonestack-apache.zip"; do [ -f "$k" ] && { ZIP="$k"; break; }; done
fi
[ -n "$ZIP" ] && [ -f "$ZIP" ] || fehler "ZIP nicht gefunden. Aufruf: sudo $0 /pfad/tonestack-apache.zip"
SUMME="$(sha256sum "$ZIP" | cut -d' ' -f1)"
info "Paket:      $ZIP (${SUMME:0:16}…)"
# Prüfsumme (ab 2026-11-15): <ZIP>.sha256 neben dem ZIP, im Format von sha256sum. Schützt vor beschädigten oder unterwegs ausgetauschten Paketen,
# solange die Prüfsumme auf einem anderen Weg kommt als das ZIP selbst.
if [ -f "$ZIP.sha256" ]; then
  ERWARTET="$(grep -oE '^[0-9a-fA-F]{64}' "$ZIP.sha256" | head -n1 | tr 'A-F' 'a-f')"
  [ -n "$ERWARTET" ] || fehler "$ZIP.sha256 enthält keine Prüfsumme."
  [ "$ERWARTET" = "$SUMME" ] || fehler "Prüfsumme stimmt nicht ($ZIP.sha256) – Paket beschädigt oder verändert, nicht installiert."
  info "Prüfsumme:  stimmt mit $(basename "$ZIP").sha256 überein"
elif [ "$OHNE_SUMME" -eq 1 ]; then rot "  Warnung: keine Prüfsummendatei – installiert auf eigene Verantwortung (--ohne-pruefsumme)"
else fehler "Prüfsummendatei $ZIP.sha256 fehlt. Bitte mit dem ZIP zusammen ablegen (oder --ohne-pruefsumme, nicht empfohlen)."; fi
info "Ziel:       $ZIEL"
info "Adresse:    http://$HOST$URLPFAD/"
info "Apache:     $(apache2ctl -v 2>/dev/null | sed -n 's/^Server version: //p')"

TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
if command -v unzip >/dev/null; then unzip -q "$ZIP" -d "$TMP"
else python3 -c "import zipfile,sys; z=zipfile.ZipFile(sys.argv[1]); z.extractall(sys.argv[2], filter='data') if hasattr(zipfile,'data_filter') else z.extractall(sys.argv[2])" "$ZIP" "$TMP"; fi
NEU="$TMP/tonestack"
for f in index.html sw.js .htaccess ampfett-b15nf/index.html ampfett-b15nf/b15nf-worklet.js ampfett-b15nf/b15nf-render.js gk-800rb/index.html gk-800rb/gk-worklet.js gk-800rb/gk-render.js lametta-g100/index.html lametta-g100/g100-worklet.js lametta-g100/g100-render.js lametta-b100iii/index.html lametta-b100iii/b3-worklet.js lametta-b100iii/b3-render.js ampfett-svtcl/index.html ampfett-svtcl/svtcl-worklet.js ampfett-svtcl/svtcl-render.js wien-eq/index.html wien-eq/weq-worklet.js wien-eq/weq-render.js ampfett-76/index.html ampfett-76/u76-worklet.js ampfett-76/u76-render.js loldano-slo100/index.html loldano-slo100/loldano-worklet.js loldano-slo100/loldano-render.js lametta-b100ii/index.html lametta-b100ii/b100ii-worklet.js laney-aor50/index.html laney-aor50/laney-worklet.js laney-aor50/laney-render.js assets/fonts/archivo-latin.woff2 kaiserin-reverb/index.html kaiserin-reverb/kai-worklet.js kaiserin-reverb/kai-render.js blech-140/index.html blech-140/blech-worklet.js blech-140/blech-render.js blech-140/blech-ir.js wisent-echoreck/index.html wisent-echoreck/wisent-worklet.js wisent-echoreck/wisent-render.js viereck-34/index.html viereck-34/viereck-worklet.js viereck-34/viereck-render.js cultec-eq1a/index.html cultec-eq1a/cultec-worklet.js cultec-eq1a/cultec-render.js ampfett-svt3pro/index.html ampfett-svt3pro/svt3pro-worklet.js ampfett-svt3pro/svt3pro-render.js ampfett-svt3pro/svt3pro-plot.js fakeei-mfc42/index.html fakeei-mfc42/fakeei-worklet.js fakeei-mfc42/fakeei-render.js etlusch/index.html etlusch/etlusch-worklet.js etlusch/etlusch-render.js mothers-drummer/index.html mothers-drummer/mothers-worklet.js; do
  [ -f "$NEU/$f" ] || fehler "Im ZIP fehlt tonestack/$f – ist es das richtige Paket?"
done
ls "$NEU"/download/*.zip >/dev/null 2>&1 || info "Hinweis: im ZIP liegt kein download/*.zip (Plugin-Downloads der Übersichtsseite)"
# Sicherheit: nur gewöhnliche Dateien und Ordner (keine Verknüpfungen, die aus dem Webordner hinauszeigen könnten),
# nur bekannte Dateitypen (nichts, was Apache als Programm ausführen könnte), und in der .htaccess nur die Anweisungen,
# die die Seiten wirklich brauchen (kein AddHandler/SetHandler/Action/ExecCGI/php_…)
FREMD="$(find "$NEU" ! -type f ! -type d -print -quit)"; [ -z "$FREMD" ] || fehler "Im ZIP liegt eine Verknüpfung oder Sonderdatei: ${FREMD#"$TMP"/} – nicht installiert."
FREMD="$(find "$NEU" -type f ! -name .htaccess ! -regex '.*\.\(html\|js\|css\|json\|webmanifest\|png\|jpg\|jpeg\|svg\|ico\|woff2\|txt\|zip\|pkg\|exe\|deb\|xz\|gz\|dsc\)$' -print -quit)"
[ -z "$FREMD" ] || fehler "Unerwarteter Dateityp im ZIP: ${FREMD#"$TMP"/} – nicht installiert."
# Ab 2026-11-15 auch die Werte: Apache benutzt einen Dateityp ohne eigenen Handler als Handler (z. B. AddType application/x-httpd-php .html
# oder server-status) – darum nur die Dateitypen, Filter und Zeichensätze, die die Seiten brauchen.
HT_FEHLER() { fehler ".htaccess im ZIP: unerwartete Anweisung „$1“ – nicht installiert."; }
while IFS= read -r z; do
  z="${z#"${z%%[![:space:]]*}"}"; z="${z%"${z##*[![:space:]]}"}"; [ -z "$z" ] || [ "${z:0:1}" = "#" ] && continue
  read -r -a w <<< "$z"
  case "${w[0]}" in
    AddType) case "${w[1]:-}" in application/manifest+json|text/javascript|font/woff2|application/octet-stream) ;; *) HT_FEHLER "$z";; esac
             [ "${#w[@]}" -ge 3 ] || HT_FEHLER "$z"; for e in "${w[@]:2}"; do [[ "$e" =~ ^\.[a-z0-9]+$ ]] || HT_FEHLER "$z"; done ;;
    AddCharset|AddDefaultCharset) [ "${w[1]:-}" = utf-8 ] || HT_FEHLER "$z" ;;
    AddOutputFilterByType) [ "${w[1]:-}" = DEFLATE ] || HT_FEHLER "$z" ;;
    DirectoryIndex) [ "$z" = "DirectoryIndex index.html" ] || HT_FEHLER "$z" ;;
    Header) [[ "$z" =~ ^Header\ (always\ )?set\  ]] || HT_FEHLER "$z" ;;
    ExpiresActive|ExpiresByType|ExpiresDefault|"<IfModule"|"</IfModule>"|"<FilesMatch"|"</FilesMatch>") ;;
    Options) [ "$z" = "Options -Indexes" ] || HT_FEHLER "$z" ;;
    *) HT_FEHLER "$z" ;;
  esac
done < "$NEU/.htaccess"
# Prüfsummen der Downloads im Paket (download/SHA256SUMS.txt, ab 2026-11-15)
if [ -f "$NEU/download/SHA256SUMS.txt" ]; then
  ( cd "$NEU/download" && sha256sum --quiet -c SHA256SUMS.txt ) || fehler "Downloads im ZIP passen nicht zu download/SHA256SUMS.txt – nicht installiert."
  for f in "$NEU"/download/*; do [ "$(basename "$f")" = SHA256SUMS.txt ] || grep -qE "  $(basename "$f")\$" "$NEU/download/SHA256SUMS.txt" || fehler "download/$(basename "$f") fehlt in download/SHA256SUMS.txt – nicht installiert."; done
  info "Downloads:  Prüfsummen stimmen ($(grep -c . "$NEU/download/SHA256SUMS.txt") Dateien)"
fi
info "Paketinhalt vollständig (Version $(grep -o 'VERSION = "[^"]*"' "$NEU/sw.js" | cut -d'"' -f2))"

# ---------- 2. Module ----------
echo "2/6 Apache-Module"
MODULE="$(apache2ctl -M 2>/dev/null || true)"
for m in headers expires deflate mime; do
  if grep -q "^ ${m}_module" <<< "$MODULE"; then info "$m: bereits aktiv"
  else a2enmod -q "$m" >/dev/null; info "$m: aktiviert"; fi
done

# ---------- 3. .htaccess erlauben (nur für diesen Ordner) ----------
echo "3/6 .htaccess für $ZIEL erlauben"
CONF_ALT=""; [ -f "$CONF" ] && CONF_ALT="$(cat "$CONF")"
cat > "$CONF" <<EOF
# Klangregler-Simulatoren: mitgelieferte .htaccess für diesen Ordner zulassen (angelegt von install-tonestack.sh)
<Directory "$ZIEL">
    AllowOverride FileInfo Indexes Options=Indexes
    Options -Indexes -ExecCGI -Includes -FollowSymLinks
    Require all granted
</Directory>
EOF
a2enconf -q "$CONF_NAME" >/dev/null
info "$CONF aktiv"

# ---------- 4. Sichern und installieren ----------
echo "4/6 Installieren"
SICHERUNG=""
if [ -e "$ZIEL" ]; then
  ist_tonestack "$ZIEL" || fehler "$ZIEL existiert, sieht aber nicht wie eine Tonestack-Installation aus – nicht ersetzt."
  mkdir -p "$SICHERUNGSORDNER"; chmod 700 "$SICHERUNGSORDNER"
  SICHERUNG="$SICHERUNGSORDNER/$(basename "$ZIEL").bak-$(date +%Y%m%d-%H%M%S)"
  mv "$ZIEL" "$SICHERUNG"; info "bisherige Installation gesichert: $SICHERUNG"
fi
mkdir -p "$(dirname "$ZIEL")"
cp -r --no-preserve=all "$NEU" "$ZIEL"
chown -R root:root "$ZIEL"
find "$ZIEL" -type d -exec chmod 755 {} +
find "$ZIEL" -type f -exec chmod 644 {} +
info "Dateien kopiert, Rechte 755/644"

# ---------- 5. Konfiguration prüfen (bei Fehler zurück) ----------
echo "5/6 Apache-Konfiguration prüfen"
if ! TEST="$(apache2ctl configtest 2>&1)"; then
  rot "$TEST"
  rm -rf "$ZIEL"; [ -n "$SICHERUNG" ] && mv "$SICHERUNG" "$ZIEL"
  if [ -n "$CONF_ALT" ]; then printf '%s\n' "$CONF_ALT" > "$CONF"; else a2disconf -q "$CONF_NAME" >/dev/null 2>&1 || true; rm -f "$CONF"; fi
  fehler "Apache-Konfiguration fehlerhaft – alter Stand wiederhergestellt, Apache nicht neu geladen."
fi
info "Syntax OK"
apache_neu_laden
info "Apache neu geladen"

# ---------- 6. Seiten prüfen ----------
echo "6/6 Seiten prüfen"
sleep 1
seiten_pruefen
echo
if [ "$PROBLEME" -eq 0 ]; then
  gruen "Installation erfolgreich: http://$HOST$URLPFAD/"
  [ -n "$SICHERUNG" ] && info "Sicherung des alten Stands: $SICHERUNG (kann gelöscht werden, wenn alles läuft)"
  info "Hinweis: Audio-Thread, Offline-Betrieb und 'Zum Startbildschirm' nur über https (z. B. certbot --apache)."
else
  rot "$PROBLEME Prüfung(en) fehlgeschlagen – Details oben."
  [ -n "$SICHERUNG" ] && info "Alter Stand liegt unter $SICHERUNG (zurück: sudo rm -rf '$ZIEL' && sudo mv '$SICHERUNG' '$ZIEL')"
  info "Liegt die Seite unter einem anderen Namen? Prüfen mit: sudo bash $0 --nur-pruefen --host deine.domain"
  exit 2
fi
