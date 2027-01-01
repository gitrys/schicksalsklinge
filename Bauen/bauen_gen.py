#!/usr/bin/env python3
"""bauen_gen.py - baut GEN.EXE (Heldenerschaffung, V1.05 deutsch, CD-Fassung) aus Quelle/GEN und vergleicht sie
Byte fuer Byte mit dem Original (GEN.EXE, 74.112 Bytes).

Quelltext: Bright-Eyes, src/gen_dos (GPL v3), siehe Quelle/GEN/HERKUNFT.md. Weg wie bei BLADEM.EXE (bauen.py):
Borland C++ 3.1 und TASM in DOSBox, eigener Bauordner, der Spielordner wird nicht angefasst.
Ergebnis: Build/GEN.EXE und Build/GEN.MAP, Protokoll: Build/bau_gen.log.

Aufruf:  python3 bauen_gen.py [--original GEN.EXE] [--projekt ORDNER] [--compiler ORDNER] [--dosbox DOSBox.exe]
                              [--baudir ORDNER] [--sichtbar]"""
import argparse, os, re, shutil, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bauen as b

GEN_MD5, GEN_LAENGE = '87be80fb584479d96c4dce3c2fac6eb7', 74112


def main():
    ap = argparse.ArgumentParser(description='baut GEN.EXE aus dem Quelltext')
    for o in ('--original', '--projekt', '--compiler', '--dosbox', '--baudir'): ap.add_argument(o)
    ap.add_argument('--sichtbar', action='store_true')
    a = ap.parse_args()
    projekt = b.finde_projekt(a.projekt)
    aus = os.path.join(projekt, 'Build'); os.makedirs(aus, exist_ok=True)
    b.LOG = open(os.path.join(aus, 'bau_gen.log'), 'w', encoding='utf-8')
    b.DOSLOG = open(os.path.join(aus, 'dosbox_gen.log'), 'w', encoding='utf-8', errors='replace')
    b.say('Schicksalsklinge - Bau von GEN.EXE (Heldenerschaffung) aus dem Quelltext')
    comp = b.finde_compiler(a.compiler, projekt); dosbox = b.finde_dosbox(a.dosbox)
    root = b.baudir(a.baudir, projekt, dosbox)
    if not a.baudir: root += '_gen'

    b.say('[1/3] Bauordner vorbereiten')
    b.rmtree(root); os.makedirs(root)
    for t in ('BIN', 'INCLUDE', 'LIB'):
        b.copytree(b.finde_ci(comp, t), os.path.join(root, 'BC', t))
    open(os.path.join(root, 'BC', 'BIN', 'TURBOC.CFG'), 'w', newline='\r\n').write('-IC:\\BC\\INCLUDE\n-LC:\\BC\\LIB\n')
    open(os.path.join(root, 'BC', 'BIN', 'TLINK.CFG'), 'w', newline='\r\n').write('-LC:\\BC\\LIB\n')
    open(os.path.join(root, 'DATUM.COM'), 'wb').write(b.DATUM_COM)
    src = os.path.join(root, 'SRC')
    b.copytree(os.path.join(projekt, 'Quelle', 'GEN'), src)
    b.copytree(os.path.join(projekt, 'Quelle', 'AIL'), os.path.join(src, 'AIL'))

    zeilen = open(b.finde_ci(src, 'build.bat'), encoding='cp437').read().replace('\r', '').split('\n')
    cmds = [re.sub(r'\.\.\\BIN\\', r'C:\\BC\\BIN\\', z) + ' >> UEBERS.LOG' for z in zeilen if re.match(r'\.\.\\BIN\\', z)]
    cmds.append('C:\\BC\\BIN\\TLINK.EXE @GEN105DE.RES >> UEBERS.LOG')
    b.say(f'[2/3] {len(cmds) - 1} Module uebersetzen und linken (BCC 3.1, TASM, TLINK)')
    open(os.path.join(src, 'UEBERS.BAT'), 'w', newline='\r\n').write('@ECHO OFF\n' + '\n'.join(cmds) + '\n')
    t = b.Dos(dosbox, root, a.sichtbar).run('SRC', ['CALL UEBERS.BAT'], 600, 'GEN.EXE')
    lp = b.finde_ci(src, 'UEBERS.LOG')
    log = open(lp, 'rb').read().decode('cp437', 'replace').replace('\r', '') if lp else ''
    b.LOG.write(log)
    for z in log.split('\n'):
        if re.match(r'(Error|Fatal|\*\*Error|\*\*Fatal)', z): b.say('      ' + z)
    exe = b.finde_ci(src, 'GEN105DE.EXE')
    if not exe: b.abbruch(f'GEN.EXE wurde nicht erzeugt, Meldungen: {b.pfad("Build", "bau_gen.log")}')
    b.say(f'      fertig nach {t:.0f} s')
    ziel = os.path.join(aus, 'GEN.EXE'); shutil.copyfile(exe, ziel)
    m = b.finde_ci(src, 'GEN105DE.MAP')
    if m: shutil.copyfile(m, os.path.join(aus, 'GEN.MAP'))

    b.say('[3/3] Vergleich mit dem Original')
    neu = open(ziel, 'rb').read(); b.say(f'      gebaut:    {len(neu)} Byte  MD5 {b.md5(ziel)}')
    orig = a.original or b.finde_ci(os.path.join(projekt, 'Original'), 'GEN.EXE')
    if orig:
        alt = open(orig, 'rb').read(); b.say(f'      Original:  {len(alt)} Byte  MD5 {b.md5(orig)}')
        n = sum(x != y for x, y in zip(neu, alt)) + abs(len(neu) - len(alt))
        if n: b.say(f'      {n} Bytes verschieden')
        gleich = n == 0
    else:
        b.say(f'      Original:  {GEN_LAENGE} Byte  MD5 {GEN_MD5} (bekannte Pruefsumme, {b.pfad("Original", "GEN.EXE")} fehlt)')
        gleich = b.md5(ziel) == GEN_MD5
    b.say(''); b.say('BYTEGLEICH mit dem Original' if gleich else 'ABWEICHUNG vom Original')
    return 0 if gleich else 1


if __name__ == '__main__':
    sys.exit(main())
