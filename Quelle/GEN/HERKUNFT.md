# Heldenerschaffung GEN.EXE: Quelltext und Herkunft

Hier liegt der Quelltext der Heldenerschaffung `GEN.EXE`, Version 1.05 deutsch, wie sie auf der CD-Fassung und bei GOG
(„Realms of Arkania 1 - Blade of Destiny Classic“) liegt. Borland C++ 3.1 baut daraus eine Datei, die Byte für Byte
dem Original gleicht: 74.112 Bytes, MD5 `87be80fb584479d96c4dce3c2fac6eb7`.

## Woher

- Projekt: **Bright-Eyes**, https://github.com/Henne/BrightEyes
- Ordner dort: `src/gen_dos`
- Stand: Commit `541e757fa8c5fc45e36d66567a0c7df7221a1d26` vom 19.12.2025
- Lizenz: GNU General Public License Version 3, Text in `Quelle/COPYING_GPL.txt`

Der Quelltext und die Rekonstruktion stammen vollständig von dort. Vielen Dank an **Henne** und an alle, die an
Bright-Eyes mitgearbeitet haben, auf GitHub: **siebenstreich**, **tuxor1337**, **HendrikR**, **mirbo** und **StephSc**.

## Was hier anders ist

- Übernommen sind nur die Dateien für Version 1.05 deutsch. Sie sind unverändert.
- `build.bat` ist neu geschrieben und enthält nur die Schritte für diese Version, in derselben Reihenfolge.
- `AIL.ASM` ist dieselbe Datei wie für `BLADEM.EXE` und liegt in `Quelle/AIL`.

## Bauen

`Bauen\BAUEN.bat gen`, unter Linux `python3 Bauen/bauen_gen.py`. Nötig ist dasselbe wie für `BLADEM.EXE`, siehe
`Bauen/BAUEN.md`. Das Ergebnis ist `Build/GEN.EXE`.

Die `GEN.EXE` selbst und die Spieldaten (`DSAGEN.DAT`) liegen nicht bei.

## Windows, Linux und Browser

Dort ist die Heldenerschaffung in das Spiel eingebaut (`Port/src/ngen_embed.c`, im Repository `Nativ/src/ngen_embed.c`).
Sie beruht auf der modernen Fassung von Bright-Eyes und rechnet seit nativ 1.9 wie dieser Quelltext hier.
