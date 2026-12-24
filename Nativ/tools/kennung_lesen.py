#!/usr/bin/env python3
"""Zeigt das Kennzeichen (src/seg_kennung.c) von Spiel-EXEs.  kennung_lesen.py <EXE> ...
Endet mit Fehler, wenn eine EXE keins oder mehrere hat, das JSON ungueltig ist oder ein genannter Schalter in der EXE fehlt."""
import json
import re
import sys
from pathlib import Path

ANFANG = b"DSA-KENNUNG:"
fehler = 0
for name in sys.argv[1:]:
    daten = Path(name).read_bytes()
    texte = [m.group(1) for m in re.finditer(ANFANG + rb"(\{[^\0]*)\0", daten)]
    if len(texte) != 1:
        print(f"{name}: {len(texte)} Kennzeichen gefunden, erwartet 1")
        fehler = 1
        continue
    kennung = json.loads(texte[0])
    print(f"{name}: {json.dumps(kennung, ensure_ascii=False)}")
    rest = daten.replace(texte[0], b"")
    vorhanden = {s.decode() for s in re.findall(rb"DSA_EXTRA_[A-Z0-9_]+", rest)}
    # Pfade fragt das Spiel unter Windows teils mit _wgetenv ab, dann steht der Name in UTF-16
    vorhanden |= {s.replace(b"\0", b"").decode() for s in re.findall(rb"D\0S\0A\0_\0E\0X\0T\0R\0A\0_\0(?:[A-Z0-9_]\0)+", rest)}
    if vorhanden != set(kennung["extras"]):
        print(f"  Schalter stimmen nicht: {sorted(vorhanden ^ set(kennung['extras']))}")
        fehler = 1
sys.exit(fehler)
