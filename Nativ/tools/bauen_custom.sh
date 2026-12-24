#!/bin/bash
# Baut die Custom-Fassung: die drei EXEs mit Klang, dazu extras.json, die Anleitung fuer Mods und Lizenzen aus Nativ/custom. Mods selbst sind nicht dabei.
#   bauen_custom.sh <Zielordner> [Ordner fuer Munt und FluidSynth]
# Voraussetzungen siehe bauen_windows_mit_klang.sh. Vorhandene Mods im Zielordner bleiben liegen.
set -euo pipefail
N=$(realpath "$(dirname "$0")/..")
bash "$N/tools/bauen_windows_mit_klang.sh" "$@"
cp "$N/SCHICK.DAT.ndp" "$1/"  # gehoert neben die EXEs, daraus entsteht SCHICK_FIX.DAT
cp -r "$N/custom/extras.json" "$N/custom/mods" "$N/custom/Lizenzen" "$1/"
mkdir -p "$1/Probenlog"
cp "$N/Probenlog/probenlog_fenster.ps1" "$1/Probenlog/"
{ echo "Gebaut: $(date -u '+%Y-%m-%d %H:%M UTC')"
  echo "schicksalsklinge, custom: $(git -C "$N" log -1 --format='%h %s')$(test -z "$(git -C "$N" status --porcelain)" || echo ' + lokale Aenderungen')"
} > "$1/STAND.txt"
