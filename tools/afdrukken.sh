#!/bin/sh
# Echte schermafdrukken van de 4"-klok, de 4B of de 7", op de computer (zie
# esphome/voorbeeld-4inch.yaml, voorbeeld-4b.yaml en voorbeeld-7b.yaml).
#   tools/afdrukken.sh                                     4" (480x480), docs/screenshots/4inch
#   tools/afdrukken.sh docs/screenshots/4b voorbeeld-4b    4B (720x720)
#   tools/afdrukken.sh docs/screenshots/7b voorbeeld-7b    7" (1024x600)
# ESPHOME_PCH_ENABLE=0: met de precompiled header bouwt ESPHome 2026.10 niet voor
# de computer zodra er een tijdzone is (logger_host.cpp botst met esphome::time).
set -e
cd "$(dirname "$0")/.."
UIT="${1:-docs/screenshots/4inch}"
VOORBEELD="${2:-voorbeeld-4inch}"
case "$VOORBEELD" in
  voorbeeld-4inch) NAAM=alarmklok-voorbeeld ;;
  *) NAAM="alarmklok-$VOORBEELD" ;;
esac
BMP="$(mktemp -d)"
ESPHOME="${ESPHOME:-esphome}"
(cd esphome && ESPHOME_PCH_ENABLE=0 "$ESPHOME" compile "$VOORBEELD.yaml")
(cd esphome && ESPHOME_SNAPSHOT_DIR="$BMP" timeout 300 \
  "./.esphome/build/$NAAM/.pioenvs/$NAAM/program" > "$BMP/log.txt" 2>&1) || {
  tail -20 "$BMP/log.txt"; exit 1; }
python3 tools/afdrukken.py "$BMP" "$UIT"
rm -rf "$BMP"
