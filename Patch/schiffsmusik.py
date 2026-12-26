#!/usr/bin/env python3
"""schiffsmusik.py - Schiffsmusik (Fix 415): legt die eigene Musikdatei als CD-Titel 16 bereit.

Aufgerufen von Linux/starten.sh:  python3 schiffsmusik.py CD-BESCHREIBUNG ZIELORDNER SUCHORDNER...
Gesucht wird TRACK16.WAV oder die unveraenderte dsa1mus_2021-04-26.zip. Alles ausser ZIELORDNER wird nur gelesen.
Aus der ZIP wird nur TRACK16.WAV gelesen und geprueft, nichts daraus wird ausgefuehrt.
Ausgabe: Pfad der neuen CD-Beschreibung. Klappt etwas nicht, kommt keine Ausgabe und die alte CD bleibt."""
import os, re, struct, sys, zipfile, zlib

WAV, ZIP = 'TRACK16.WAV', 'dsa1mus_2021-04-26.zip'
LAENGE, CRC = 7895708, 0xb60bec5d


def finde(ordner, name):
    """Datei im Ordner, Gross-/Kleinschreibung egal"""
    try:
        for f in sorted(os.listdir(ordner)):
            if f.lower() == name.lower() and os.path.isfile(os.path.join(ordner, f)):
                return os.path.join(ordner, f)
    except OSError:
        pass
    return None


def finde_pfad(basis, rel):
    """Pfad aus der CD-Beschreibung (auch mit \\ und anderer Schreibweise) als vorhandene Datei"""
    rel = rel.replace('\\', '/')
    if rel.startswith('/'):
        return rel if os.path.isfile(rel) else None
    teile = [t for t in rel.split('/') if t not in ('', '.')]
    for t in teile[:-1]:
        basis = next((os.path.join(basis, d) for d in sorted(os.listdir(basis))
                      if d.lower() == t.lower() and os.path.isdir(os.path.join(basis, d))), None)
        if basis is None:
            return None
    return finde(basis, teile[-1]) if teile else None


def lies_wav(orte):
    for name in (WAV, ZIP):
        for ort in orte:
            p = finde(ort, name)
            if not p:
                continue
            if name == WAV:
                with open(p, 'rb') as f:
                    return f.read()
            with zipfile.ZipFile(p) as z:
                i = next((i for i in z.infolist() if i.filename == WAV), None)
                if i and i.file_size == LAENGE and i.CRC == CRC:
                    d = z.read(i)
                    if len(d) == LAENGE and zlib.crc32(d) == CRC:
                        return d
    return None


def pcm(w):
    """nur PCM, 44100 Hz, stereo, 16 Bit; auf ganze CD-Sektoren zu 2352 Byte aufgefuellt"""
    if len(w) < 44 or w[:4] != b'RIFF' or w[8:12] != b'WAVE':
        return None
    pos, passt = 12, False
    while pos + 8 <= len(w):
        art, n = struct.unpack_from('<4sI', w, pos)
        pos += 8
        if n > len(w) - pos:
            return None
        if art == b'fmt ' and n >= 16:
            a, k, hz, _, _, bit = struct.unpack_from('<HHIIHH', w, pos)
            passt = (a, k, hz, bit) == (1, 2, 44100, 16)
        if art == b'data':
            d = w[pos:pos + n]
            return d + bytes(-n % 2352) if passt and n >= 2352 * 300 else None
        pos += n + n % 2
    return None


def main():
    alt, ziel, orte = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]), sys.argv[3:]
    w = lies_wav(orte)
    roh = pcm(w) if w else None
    if not roh:
        return
    zeilen, titel = [], 0
    with open(alt, encoding='utf-8', errors='surrogateescape') as f:
        for z in f.read().splitlines():
            m = re.match(r'\s*FILE\s+(?:"([^"]+)"|(\S+))\s*(\S+)', z, re.I)
            if m:
                d = finde_pfad(os.path.dirname(alt), m[1] or m[2])
                if not d:
                    return
                z = 'FILE "%s" %s' % (d, m[3])
            m = re.match(r'\s*TRACK\s+(\d+)', z, re.I)
            if m:
                titel = int(m[1])
            zeilen.append(z)
    if titel != 15:          # eigene CD mit Titel 16 bleibt, wie sie ist
        return
    os.makedirs(ziel, exist_ok=True)
    b, cue = os.path.join(ziel, 'TITEL16.BIN'), os.path.join(ziel, 'SCHICK16.CUE')
    try:
        with open(b, 'rb') as f:
            gleich = f.read() == roh
    except OSError:
        gleich = False
    if not gleich:
        with open(b, 'wb') as f:
            f.write(roh)
    zeilen += ['FILE "%s" BINARY' % b, '  TRACK 16 AUDIO', '    INDEX 01 00:00:00']
    with open(cue, 'w', encoding='utf-8', errors='surrogateescape') as f:
        f.write('\n'.join(zeilen) + '\n')
    print(cue)


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, IndexError, zipfile.BadZipFile, zlib.error, NotImplementedError, RuntimeError, struct.error):
        pass
