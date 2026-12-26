#!/usr/bin/env python3
"""mktext.py SCHICK.DAT - Textkorrekturen aus textkorrekturen.tsv in Patch/ und Nativ/SCHICK.DAT.ndp uebernehmen.
SCHICK.DAT ist die eigene Originaldatei (MD5 e401cdc4b2ca777f526074cddf391c29), sie wird nur gelesen.
Je Zeile: Datei, Nummer des Textes (ab 0, wie in Analyse/Spieltexte), alt, neu. @ und ^ wie im Spiel.
"alt" muss in dem Text des bisherigen Datenpatches genau einmal stehen. Schon uebernommene Zeilen bleiben ohne Wirkung."""
import sys, struct, gzip, csv
from pathlib import Path
import mkpatch
WURZEL = Path(__file__).resolve().parent.parent
PATCHES = [WURZEL / 'Patch/SCHICK.DAT.ndp', WURZEL / 'Nativ/SCHICK.DAT.ndp']

def teile(d):
    n = struct.unpack_from('<I', d)[0] // 4
    t = struct.unpack_from('<%dI' % n, d)
    return [d[a:b] for a, b in zip(t, t[1:])]

def packen(teile):
    offs = [4 * (len(teile) + 1)]
    for x in teile: offs.append(offs[-1] + len(x))
    return struct.pack('<%dI' % len(offs), *offs) + b''.join(teile)

def korrigieren(d, zeilen, nummern):
    e = teile(d); assert packen(e) == d, 'Aufbau der SCHICK.DAT unerwartet'
    neu = 0
    for z in zeilen:
        i = nummern[z['datei']]; b = e[i]
        # TLK: u32 Laenge der Dialogtabelle, u16 Partner, Tabelle, dann die Texte
        kopf = 6 + struct.unpack_from('<I', b)[0] if z['datei'].endswith('.TLK') else 0
        t = b[kopf:].split(b'\0'); k = int(z['text'])
        a, n = z['alt'].encode('cp850'), z['neu'].encode('cp850')
        if t[k].count(n) == 1 and t[k].count(a) == n.count(a): continue
        assert t[k].count(a) == 1, f"{z['datei']} {k}: {z['alt']} steht dort nicht genau einmal"
        t[k] = t[k].replace(a, n); e[i] = b[:kopf] + b'\0'.join(t); neu += 1
    return packen(e), neu

if __name__ == '__main__':
    src = Path(sys.argv[1]).read_bytes()
    lies = lambda p: list(csv.DictReader(open(WURZEL / p, encoding='utf-8'), delimiter='\t', quoting=csv.QUOTE_NONE))
    nummern = {r['datei']: int(r['nr']) for r in lies('Analyse/Spieltexte/dateinummern.tsv') if r['datei']}
    alt = mkpatch.apply(src, gzip.decompress(PATCHES[0].read_bytes()))
    dst, neu = korrigieren(alt, lies('Werkzeuge/textkorrekturen.tsv'), nummern)
    raw, _ = mkpatch.mk(src, dst)
    assert mkpatch.apply(src, raw) == dst
    for p in PATCHES: p.write_bytes(gzip.compress(raw, 9, mtime=0))
    print(f'{neu} Texte neu korrigiert, SCHICK.DAT.ndp {PATCHES[0].stat().st_size} Byte')
