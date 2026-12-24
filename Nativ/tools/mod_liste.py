#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Schreibt zu Text-Mods eine Liste aller Änderungen: aenderungen.txt im Ordner der Mod, je Stelle "von" und "nach".

Aufruf:  python3 Nativ/tools/mod_liste.py <Spielordner> <Mod-Ordner> [<Mod-Ordner> ...]

Der Spielordner braucht SCHICK.DAT und DSAGEN.DAT. Daraus kommen ein paar Wörter vor und nach jeder Stelle.
Zeilen nach "# nur 1.5u" lässt es aus: Diese Fehler hat erst MiauKuhs korrigierte Fassung der Texte.
Hetmann zeigt bei jeder Mod mit einer aenderungen.txt den Verweis "Alle Änderungen ansehen".
"""
import json
import os
import re
import struct
import sys

HIER = os.path.dirname(os.path.abspath(__file__))
NUMMERN = os.path.join(HIER, '..', '..', 'Analyse', 'Spieltexte', 'dateinummern.tsv')
GENTEXT = (614449, 619519)      # Texte der Heldenerschaffung in DSAGEN.DAT
UMFELD = 5                      # so viele Wörter vor und nach der Stelle

BEREICHE = [
    ('Menüs, Gegenstände, Zauber', r'(CHARTEXT|FIGHTTXT|SPELLTXT|TEXT|WONDER)\.LTX|GENTEXT|ITEMNAME|MONNAMES'),
    ('Thorwal, Phexcaer, Straße', r'(NSC|PHEX1|PHEX2|STORY|STRASSE|THORWAL1|THORWAL2|WAFFINFO)\.LTX'),
    ('Reiseereignisse', r'(FEATURE\d?|WILD)\.LTX'),
    ('Dungeons', r'.*\.DTX|PREM\.LTX'),
    ('Tavernen, Händler, Schmiede', r'(GHANDEL|HERBERG|KHANDEL|SCHMIED|TAVERN|WHANDEL)\.TLK'),
    ('Informanten der Hauptgeschichte', r'(EREMIT|HYGGELIK|INFO\d)\.TLK'),
    ('Daspota und Begegnungen', r'.*\.TLK'),
    ('Orte, Karte, Hafen', r'.*\.LTX'),
]


class Spiel:
    def __init__(self, ordner):
        with open(os.path.join(ordner, 'SCHICK.DAT'), 'rb') as f:
            self.dat = f.read()
        with open(os.path.join(ordner, 'DSAGEN.DAT'), 'rb') as f:
            self.gen = f.read()
        self.nummer = {}
        with open(NUMMERN, encoding='utf-8') as f:
            for zeile in f:
                t = zeile.split()
                if len(t) == 3 and t[0].isdigit():
                    self.nummer[t[2]] = int(t[0])
        self.fertig = {}

    def texte(self, name):
        if name not in self.fertig:
            if name == 'GENTEXT':
                b = self.gen[GENTEXT[0]:GENTEXT[1]]
            else:
                a, e = struct.unpack_from('<II', self.dat, 4 * self.nummer[name])
                b = self.dat[a:e]
                if name.endswith('.TLK'):
                    b = b[6 + struct.unpack_from('<I', b)[0]:]
            self.fertig[name] = [t.decode('cp850') for t in b.split(b'\0')]
        return self.fertig[name]


def entschluessle(s):
    return re.sub(r'\\x([0-9A-Fa-f]{2})', lambda m: bytes([int(m[1], 16)]).decode('cp850'), s)


def ohne_farben(s):
    return ''.join(c for c in s if c.encode('cp850') < b'\xf0')


def lesbar(s):
    """Farbzeichen weg, Umbrüche zu Leerzeichen"""
    return re.sub(r'\s*[\r\n@]+\s*', ' ', ohne_farben(s))


def namen(s):
    """ITEMNAME und MONNAMES: STAMM.EINZAHL.MEHRZAHL"""
    t = s.split('.')
    if len(t) != 3:
        return s
    ein, mehr = t[0] + t[1], t[0] + t[2]
    return ein if ein == mehr else ein + ' / ' + mehr


def ausschnitt(text, a, e, neu, name):
    """Die Stelle text[a:e] mit etwas Umfeld, vorher und nachher"""
    if name in ('ITEMNAME', 'MONNAMES'):
        return namen(text), namen(text[:a] + neu + text[e:])
    vor, nach = text[:a], text[e:]
    v = lesbar(vor + '|')[:-1].split(' ')
    n = lesbar('|' + nach)[1:].split(' ')
    links = ('… ' if len(v) > UMFELD + 1 else '') + ' '.join(v[-UMFELD - 1:])
    rechts = ' '.join(n[:UMFELD + 1]) + (' …' if len(n) > UMFELD + 1 else '')
    von, zu = links + lesbar(text[a:e]) + rechts, links + lesbar(neu) + rechts
    if von.split() == zu.split():       # nur Leerraum: sichtbar machen
        zeig = lambda s: re.sub(r'[\r\n@]', '¶', ohne_farben(s)).replace(' ', '_')
        von, zu = links + zeig(text[a:e]) + rechts, links + zeig(neu) + rechts
    return von.strip(), zu.strip()


def lies_mod(ordner, spiel):
    aus = []
    for datei in sorted(os.listdir(os.path.join(ordner, 'texte'))):
        name = datei[:-4]
        with open(os.path.join(ordner, 'texte', datei), encoding='utf-8-sig') as f:
            zeilen = [z.rstrip('\r\n') for z in f]
        for i, z in enumerate(zeilen):
            if i and zeilen[i - 1].startswith('# nur 1.5u'):    # steht so nicht im Original, nur in SCHICK_FIX.DAT
                continue
            m = re.match(r'(\d+)\s*([:=])\s?(.*)', z)
            if z.startswith('#') or not m:
                continue
            nr, neu = int(m[1]), entschluessle(m[3])
            alle = spiel.texte(name)
            text = alle[nr] if nr < len(alle) else ''
            if m[2] == '=':
                aus.append((name, nr, 0, lesbar(text).strip() or '(fehlt)', lesbar(neu).strip()))
                continue
            falsch, richtig = neu.split(' => ')
            if text.count(falsch) != 1:
                sys.exit('%s, %s %d: "%s" kommt %d-mal vor' % (ordner, name, nr, falsch, text.count(falsch)))
            a = text.index(falsch)
            aus.append((name, nr, a) + ausschnitt(text, a, a + len(falsch), richtig, name))
    return aus


def bereich(name):
    return next(i for i, (_, r) in enumerate(BEREICHE) if re.fullmatch(r, name))


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    spiel = Spiel(sys.argv[1])
    for ordner in sys.argv[2:]:
        with open(os.path.join(ordner, 'mod.json'), encoding='utf-8') as f:
            info = json.load(f)
        stellen = sorted(lies_mod(ordner, spiel), key=lambda s: (bereich(s[0]), s[:3]))
        titel = '%s, alle Änderungen (%d Stellen)' % (info['name'], len(stellen))
        aus = [titel, '=' * len(titel), '',
               'Über jeder Änderung steht die Datei im Spiel und die Nummer des Textes darin.',
               'Lange Texte sind gekürzt (…).']
        if any('<' in v + n or '>' in v + n for _, _, _, v, n in stellen):
            aus.append('< und > zeigt das Spiel als Anführungszeichen.')
        if any('_' in v or '¶' in v for _, _, _, v, n in stellen):
            aus.append('Geht es nur um Leerraum, steht _ für ein Leerzeichen und ¶ für einen Zeilenumbruch.')
        letzter = None
        for name, nr, _, von, nach in stellen:
            b = bereich(name)
            if b != letzter:
                aus += ['', '', BEREICHE[b][0], '-' * len(BEREICHE[b][0])]
                letzter = b
            aus += ['', '%s, Text %d' % (name, nr), '  von:   ' + von, '  nach:  ' + nach]
        with open(os.path.join(ordner, 'aenderungen.txt'), 'w', encoding='utf-8-sig', newline='\r\n') as f:
            f.write('\n'.join(aus) + '\n')
        print('%s: %d Stellen' % (info['name'], len(stellen)))


if __name__ == '__main__':
    main()
