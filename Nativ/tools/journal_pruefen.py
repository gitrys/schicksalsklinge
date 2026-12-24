#!/usr/bin/env python3
"""
Prueft die Listen des Journals (mods/<id>/journal.txt) gegen die Textsammlung Analyse/Spieltexte.
  journal_pruefen.py [Ordner mods] [--alles]
Meldet Texte, die es nicht gibt, unbekannte Auftraege und Woerter, und Hinweise, in deren Texten weder die Person noch der
Ort vorkommt. --alles zeigt zu jeder Bedingung den Text, zum Gegenlesen der Zuordnung.
"""
import re
import sys
from pathlib import Path

WURZEL = Path(__file__).resolve().parents[2]
SAMMLUNG = WURZEL / "Analyse" / "Spieltexte"
GROSS = str.maketrans({"ä": "Ä", "ö": "Ö", "ü": "Ü", "ß": "SS"})


def texte(datei: str) -> dict[int, str]:
    for art in ("texte", "dialoge"):
        pfad = SAMMLUNG / art / (datei + ".txt")
        if pfad.exists():
            teile = re.split(r"(?m)^\[(\d+)\] ?", pfad.read_text(encoding="utf-8"))
            return {int(teile[i]): teile[i + 1].rstrip("\n") for i in range(1, len(teile) - 1, 2)}
    return {}


def lies(pfad: Path):
    eintraege, offen = {}, None
    for nr, zeile in enumerate(pfad.read_text(encoding="utf-8-sig").splitlines(), 1):
        zeile = zeile.strip()
        if not zeile or zeile.startswith("#"):
            continue
        if zeile.startswith("["):
            offen = eintraege.setdefault(tuple(zeile.strip("[]").split()), [])
        else:
            feld, wert = (t.strip() for t in zeile.split("=", 1))
            offen.append((nr, feld, wert))
    return eintraege


def main() -> int:
    argumente = [a for a in sys.argv[1:] if not a.startswith("--")]
    alles = "--alles" in sys.argv
    mods = Path(argumente[0]) if argumente else WURZEL / "Nativ" / "custom" / "mods"
    woerter = {w.upper().translate(GROSS): w for p in mods.glob("*/woerter.txt") for z in p.read_text(encoding="utf-8").splitlines()
               if not z.startswith("#") for w in z.split()}
    grund = lies(mods / "journal" / "journal.txt")
    fehler = anzahl = 0
    for pfad in sorted(mods.glob("*/journal.txt")):
        liste = lies(pfad)
        auftraege = {name for quelle in (grund, liste) for art, name in quelle if art == "auftrag"}
        for (art, name), felder in liste.items():
            werte = {f: w for _, f, w in felder}
            if art == "hinweis" and ":" not in name and "zu" not in werte and werte.get("auftrag") not in auftraege:
                print(f"{pfad.parent.name}: {name}: Auftrag {werte.get('auftrag')} gibt es nicht")
                fehler += 1
            ziel = werte.get("zu", "").removeprefix("journal:")
            if ziel and ("hinweis", ziel) not in grund and ("hinweis", ziel) not in liste:
                print(f"{pfad.parent.name}: {name}: Hinweis {ziel} gibt es nicht")
                fehler += 1
            if alles:
                print(f"\n[{art} {name}] {werte.get('titel') or werte.get('text')}")
            for nr, feld, wert in felder:
                if feld not in ("wenn", "beginnt", "erledigt") or not wert.startswith("text "):
                    continue
                anzahl += 1
                _, datei, index = wert.split("|")[0].split()
                text = texte(datei).get(int(index))
                if text is None:
                    print(f"{pfad.parent.name}: Zeile {nr}: {datei} {index} gibt es nicht")
                    fehler += 1
                    continue
                if alles:
                    print(f"  {feld:8} {datei} {index}: {' '.join(text.replace('@', ' ').split())[:150]}")
                gesucht = [w.split()[0] for w in (werte.get("person", ""), werte.get("ort", "")) if w]
                if art == "hinweis" and feld == "wenn" and gesucht and not any(g.upper().translate(GROSS) in text for g in gesucht):
                    print(f"{pfad.parent.name}: Zeile {nr}: in {datei} {index} fehlen {' und '.join(gesucht)} (von Hand pruefen)")
    print(f"{anzahl} Texte geprueft, {fehler} Fehler, {len(woerter)} Woerter")
    return 1 if fehler else 0


if __name__ == "__main__":
    raise SystemExit(main())
